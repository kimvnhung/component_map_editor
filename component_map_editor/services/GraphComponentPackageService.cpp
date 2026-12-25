#include "GraphComponentPackageService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>
#include <QJsonParseError>
#include <QSet>

GraphComponentPackageService::GraphComponentPackageService(QObject *parent)
    : QObject(parent), m_graphJson(this)
{
}

QByteArray GraphComponentPackageService::exportPackage(
    GraphModel *graph, const QString &identity, const QString &version,
    const QString &name, const QVariantList &mappings, QString *error)
{
    QList<cme::editor::GraphComponentPackageMapping> contractMappings;
    for (const auto &value : mappings) {
        const QVariantMap map = value.toMap();
        cme::editor::GraphComponentPackageMapping item;
        item.publicId = map.value(QStringLiteral("publicId")).toString();
        item.internalInstanceId = map.value(QStringLiteral("internalInstanceId")).toString();
        item.internalObjectId = map.value(QStringLiteral("internalObjectId")).toString();
        item.schemaJson = map.value(QStringLiteral("schemaJson")).toString();
        item.messageType = map.value(QStringLiteral("messageType")).toString();
        item.direction = map.value(QStringLiteral("direction")).toInt();
        item.configuration = map.value(QStringLiteral("configuration")).toBool();
        contractMappings.append(item);
    }
    cme::package::v1::GraphComponentPackage package;
    if (!cme::editor::GraphComponentPackageContract::createSnapshot(
            graph, identity, version, name, contractMappings, &package, error))
        return {};
    return QByteArray::fromStdString(package.SerializeAsString());
}

bool GraphComponentPackageService::importPackage(
    GraphModel *graph, const QByteArray &bytes, QString *error)
{
    if (!graph) {
        if (error)
            *error = QStringLiteral("Graph output is required.");
        return false;
    }
    GraphModel candidate;
    if (!decodePackage(bytes, &candidate, error))
        return false;
    graph->replaceStateFrom(candidate);
    return true;
}

bool GraphComponentPackageService::decodePackage(
    const QByteArray &bytes, GraphModel *graph, QString *error)
{
    if (!graph) {
        if (error) *error = QStringLiteral("Graph output is required.");
        return false;
    }
    cme::package::v1::GraphComponentPackage package;
    if (!package.ParseFromArray(bytes.constData(), bytes.size())
        || !cme::editor::GraphComponentPackageContract::validate(package, error))
        return false;
    QSet<QString> dependencyKeys;
    QList<cme::package::v1::GraphComponentPackage> dependencyPackages;
    for (const auto &dependency : package.dependencies()) {
        const QString dependencyIdentity = QString::fromStdString(dependency.identity());
        const QString dependencyVersion = QString::fromStdString(dependency.version());
        const QString dependencyKey = dependencyIdentity + QLatin1Char('@') + dependencyVersion;
        if (dependencyIdentity.isEmpty() || dependencyVersion.isEmpty() || dependencyKeys.contains(dependencyKey)) {
            if (error)
                *error = QStringLiteral("Package dependencies must have unique non-empty identity/version pairs.");
            return false;
        }
        dependencyKeys.insert(dependencyKey);
    }
    QJsonObject root;
    QJsonArray components;
    for (const auto &component : package.definition().components()) {
        QJsonObject item;
        item.insert(QStringLiteral("id"), QString::fromStdString(component.instance_id()));
        item.insert(QStringLiteral("type"), QString::fromStdString(component.component_type()));
        item.insert(QStringLiteral("metadataSnapshot"), QString::fromStdString(component.metadata_snapshot()));
        item.insert(QStringLiteral("title"), QString::fromStdString(component.component_type()));
        item.insert(QStringLiteral("x"), 0.0);
        item.insert(QStringLiteral("y"), 0.0);
        item.insert(QStringLiteral("width"), 120.0);
        item.insert(QStringLiteral("height"), 80.0);
        item.insert(QStringLiteral("shape"), QStringLiteral("rounded"));
        item.insert(QStringLiteral("color"), QStringLiteral("#4fc3f7"));
        QJsonObject descriptor;
        QJsonObject properties;
        QJsonParseError metadataError;
        const QJsonDocument metadata = QJsonDocument::fromJson(QByteArray::fromStdString(component.metadata_snapshot()), &metadataError);
        if (metadataError.error == QJsonParseError::NoError && metadata.isObject()) {
            const QJsonObject snapshot = metadata.object();
            item.insert(QStringLiteral("title"), snapshot.value(QStringLiteral("title")).toString(item.value(QStringLiteral("title")).toString()));
            item.insert(QStringLiteral("content"), snapshot.value(QStringLiteral("content")).toString());
            item.insert(QStringLiteral("icon"), snapshot.value(QStringLiteral("icon")).toString());
            item.insert(QStringLiteral("x"), snapshot.value(QStringLiteral("x")).toDouble());
            item.insert(QStringLiteral("y"), snapshot.value(QStringLiteral("y")).toDouble());
            item.insert(QStringLiteral("width"), snapshot.value(QStringLiteral("width")).toDouble(120.0));
            item.insert(QStringLiteral("height"), snapshot.value(QStringLiteral("height")).toDouble(80.0));
            item.insert(QStringLiteral("shape"), snapshot.value(QStringLiteral("shape")).toString(QStringLiteral("rounded")));
            item.insert(QStringLiteral("color"), snapshot.value(QStringLiteral("color")).toString(QStringLiteral("#4fc3f7")));
            descriptor = snapshot.value(QStringLiteral("descriptorMetadata")).toObject();
            const QJsonObject snapshotPropertyValues = snapshot.value(QStringLiteral("properties")).toObject();
            for (auto property = snapshotPropertyValues.begin(); property != snapshotPropertyValues.end(); ++property)
                properties.insert(property.key(), property.value());
        }
        item.insert(QStringLiteral("componentIdentity"), QString::fromStdString(component.component_identity()));
        item.insert(QStringLiteral("componentVersion"), QString::fromStdString(component.component_version()));
        QJsonArray ports;
        for (const auto &port : component.ports()) {
            QJsonObject portJson;
            portJson.insert(QStringLiteral("id"), QString::fromStdString(port.port_id()));
            portJson.insert(QStringLiteral("direction"), port.direction() == cme::runtime::v1::PORT_DIRECTION_INPUT
                                                               ? QStringLiteral("input") : QStringLiteral("output"));
            portJson.insert(QStringLiteral("messageType"), QString::fromStdString(port.message_type()));
            portJson.insert(QStringLiteral("required"), port.required());
            portJson.insert(QStringLiteral("cardinality"), static_cast<int>(port.cardinality()));
            ports.append(portJson);
        }
        descriptor.insert(QStringLiteral("ports"), ports);
        descriptor.insert(QStringLiteral("outputProperties"), metadata.object().value(QStringLiteral("outputProperties")));
        descriptor.insert(QStringLiteral("executionMetadata"), metadata.object().value(QStringLiteral("executionMetadata")));
        descriptor.insert(QStringLiteral("descriptorMetadata"), metadata.object().value(QStringLiteral("descriptorMetadata")));
        item.insert(QStringLiteral("ports"), ports);
        item.insert(QStringLiteral("descriptorMetadata"), descriptor);
        item.insert(QStringLiteral("properties"), properties);
        item.insert(QStringLiteral("ports"), ports);
        components.append(item);
    }
    root.insert(QStringLiteral("coordinateSystem"), QStringLiteral("world-center-y-down-v3"));
    root.insert(QStringLiteral("id"), QString::fromStdString(package.identity()));
    root.insert(QStringLiteral("title"), QString::fromStdString(package.name()));
    root.insert(QStringLiteral("components"), components);
    QJsonArray connections;
    for (const auto &route : package.definition().routes()) {
        QJsonObject item;
        item.insert(QStringLiteral("id"), QString::fromStdString(route.connection_id()));
        item.insert(QStringLiteral("sourceId"), QString::fromStdString(route.source_instance_id()));
        item.insert(QStringLiteral("targetId"), QString::fromStdString(route.target_instance_id()));
        item.insert(QStringLiteral("outputKey"), QString::fromStdString(route.output_key()));
        item.insert(QStringLiteral("tokenKey"), QString::fromStdString(route.token_key()));
        item.insert(QStringLiteral("label"), QString::fromStdString(route.filter()));
        item.insert(QStringLiteral("sourceSide"), -1);
        item.insert(QStringLiteral("targetSide"), -1);
        connections.append(item);
    }
    root.insert(QStringLiteral("connections"), connections);
    root.insert(QStringLiteral("startComponentId"), QString());
    GraphModel candidate;
    if (!m_graphJson.importFromJson(&candidate, QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact)))) {
        if (error)
            *error = QStringLiteral("Package definition cannot be restored into this graph schema.");
        return false;
    }
    if (graph != &candidate)
        graph->replaceStateFrom(candidate);
    if (error)
        error->clear();
    return true;
}

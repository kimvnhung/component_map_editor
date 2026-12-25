#include "GraphComponentPackageContract.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSet>
#include <QVariantMap>
#include <algorithm>
#include <utility>

namespace cme::editor
{

QByteArray GraphComponentPackageContract::integrityDigest(
    const cme::package::v1::GraphComponentPackage &package)
{
    auto canonical = package;
    canonical.clear_integrity_sha256();
    return QCryptographicHash::hash(
        QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256);
}

bool GraphComponentPackageContract::createSnapshot(
    const GraphModel *graph, const QString &identity, const QString &version,
    const QString &name, const QList<GraphComponentPackageMapping> &mappings,
    cme::package::v1::GraphComponentPackage *output, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!graph || !output || identity.trimmed().isEmpty() || version.trimmed().isEmpty()
        || name.trimmed().isEmpty())
        return fail(QStringLiteral("Graph, output, identity, version, and name are required."));
    cme::package::v1::GraphComponentPackage candidate;
    candidate.set_identity(identity.trimmed().toStdString());
    candidate.set_version(version.trimmed().toStdString());
    candidate.set_name(name.trimmed().toStdString());
    auto *definition = candidate.mutable_definition();
    definition->set_graph_id(identity.trimmed().toStdString());
    definition->set_graph_version(version.trimmed().toStdString());
    for (const auto *component : graph->componentList()) {
        if (!component)
            return fail(QStringLiteral("Graph contains a null component."));
        auto *target = definition->add_components();
        target->set_instance_id(component->id().toStdString());
        target->set_component_type(component->type().toStdString());
        target->set_component_identity(component->componentIdentity().toStdString());
        target->set_component_version(component->componentVersion().toStdString());
        target->set_metadata_snapshot(component->metadataSnapshot().toStdString());
        QVariantMap editorMetadata;
        editorMetadata.insert(QStringLiteral("title"), component->title());
        editorMetadata.insert(QStringLiteral("content"), component->content());
        editorMetadata.insert(QStringLiteral("icon"), component->icon());
        editorMetadata.insert(QStringLiteral("x"), component->x());
        editorMetadata.insert(QStringLiteral("y"), component->y());
        editorMetadata.insert(QStringLiteral("width"), component->width());
        editorMetadata.insert(QStringLiteral("height"), component->height());
        editorMetadata.insert(QStringLiteral("shape"), component->shape());
        editorMetadata.insert(QStringLiteral("color"), component->color());
        target->set_metadata_snapshot(QString::fromUtf8(
            QJsonDocument::fromVariant(editorMetadata).toJson(QJsonDocument::Compact)).toStdString());
        target->set_state_schema_version(1);
        for (const auto &portValue : component->ports()) {
            const QVariantMap port = portValue.toMap();
            auto *targetPort = target->add_ports();
            targetPort->set_port_id(port.value(QStringLiteral("id")).toString().toStdString());
            const QString direction = port.value(QStringLiteral("direction")).toString();
            targetPort->set_direction(direction == QStringLiteral("input")
                                          ? cme::runtime::v1::PORT_DIRECTION_INPUT
                                          : cme::runtime::v1::PORT_DIRECTION_OUTPUT);
            targetPort->set_message_type(port.value(QStringLiteral("messageType")).toString().toStdString());
            targetPort->set_required(port.value(QStringLiteral("required"), true).toBool());
        }
        for (const auto &name : component->dynamicPropertyNames()) {
            const QJsonValue value = QJsonValue::fromVariant(component->property(name.constData()));
            (*target->mutable_properties())[name.toStdString()] =
                QString::fromUtf8(QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact)).toStdString();
        }
        for (const auto &property : component->properties()) {
            const QVariantMap item = property.toMap();
            const QString propertyId = item.value(QStringLiteral("id")).toString();
            if (!propertyId.isEmpty())
                (*target->mutable_properties())[propertyId.toStdString()] =
                    QString::fromUtf8(QJsonDocument::fromVariant(item.value(QStringLiteral("value")))
                                          .toJson(QJsonDocument::Compact)).toStdString();
        }
        QJsonObject propertyValues;
        for (const auto &name : component->dynamicPropertyNames())
            propertyValues.insert(QString::fromUtf8(name), QJsonValue::fromVariant(component->property(name.constData())));
        for (const auto &property : component->properties()) {
            const QVariantMap item = property.toMap();
            const QString propertyId = item.value(QStringLiteral("id")).toString();
            if (!propertyId.isEmpty())
                propertyValues.insert(propertyId, QJsonValue::fromVariant(item.value(QStringLiteral("value"))));
        }
        editorMetadata.insert(QStringLiteral("properties"), propertyValues);
        editorMetadata.insert(QStringLiteral("outputProperties"), component->outputProperties());
        editorMetadata.insert(QStringLiteral("executionMetadata"), component->executionMetadata());
        editorMetadata.insert(QStringLiteral("descriptorMetadata"), component->descriptorMetadata());
        target->set_metadata_snapshot(QString::fromUtf8(
            QJsonDocument::fromVariant(editorMetadata).toJson(QJsonDocument::Compact)).toStdString());
    }
    for (const auto *connection : graph->connectionList()) {
        if (!connection)
            return fail(QStringLiteral("Graph contains a null connection."));
        auto *route = definition->add_routes();
        route->set_connection_id(connection->id().toStdString());
        route->set_source_instance_id(connection->sourceId().toStdString());
        route->set_target_instance_id(connection->targetId().toStdString());
        route->set_output_key(connection->outputKey().toStdString());
        route->set_enabled(true);
        route->set_token_key(connection->tokenKey().toStdString());
        route->set_source_port_id(QStringLiteral("out").toStdString());
        route->set_target_port_id(QStringLiteral("in").toStdString());
    }
    QSet<QString> dataIds;
    QSet<QString> configIds;
    QSet<QString> allPublicIds;
    for (const auto &mapping : mappings) {
        if (mapping.publicId.trimmed().isEmpty() || mapping.internalInstanceId.trimmed().isEmpty()
            || mapping.internalObjectId.trimmed().isEmpty())
            return fail(QStringLiteral("Interface mapping fields must not be empty."));
        if (allPublicIds.contains(mapping.publicId.trimmed()))
            return fail(QStringLiteral("Public interface IDs must be unique across interface categories."));
        allPublicIds.insert(mapping.publicId.trimmed());
        const auto components = graph->componentList();
        const auto component = std::find_if(components.cbegin(), components.cend(),
            [&mapping](const ComponentModel *item) { return item && item->id() == mapping.internalInstanceId; });
        if (component == components.cend())
            return fail(QStringLiteral("Interface mapping instance does not exist: %1").arg(mapping.internalInstanceId));
        if (mapping.configuration) {
            if (mapping.schemaJson.trimmed().isEmpty())
                return fail(QStringLiteral("Configuration mapping schema is required: %1").arg(mapping.publicId));
            const auto properties = (*component)->properties();
            const bool propertyExists = std::any_of(properties.cbegin(), properties.cend(), [&mapping](const QVariant &value) {
                return value.toMap().value(QStringLiteral("id")).toString() == mapping.internalObjectId;
            }) || (*component)->hasDynamicProperty(mapping.internalObjectId);
            if (!propertyExists)
                return fail(QStringLiteral("Configuration mapping target does not exist: %1").arg(mapping.internalObjectId));
            if (configIds.contains(mapping.publicId))
                return fail(QStringLiteral("Configuration public interface IDs must be unique."));
            configIds.insert(mapping.publicId);
            auto *interface = candidate.add_configuration_interfaces();
            interface->set_public_id(mapping.publicId.toStdString());
            interface->set_schema_json(mapping.schemaJson.toStdString());
            interface->set_internal_instance_id(mapping.internalInstanceId.toStdString());
            interface->set_internal_property_id(mapping.internalObjectId.toStdString());
        } else {
            const auto ports = (*component)->ports();
            const bool portExists = std::any_of(ports.cbegin(), ports.cend(), [&mapping](const QVariant &value) {
                const QVariantMap port = value.toMap();
                const int direction = port.value(QStringLiteral("direction")).toString() == QStringLiteral("input")
                    ? cme::runtime::v1::PORT_DIRECTION_INPUT : cme::runtime::v1::PORT_DIRECTION_OUTPUT;
                return port.value(QStringLiteral("id")).toString() == mapping.internalObjectId
                    && direction == mapping.direction
                    && port.value(QStringLiteral("messageType")).toString() == mapping.messageType;
            });
            if (!portExists)
                return fail(QStringLiteral("Data mapping target is missing or incompatible: %1").arg(mapping.internalObjectId));
            if (dataIds.contains(mapping.publicId))
                return fail(QStringLiteral("Data public interface IDs must be unique."));
            dataIds.insert(mapping.publicId);
            auto *interface = candidate.add_data_interfaces();
            interface->set_public_id(mapping.publicId.toStdString());
            interface->set_direction(static_cast<cme::runtime::v1::PortDirection>(mapping.direction));
            interface->set_message_type(mapping.messageType.toStdString());
            interface->set_internal_instance_id(mapping.internalInstanceId.toStdString());
            interface->set_internal_port_id(mapping.internalObjectId.toStdString());
        }
    }
    candidate.set_integrity_sha256(integrityDigest(candidate).toStdString());
    if (!validate(candidate, error))
        return false;
    *output = std::move(candidate);
    return true;
}

bool GraphComponentPackageContract::validate(
    const cme::package::v1::GraphComponentPackage &package, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (package.identity().empty() || package.version().empty() || package.name().empty())
        return fail(QStringLiteral("Package identity, version, and name are required."));
    if (package.definition().graph_id() != package.identity()
        || package.definition().graph_version() != package.version())
        return fail(QStringLiteral("Package definition identity/version must match its envelope."));
    QSet<QString> dataIds;
    QSet<QString> allPublicIds;
    QSet<QString> componentIds;
    for (const auto &component : package.definition().components()) {
        if (component.instance_id().empty() || componentIds.contains(QString::fromStdString(component.instance_id())))
            return fail(QStringLiteral("Component instance IDs must be non-empty and unique."));
        componentIds.insert(QString::fromStdString(component.instance_id()));
    }
    QSet<QString> routeIds;
    for (const auto &route : package.definition().routes()) {
        if (route.connection_id().empty() || routeIds.contains(QString::fromStdString(route.connection_id()))
            || !componentIds.contains(QString::fromStdString(route.source_instance_id()))
            || !componentIds.contains(QString::fromStdString(route.target_instance_id())))
            return fail(QStringLiteral("Package route IDs must be unique and route endpoints must exist."));
        routeIds.insert(QString::fromStdString(route.connection_id()));
    }
    for (const auto &interface : package.data_interfaces()) {
        const QString id = QString::fromStdString(interface.public_id());
        if (id.isEmpty() || dataIds.contains(id))
            return fail(QStringLiteral("Data interface public IDs must be non-empty and unique."));
        dataIds.insert(id);
        if (allPublicIds.contains(id))
            return fail(QStringLiteral("Public interface IDs must be unique across interface categories."));
        allPublicIds.insert(id);
        bool mapped = false;
        for (const auto &component : package.definition().components()) {
            if (component.instance_id() != interface.internal_instance_id())
                continue;
            for (const auto &port : component.ports()) {
                if (port.port_id() == interface.internal_port_id()
                    && port.direction() == interface.direction()
                    && port.message_type() == interface.message_type())
                    mapped = true;
            }
        }
        if (!mapped)
            return fail(QStringLiteral("Data interface mapping is missing or incompatible: %1").arg(id));
    }
    QSet<QString> configIds;
    for (const auto &interface : package.configuration_interfaces()) {
        const QString id = QString::fromStdString(interface.public_id());
        if (id.isEmpty() || configIds.contains(id))
            return fail(QStringLiteral("Configuration interface public IDs must be non-empty and unique."));
        configIds.insert(id);
        if (allPublicIds.contains(id))
            return fail(QStringLiteral("Public interface IDs must be unique across interface categories."));
        allPublicIds.insert(id);
        if (interface.schema_json().empty())
            return fail(QStringLiteral("Configuration interface schema is required: %1").arg(id));
        bool mapped = false;
        for (const auto &component : package.definition().components()) {
            if (component.instance_id() == interface.internal_instance_id()
                && component.properties().find(interface.internal_property_id()) != component.properties().end())
                mapped = true;
        }
        if (!mapped)
            return fail(QStringLiteral("Configuration interface mapping does not resolve: %1").arg(id));
    }
    if (package.integrity_sha256().size() != 32
        || QByteArray::fromStdString(package.integrity_sha256()) != integrityDigest(package))
        return fail(QStringLiteral("Package integrity check failed."));
    if (error)
        error->clear();
    return true;
}

} // namespace cme::editor

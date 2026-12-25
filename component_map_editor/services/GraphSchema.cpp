#include "GraphSchema.h"

#include <QJsonArray>

namespace GraphSchema
{

namespace Keys
{

const QString& graphId()
{
    static const QString key = QStringLiteral("id");
    return key;
}
const QString& graphTitle()
{
    static const QString key = QStringLiteral("title");
    return key;
}
const QString& graphStartComponentId()
{
    static const QString key = QStringLiteral("startComponentId");
    return key;
}
const QString& coordinateSystem()
{
    static const QString key = QStringLiteral("coordinateSystem");
    return key;
}
const QString& components()
{
    static const QString key = QStringLiteral("components");
    return key;
}
const QString& connections()
{
    static const QString key = QStringLiteral("connections");
    return key;
}

const QString& componentId()
{
    static const QString key = QStringLiteral("id");
    return key;
}
const QString& componentTitle()
{
    static const QString key = QStringLiteral("title");
    return key;
}
const QString& componentContent()
{
    static const QString key = QStringLiteral("content");
    return key;
}
const QString& componentIcon()
{
    static const QString key = QStringLiteral("icon");
    return key;
}
const QString& componentX()
{
    static const QString key = QStringLiteral("x");
    return key;
}
const QString& componentY()
{
    static const QString key = QStringLiteral("y");
    return key;
}
const QString& componentWidth()
{
    static const QString key = QStringLiteral("width");
    return key;
}
const QString& componentHeight()
{
    static const QString key = QStringLiteral("height");
    return key;
}
const QString& componentShape()
{
    static const QString key = QStringLiteral("shape");
    return key;
}
const QString& componentColor()
{
    static const QString key = QStringLiteral("color");
    return key;
}
const QString& componentType()
{
    static const QString key = QStringLiteral("type");
    return key;
}
const QString& componentIdentity()
{
    static const QString key = QStringLiteral("componentIdentity");
    return key;
}
const QString& componentVersion()
{
    static const QString key = QStringLiteral("componentVersion");
    return key;
}
const QString& componentMetadataSnapshot()
{
    static const QString key = QStringLiteral("metadataSnapshot");
    return key;
}

const QString& properties()
{
    static const QString key = QStringLiteral("properties");
    return key;
}

const QString& connectionId()
{
    static const QString key = QStringLiteral("id");
    return key;
}
const QString& connectionSourceId()
{
    static const QString key = QStringLiteral("sourceId");
    return key;
}
const QString& connectionTargetId()
{
    static const QString key = QStringLiteral("targetId");
    return key;
}
const QString& connectionLabel()
{
    static const QString key = QStringLiteral("label");
    return key;
}
const QString& connectionTokenKey()
{
    static const QString key = QStringLiteral("tokenKey");
    return key;
}
const QString& connectionOutputKey()
{
    static const QString key = QStringLiteral("outputKey");
    return key;
}
const QString& connectionSourceSide()
{
    static const QString key = QStringLiteral("sourceSide");
    return key;
}
const QString& connectionTargetSide()
{
    static const QString key = QStringLiteral("targetSide");
    return key;
}

} // namespace Keys

namespace CoordinateSystem
{

const QString& current()
{
    static const QString value = QStringLiteral("world-center-y-down-v3");
    return value;
}

} // namespace CoordinateSystem

QStringList componentFieldOrder()
{
    return {Keys::componentId(),    Keys::componentTitle(), Keys::componentContent(), Keys::componentIcon(),
            Keys::componentX(),     Keys::componentY(),     Keys::componentWidth(),   Keys::componentHeight(),
            Keys::componentShape(), Keys::componentColor(), Keys::componentType(),
            Keys::componentIdentity(), Keys::componentVersion(), Keys::componentMetadataSnapshot()};

// Identity, version, and metadata snapshot are persisted independently from
// dynamic instance properties so unavailable descriptors remain reproducible.
}

QStringList connectionFieldOrder()
{
    return {Keys::connectionId(),        Keys::connectionSourceId(), Keys::connectionTargetId(),
            Keys::connectionLabel(),     Keys::connectionTokenKey(), Keys::connectionOutputKey(),
            Keys::connectionSourceSide(), Keys::connectionTargetSide()};
}

ConnectionModel::Side normalizeConnectionSide(int sideValue)
{
    switch (sideValue)
    {
        case ConnectionModel::SideTop:
        case ConnectionModel::SideRight:
        case ConnectionModel::SideBottom:
        case ConnectionModel::SideLeft:
        case ConnectionModel::SideAuto:
            return static_cast<ConnectionModel::Side>(sideValue);
        default:
            return ConnectionModel::SideAuto;
    }
}

QJsonObject componentToJson(const ComponentModel* component)
{
    QJsonObject obj;
    if (!component)
        return obj;

    obj[Keys::componentId()] = component->id();
    obj[Keys::componentTitle()] = component->title();
    obj[Keys::componentContent()] = component->content();
    obj[Keys::componentIcon()] = component->icon();
    obj[Keys::componentX()] = component->x();
    obj[Keys::componentY()] = component->y();
    obj[Keys::componentWidth()] = component->width();
    obj[Keys::componentHeight()] = component->height();
    obj[Keys::componentShape()] = component->shape();
    obj[Keys::componentColor()] = component->color();
    obj[Keys::componentType()] = component->type();
    if (!component->componentIdentity().isEmpty())
        obj[Keys::componentIdentity()] = component->componentIdentity();
    if (!component->componentVersion().isEmpty())
        obj[Keys::componentVersion()] = component->componentVersion();
    if (!component->metadataSnapshot().isEmpty())
        obj[Keys::componentMetadataSnapshot()] = component->metadataSnapshot();
    if (!component->descriptorMetadata().isEmpty())
        obj[QStringLiteral("descriptorMetadata")] = QJsonObject::fromVariantMap(component->descriptorMetadata());

    const QList<QByteArray> dynNames = component->dynamicPropertyNames();
    if (!dynNames.isEmpty())
    {
        QJsonObject propsObj;
        for (const QByteArray& name : dynNames)
            propsObj[QString::fromUtf8(name)] = QJsonValue::fromVariant(component->property(name.constData()));
        obj[Keys::properties()] = propsObj;
    }

    return obj;
}

QJsonObject connectionToJson(const ConnectionModel* connection)
{
    QJsonObject obj;
    if (!connection)
        return obj;

    obj[Keys::connectionId()] = connection->id();
    obj[Keys::connectionSourceId()] = connection->sourceId();
    obj[Keys::connectionTargetId()] = connection->targetId();
    obj[Keys::connectionLabel()] = connection->label();
    if (!connection->tokenKey().isEmpty())
        obj[Keys::connectionTokenKey()] = connection->tokenKey();
    if (!connection->outputKey().isEmpty())
        obj[Keys::connectionOutputKey()] = connection->outputKey();
    obj[Keys::connectionSourceSide()] = static_cast<int>(connection->sourceSide());
    obj[Keys::connectionTargetSide()] = static_cast<int>(connection->targetSide());

    const QList<QByteArray> dynNames = connection->dynamicPropertyNames();
    if (!dynNames.isEmpty())
    {
        QJsonObject propsObj;
        for (const QByteArray& name : dynNames)
            propsObj[QString::fromUtf8(name)] = QJsonValue::fromVariant(connection->property(name.constData()));
        obj[Keys::properties()] = propsObj;
    }

    return obj;
}

ComponentModel* componentFromCanonicalJson(const QJsonObject& obj)
{
    const qreal width = obj[Keys::componentWidth()].toDouble(96.0);
    const qreal height = obj[Keys::componentHeight()].toDouble(96.0);
    const QString title = obj[Keys::componentTitle()].toString();

    auto* component = new ComponentModel(obj[Keys::componentId()].toString(), title, obj[Keys::componentX()].toDouble(),
                                         obj[Keys::componentY()].toDouble(),
                                         obj[Keys::componentColor()].toString(QStringLiteral("#4fc3f7")),
                                         obj[Keys::componentType()].toString(QStringLiteral("default")));

    component->setWidth(width);
    component->setHeight(height);
    component->setShape(obj[Keys::componentShape()].toString(QStringLiteral("rounded")));
    component->setTitle(title);
    component->setContent(obj[Keys::componentContent()].toString());
    component->setIcon(obj[Keys::componentIcon()].toString());
    component->setComponentIdentity(obj[Keys::componentIdentity()].toString());
    component->setComponentVersion(obj[Keys::componentVersion()].toString());
    component->setMetadataSnapshot(obj[Keys::componentMetadataSnapshot()].toString());
    component->setDescriptorMetadata(obj.value(QStringLiteral("descriptorMetadata")).toObject().toVariantMap());
    component->setPorts(obj.value(QStringLiteral("ports")).toArray().toVariantList());
    const QVariantMap descriptor = component->descriptorMetadata();
    component->setProperties(descriptor.value(QStringLiteral("properties")).toList());
    component->setOutputProperties(descriptor.value(QStringLiteral("outputProperties")).toList());
    component->setExecutionMetadata(descriptor.value(QStringLiteral("executionMetadata")).toMap());

    const QJsonObject propsObj = obj[Keys::properties()].toObject();
    for (auto it = propsObj.begin(); it != propsObj.end(); ++it)
        component->setProperty(it.key().toUtf8().constData(), it.value().toVariant());

    return component;
}

ConnectionModel* connectionFromCanonicalJson(const QJsonObject& obj)
{
    auto* connection =
        new ConnectionModel(obj[Keys::connectionId()].toString(), obj[Keys::connectionSourceId()].toString(),
                            obj[Keys::connectionTargetId()].toString(), obj[Keys::connectionLabel()].toString());

    connection->setTokenKey(obj[Keys::connectionTokenKey()].toString());
    connection->setOutputKey(obj[Keys::connectionOutputKey()].toString());
    connection->setSourceSide(
        normalizeConnectionSide(obj[Keys::connectionSourceSide()].toInt(static_cast<int>(ConnectionModel::SideAuto))));
    connection->setTargetSide(
        normalizeConnectionSide(obj[Keys::connectionTargetSide()].toInt(static_cast<int>(ConnectionModel::SideAuto))));

    const QJsonObject propsObj = obj[Keys::properties()].toObject();
    for (auto it = propsObj.begin(); it != propsObj.end(); ++it)
        connection->setProperty(it.key().toUtf8().constData(), it.value().toVariant());

    return connection;
}

} // namespace GraphSchema

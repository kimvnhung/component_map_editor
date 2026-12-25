#include "GraphModel.h"

#include <QtAlgorithms>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <base_log.h>

GraphModel::GraphModel(QObject* parent) : QObject(parent) {}

ComponentModel* GraphModel::firstComponentByIdLinear(const QString& id) const
{
    for (ComponentModel* component : m_components)
    {
        if (component && component->id() == id)
            return component;
    }
    return nullptr;
}

ConnectionModel* GraphModel::firstConnectionByIdLinear(const QString& id) const
{
    for (ConnectionModel* connection : m_connections)
    {
        if (connection && connection->id() == id)
            return connection;
    }
    return nullptr;
}

void GraphModel::attachComponent(ComponentModel* component)
{
    if (!component)
        return;

    QObject::disconnect(component, &ComponentModel::idChanged, this, nullptr);

    m_componentTrackedIds.insert(component, component->id());
    if (!m_componentIndex.contains(component->id()))
        m_componentIndex.insert(component->id(), component);

    QObject::connect(component, &ComponentModel::idChanged, this,
                     [this, component]() { onTrackedComponentIdChanged(component); });
}

void GraphModel::detachComponent(ComponentModel* component)
{
    if (!component)
        return;

    QObject::disconnect(component, nullptr, this, nullptr);

    const QString oldId = m_componentTrackedIds.take(component);
    if (!oldId.isNull() && m_componentIndex.value(oldId) == component)
    {
        ComponentModel* replacement = firstComponentByIdLinear(oldId);
        if (replacement)
            m_componentIndex.insert(oldId, replacement);
        else
            m_componentIndex.remove(oldId);
    }
}

void GraphModel::attachConnection(ConnectionModel* connection)
{
    if (!connection)
        return;

    QObject::disconnect(connection, &ConnectionModel::idChanged, this, nullptr);

    m_connectionTrackedIds.insert(connection, connection->id());
    if (!m_connectionIndex.contains(connection->id()))
        m_connectionIndex.insert(connection->id(), connection);

    QObject::connect(connection, &ConnectionModel::idChanged, this,
                     [this, connection]() { onTrackedConnectionIdChanged(connection); });
}

void GraphModel::detachConnection(ConnectionModel* connection)
{
    if (!connection)
        return;

    QObject::disconnect(connection, nullptr, this, nullptr);

    const QString oldId = m_connectionTrackedIds.take(connection);
    if (!oldId.isNull() && m_connectionIndex.value(oldId) == connection)
    {
        ConnectionModel* replacement = firstConnectionByIdLinear(oldId);
        if (replacement)
            m_connectionIndex.insert(oldId, replacement);
        else
            m_connectionIndex.remove(oldId);
    }
}

void GraphModel::onTrackedComponentIdChanged(ComponentModel* component)
{
    if (!component)
        return;

    const QString oldId = m_componentTrackedIds.value(component);
    const QString newId = component->id();
    if (oldId == newId)
        return;

    m_componentTrackedIds[component] = newId;

    if (m_componentIndex.value(oldId) == component)
    {
        ComponentModel* replacement = firstComponentByIdLinear(oldId);
        if (replacement)
            m_componentIndex.insert(oldId, replacement);
        else
            m_componentIndex.remove(oldId);
    }

    ComponentModel* currentFirst = m_componentIndex.value(newId, nullptr);
    if (!currentFirst)
    {
        m_componentIndex.insert(newId, component);
    }
    else if (currentFirst != component)
    {
        const int changedPos = m_components.indexOf(component);
        const int currentPos = m_components.indexOf(currentFirst);
        if (changedPos != -1 && (currentPos == -1 || changedPos < currentPos))
            m_componentIndex.insert(newId, component);
    }

#ifdef QT_DEBUG
    if (!m_batchMode)
        assertIndexIntegrity();
#endif
}

void GraphModel::onTrackedConnectionIdChanged(ConnectionModel* connection)
{
    if (!connection)
        return;

    const QString oldId = m_connectionTrackedIds.value(connection);
    const QString newId = connection->id();
    if (oldId == newId)
        return;

    m_connectionTrackedIds[connection] = newId;

    if (m_connectionIndex.value(oldId) == connection)
    {
        ConnectionModel* replacement = firstConnectionByIdLinear(oldId);
        if (replacement)
            m_connectionIndex.insert(oldId, replacement);
        else
            m_connectionIndex.remove(oldId);
    }

    ConnectionModel* currentFirst = m_connectionIndex.value(newId, nullptr);
    if (!currentFirst)
    {
        m_connectionIndex.insert(newId, connection);
    }
    else if (currentFirst != connection)
    {
        const int changedPos = m_connections.indexOf(connection);
        const int currentPos = m_connections.indexOf(currentFirst);
        if (changedPos != -1 && (currentPos == -1 || changedPos < currentPos))
            m_connectionIndex.insert(newId, connection);
    }

#ifdef QT_DEBUG
    if (!m_batchMode)
        assertIndexIntegrity();
#endif
}

#ifdef QT_DEBUG
bool GraphModel::verifyComponentIndexIntegrity() const
{
    if (m_componentTrackedIds.size() != m_components.size())
        return false;

    for (ComponentModel* component : m_components)
    {
        if (!component)
            return false;
        if (!m_componentTrackedIds.contains(component))
            return false;
        if (m_componentTrackedIds.value(component) != component->id())
            return false;
    }

    for (auto it = m_componentIndex.constBegin(); it != m_componentIndex.constEnd(); ++it)
    {
        if (it.value() != firstComponentByIdLinear(it.key()))
            return false;
    }

    for (ComponentModel* component : m_components)
    {
        ComponentModel* expected = firstComponentByIdLinear(component->id());
        if (expected && m_componentIndex.value(component->id()) != expected)
            return false;
    }

    return true;
}

bool GraphModel::verifyConnectionIndexIntegrity() const
{
    if (m_connectionTrackedIds.size() != m_connections.size())
        return false;

    for (ConnectionModel* connection : m_connections)
    {
        if (!connection)
            return false;
        if (!m_connectionTrackedIds.contains(connection))
            return false;
        if (m_connectionTrackedIds.value(connection) != connection->id())
            return false;
    }

    for (auto it = m_connectionIndex.constBegin(); it != m_connectionIndex.constEnd(); ++it)
    {
        if (it.value() != firstConnectionByIdLinear(it.key()))
            return false;
    }

    for (ConnectionModel* connection : m_connections)
    {
        ConnectionModel* expected = firstConnectionByIdLinear(connection->id());
        if (expected && m_connectionIndex.value(connection->id()) != expected)
            return false;
    }

    return true;
}

void GraphModel::assertIndexIntegrity() const
{
    const bool ok = verifyComponentIndexIntegrity() && verifyConnectionIndexIntegrity();
    Q_ASSERT_X(ok, "GraphModel::assertIndexIntegrity", "GraphModel internal id index diverged from source collections");
}

QString GraphModel::title() const
{
    return m_title;
}

void GraphModel::setTitle(const QString& newTitle)
{
    if (m_title == newTitle)
        return;
    m_title = newTitle;
    emit titleChanged();
}
#endif

bool GraphModel::hasValidStartComponent() const
{
    if (m_startComponentId.isEmpty())
        return false;

    return m_componentIndex.contains(m_startComponentId);
}

QString GraphModel::startComponentId() const
{
    return m_startComponentId;
}

void GraphModel::setStartComponentId(const QString& newStartComponentId)
{
    if (m_startComponentId == newStartComponentId)
        return;
    m_startComponentId = newStartComponentId;
    emit startComponentIdChanged();
}

QString GraphModel::id() const
{
    return m_id;
}

void GraphModel::setId(const QString& newId)
{
    if (m_id == newId)
        return;
    m_id = newId;
    emit idChanged();
}

QVariantList GraphModel::componentsVariant() const
{
    QVariantList list;
    list.reserve(m_components.size());
    for (ComponentModel* component : m_components)
        list.append(QVariant::fromValue(component));
    return list;
}

QVariantList GraphModel::connectionsVariant() const
{
    QVariantList list;
    list.reserve(m_connections.size());
    for (ConnectionModel* connection : m_connections)
        list.append(QVariant::fromValue(connection));
    return list;
}

int GraphModel::componentCount() const
{
    return m_components.size();
}
int GraphModel::connectionCount() const
{
    return m_connections.size();
}

const QList<ComponentModel*>& GraphModel::componentList() const
{
    return m_components;
}
const QList<ConnectionModel*>& GraphModel::connectionList() const
{
    return m_connections;
}

void GraphModel::replaceStateFrom(const GraphModel &source)
{
    beginBatchUpdate();
    clear();
    setId(source.id());
    setTitle(source.title());
    setStartComponentId(source.startComponentId());
    for (const ComponentModel *component : source.componentList())
    {
        if (!component)
            continue;
        auto *copy = new ComponentModel(component->id(), component->title(), component->x(), component->y(),
                                        component->color(), component->type());
        copy->setWidth(component->width());
        copy->setHeight(component->height());
        copy->setShape(component->shape());
        copy->setContent(component->content());
        copy->setIcon(component->icon());
        copy->setComponentIdentity(component->componentIdentity());
        copy->setComponentVersion(component->componentVersion());
        copy->setMetadataSnapshot(component->metadataSnapshot());
        copy->setDescriptorMetadata(component->descriptorMetadata());
        const QJsonObject metadata = QJsonDocument::fromJson(component->metadataSnapshot().toUtf8()).object();
        const QJsonObject propertyValues = metadata.value(QStringLiteral("properties")).toObject();
        for (auto it = propertyValues.begin(); it != propertyValues.end(); ++it)
            copy->setProperty(it.key().toUtf8().constData(), it.value().toVariant());
        copy->setPorts(component->ports());
        copy->setProperties(component->properties());
        copy->setOutputProperties(component->outputProperties());
        copy->setExecutionMetadata(component->executionMetadata());
        for (const QByteArray &name : component->dynamicPropertyNames())
            copy->setProperty(name.constData(), component->property(name.constData()));
        addComponent(copy);
    }
    for (const ConnectionModel *connection : source.connectionList())
    {
        if (!connection)
            continue;
        auto *copy = new ConnectionModel(connection->id(), connection->sourceId(),
                                         connection->targetId(), connection->label());
        copy->setTokenKey(connection->tokenKey());
        copy->setOutputKey(connection->outputKey());
        copy->setSourceSide(connection->sourceSide());
        copy->setTargetSide(connection->targetSide());
        addConnection(copy);
    }
    setStartComponentId(source.startComponentId());
    endBatchUpdate();
}

bool GraphModel::appendStateFrom(const GraphModel &source, const QString &instancePrefix)
{
    QSet<QString> componentIds;
    QSet<QString> connectionIds;
    for (const auto *item : m_components)
        if (item) componentIds.insert(item->id());
    for (const auto *item : m_connections)
        if (item) connectionIds.insert(item->id());

    QHash<QString, QString> ids;
    for (const auto *component : source.componentList()) {
        if (!component) return false;
        QString id = instancePrefix + component->id();
        if (id.isEmpty() || componentIds.contains(id)) return false;
        componentIds.insert(id);
        ids.insert(component->id(), id);
    }
    for (const auto *connection : source.connectionList()) {
        if (!connection || connectionIds.contains(instancePrefix + connection->id())) return false;
        if (!ids.contains(connection->sourceId()) || !ids.contains(connection->targetId())) return false;
        connectionIds.insert(instancePrefix + connection->id());
    }

    beginBatchUpdate();
    for (const auto *component : source.componentList()) {
        auto *copy = new ComponentModel(ids.value(component->id()), component->title(), component->x(), component->y(),
                                        component->color(), component->type());
        copy->setWidth(component->width());
        copy->setHeight(component->height());
        copy->setShape(component->shape());
        copy->setContent(component->content());
        copy->setIcon(component->icon());
        copy->setComponentIdentity(component->componentIdentity());
        copy->setComponentVersion(component->componentVersion());
        copy->setMetadataSnapshot(component->metadataSnapshot());
        copy->setDescriptorMetadata(component->descriptorMetadata());
        copy->setPorts(component->ports());
        copy->setProperties(component->properties());
        copy->setOutputProperties(component->outputProperties());
        copy->setExecutionMetadata(component->executionMetadata());
        for (const auto &name : component->dynamicPropertyNames())
            copy->setProperty(name.constData(), component->property(name.constData()));
        addComponent(copy);
    }
    for (const auto *connection : source.connectionList()) {
        auto *copy = new ConnectionModel(instancePrefix + connection->id(), ids.value(connection->sourceId()),
                                         ids.value(connection->targetId()), connection->label());
        copy->setTokenKey(connection->tokenKey());
        copy->setOutputKey(connection->outputKey());
        copy->setSourceSide(connection->sourceSide());
        copy->setTargetSide(connection->targetSide());
        addConnection(copy);
    }
    endBatchUpdate();
    return true;
}

void GraphModel::addComponent(ComponentModel* component)
{
    if (!component)
        return;

    // In batch mode skip duplicate check; caller guarantees unique IDs.
    if (!m_batchMode && m_componentIndex.contains(component->id()))
        return;

    // ignore if component ID is empty
    if (component->id().isEmpty())
        return;

    component->setParent(this);
    m_components.append(component);
    attachComponent(component);
    emit componentAdded(component);
    if (!m_batchMode)
        emit componentsChanged();

#ifdef QT_DEBUG
    if (!m_batchMode)
        assertIndexIntegrity();
#endif

    // auto set start component if not set
    if (startComponentId().isEmpty())
        setStartComponentId(component->id());
}

bool GraphModel::removeComponent(const QString& id)
{
    ComponentModel* component = m_componentIndex.value(id, nullptr);
    if (!component)
        return false;

    const int index = m_components.indexOf(component);
    if (index < 0)
        return false;

    m_components.takeAt(index);
    detachComponent(component);
    emit componentRemoved(id);
    emit componentsChanged();
    component->setParent(nullptr);

#ifdef QT_DEBUG
    if (!m_batchMode)
        assertIndexIntegrity();
#endif

    // auto unset start component if it was the removed component
    if (startComponentId() == id)
    {
        // set start component to the first available component, if any
        if (!m_components.isEmpty())
            setStartComponentId(m_components.first()->id());
        else
            setStartComponentId(QString());
    }

    return true;
}

ComponentModel* GraphModel::componentById(const QString& id) const
{
    return m_componentIndex.value(id, nullptr);
}

void GraphModel::addConnection(ConnectionModel* connection)
{
    if (!connection)
        return;
    // In batch mode skip duplicate check; caller guarantees unique IDs.
    if (!m_batchMode && m_connectionIndex.contains(connection->id()))
        return;

    connection->setParent(this);
    m_connections.append(connection);
    attachConnection(connection);
    emit connectionAdded(connection);
    if (!m_batchMode)
        emit connectionsChanged();

#ifdef QT_DEBUG
    if (!m_batchMode)
        assertIndexIntegrity();
#endif
}

bool GraphModel::removeConnection(const QString& id)
{
    ConnectionModel* connection = m_connectionIndex.value(id, nullptr);
    if (!connection)
        return false;

    const int index = m_connections.indexOf(connection);
    if (index < 0)
        return false;

    m_connections.takeAt(index);
    detachConnection(connection);
    emit connectionRemoved(id);
    emit connectionsChanged();
    connection->setParent(nullptr);

#ifdef QT_DEBUG
    assertIndexIntegrity();
#endif

    return true;
}

ConnectionModel* GraphModel::connectionById(const QString& id) const
{
    return m_connectionIndex.value(id, nullptr);
}

void GraphModel::clear()
{
    if (!m_connections.isEmpty())
    {
        for (ConnectionModel* connection : std::as_const(m_connections))
            detachConnection(connection);
        qDeleteAll(m_connections);
        m_connections.clear();
        m_connectionIndex.clear();
        m_connectionTrackedIds.clear();
        if (!m_batchMode)
            emit connectionsChanged();
    }
    if (!m_components.isEmpty())
    {
        for (ComponentModel* component : std::as_const(m_components))
            detachComponent(component);
        qDeleteAll(m_components);
        m_components.clear();
        m_componentIndex.clear();
        m_componentTrackedIds.clear();
        if (!m_batchMode)
            emit componentsChanged();
    }

#ifdef QT_DEBUG
    assertIndexIntegrity();
#endif

    setStartComponentId(QString());
}

void GraphModel::beginBatchUpdate()
{
    m_batchMode = true;

#ifdef QT_DEBUG
    assertIndexIntegrity();
#endif
}

void GraphModel::endBatchUpdate()
{
    m_batchMode = false;

#ifdef QT_DEBUG
    assertIndexIntegrity();
#endif

    emit componentsChanged();
    emit connectionsChanged();
}

bool GraphModel::setDynamicProperty(const QString& name, const QVariant& value)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty())
        return false;

    const QByteArray utf8Name = trimmedName.toUtf8();
    return QObject::setProperty(utf8Name.constData(), value);
}

bool GraphModel::hasDynamicProperty(const QString& name) const
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty())
        return false;

    const QByteArray utf8Name = trimmedName.toUtf8();
    return QObject::dynamicPropertyNames().contains(utf8Name);
}

QVariant GraphModel::dynamicPropertyValue(const QString& name) const
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty())
        return {};

    const QByteArray utf8Name = trimmedName.toUtf8();
    return QObject::property(utf8Name.constData());
}

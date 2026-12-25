#include "EditorFacade.h"

ComponentMapEditorFacade::ComponentMapEditorFacade(QObject *parent)
    : QObject(parent)
    , m_contracts(ExtensionApiVersion{1, 0, 0})
    , m_typeRegistry(this)
    , m_graph(this)
    , m_undoStack(this)
    , m_controller(this)
    , m_validationService(this)
    , m_propertySchemaRegistry(this)
    , m_dynamicOptionsRegistry(this)
    , m_exportService(this)
    , m_packageService(this)
{
    m_controller.setGraph(&m_graph);
    m_dynamicOptionsRegistry.setGraph(&m_graph);
    m_dynamicOptionsRegistry.setPropertySchemaRegistry(&m_propertySchemaRegistry);
    m_controller.setUndoStack(&m_undoStack);
    m_controller.setTypeRegistry(&m_typeRegistry);
    m_validationService.rebuildValidationFromRegistry(m_contracts);
}

bool ComponentMapEditorFacade::registerComponentType(const IComponentTypeProvider *provider,
                                                       QString *error)
{
    if (!m_contracts.registerComponentTypeProvider(provider, error))
        return false;
    rebuildRegistries();
    return true;
}

bool ComponentMapEditorFacade::registerConnectionPolicy(const IConnectionPolicyProvider *provider,
                                                         QString *error)
{
    if (!m_contracts.registerConnectionPolicyProvider(provider, error))
        return false;
    rebuildRegistries();
    return true;
}

bool ComponentMapEditorFacade::registerValidationProvider(const IValidationProvider *provider,
                                                          QString *error)
{
    if (!m_contracts.registerValidationProvider(provider, error))
        return false;
    rebuildRegistries();
    return true;
}

bool ComponentMapEditorFacade::registerPropertySchemaProvider(
    const IPropertySchemaProvider *provider, QString *error)
{
    if (!m_contracts.registerPropertySchemaProvider(provider, error))
        return false;
    rebuildRegistries();
    return true;
}

void ComponentMapEditorFacade::replaceComponentTypesFromRuntimeCatalog(const QVariantList &descriptors)
{
    m_typeRegistry.replaceFromRuntimeCatalog(descriptors);
    m_propertySchemaRegistry.replaceFromRuntimeCatalog(descriptors);
}

QString ComponentMapEditorFacade::createComponent(const QString &typeId, qreal x, qreal y)
{
    return m_controller.createComponent(typeId, x, y);
}

QString ComponentMapEditorFacade::cloneComponent(const QString &sourceId,
                                                  qreal offsetX,
                                                  qreal offsetY)
{
    return m_controller.duplicateComponent(sourceId, offsetX, offsetY);
}

bool ComponentMapEditorFacade::removeComponent(const QString &componentId)
{
    if (!m_graph.componentById(componentId))
        return false;
    m_undoStack.pushRemoveComponent(&m_graph, componentId);
    return m_graph.componentById(componentId) == nullptr;
}

bool ComponentMapEditorFacade::setComponentProperty(const QString &componentId,
                                                     const QString &propertyName,
                                                     const QVariant &value)
{
    auto *component = m_graph.componentById(componentId);
    if (!component || propertyName.trimmed().isEmpty())
        return false;
    m_undoStack.pushSetComponentProperty(component, propertyName, value);
    return component->dynamicPropertyValue(propertyName) == value;
}

QString ComponentMapEditorFacade::connectPorts(const QString &sourceId, const QString &targetId)
{
    return m_controller.connectComponents(sourceId, targetId);
}

bool ComponentMapEditorFacade::validateGraph()
{
    return m_validationService.validate(&m_graph);
}

QVariantList ComponentMapEditorFacade::validationErrors()
{
    return m_validationService.validationIssues(&m_graph);
}

bool ComponentMapEditorFacade::clearGraph()
{
    m_undoStack.pushClearGraph(&m_graph);
    return m_graph.componentCount() == 0 && m_graph.connectionCount() == 0
        && m_graph.startComponentId().isEmpty();
}

bool ComponentMapEditorFacade::setConnectionOutputKey(const QString &connectionId, const QString &outputKey)
{
    auto *connection = m_graph.connectionById(connectionId);
    if (!connection)
        return false;
    const auto *source = m_graph.componentById(connection->sourceId());
    if (!source)
        return false;
    QStringList supportedKeys;
    const auto outputProperties = m_typeRegistry.componentTypeDescriptor(source->type())
                                      .value(QStringLiteral("outputProperties")).toList();
    for (const auto &property : outputProperties)
        supportedKeys.append(property.toMap().value(QStringLiteral("id")).toString());
    if (!outputKey.isEmpty() && !supportedKeys.contains(outputKey))
        return false;
    if (connection->outputKey() == outputKey)
        return true;
    m_undoStack.pushSetConnectionProperty(connection, QStringLiteral("outputKey"), outputKey);
    return connection->outputKey() == outputKey;
}

bool ComponentMapEditorFacade::setGraphIdentity(const QString &identity)
{
    if (identity.trimmed().isEmpty())
        return false;
    if (m_graph.title() == identity.trimmed())
        return true;
    m_undoStack.pushSetGraphProperty(&m_graph, QStringLiteral("title"), identity.trimmed());
    return m_graph.title() == identity.trimmed();
}

QByteArray ComponentMapEditorFacade::exportGraphComponentPackage(
    const QString &identity, const QString &version, const QString &name,
    const QVariantList &mappings, QString *error)
{
    return m_packageService.exportPackage(&m_graph, identity, version, name, mappings, error);
}

bool ComponentMapEditorFacade::importGraphComponentPackage(const QByteArray &bytes, QString *error)
{
    return m_packageService.importPackage(&m_graph, bytes, error);
}

bool ComponentMapEditorFacade::insertGraphComponentPackage(const QByteArray &bytes,
                                                            const QString &instancePrefix,
                                                            QString *error)
{
    GraphModel packageGraph;
    if (!m_packageService.decodePackage(bytes, &packageGraph, error))
        return false;
    if (!m_controller.appendGraph(&packageGraph, instancePrefix)) {
        if (error) *error = QStringLiteral("Package insertion conflicts with the current graph or violates graph invariants.");
        return false;
    }
    return true;
}

bool ComponentMapEditorFacade::exportGraphComponentPackageSnapshot(
    const QString &identity, const QString &version, const QString &name,
    const QVariantList &mappings, cme::package::v1::GraphComponentPackage *package,
    QString *error) const
{
    QList<cme::editor::GraphComponentPackageMapping> contractMappings;
    for (const auto &value : mappings) {
        const QVariantMap map = value.toMap();
        cme::editor::GraphComponentPackageMapping mapping;
        mapping.publicId = map.value(QStringLiteral("publicId")).toString();
        mapping.internalInstanceId = map.value(QStringLiteral("internalInstanceId")).toString();
        mapping.internalObjectId = map.value(QStringLiteral("internalObjectId")).toString();
        mapping.schemaJson = map.value(QStringLiteral("schemaJson")).toString();
        mapping.messageType = map.value(QStringLiteral("messageType")).toString();
        mapping.direction = map.value(QStringLiteral("direction")).toInt();
        mapping.configuration = map.value(QStringLiteral("configuration")).toBool();
        contractMappings.append(mapping);
    }
    return cme::editor::GraphComponentPackageContract::createSnapshot(
        &m_graph, identity, version, name, contractMappings, package, error);
}

void ComponentMapEditorFacade::rebuildRegistries()
{
    m_typeRegistry.rebuildFromRegistry(m_contracts);
    m_propertySchemaRegistry.rebuildFromRegistry(m_contracts);
    m_dynamicOptionsRegistry.rebuildFromRegistry(m_contracts);
    m_validationService.rebuildValidationFromRegistry(m_contracts);
}

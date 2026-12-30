#include "componentmapeditormanager.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "services/DeploymentGraphExporter.h"
#include <QDir>
#include <QUuid>
#include <QTimer>
#include <QThread>
#include <QMetaObject>
#include <base_log.h>
#include "extensions/contracts/ExtensionContractRegistry.h"

#define DEFAULT_EXTENSION_MANIFEST_DIR ""
#define DEFAULT_EXTENSION_RULE_FILE ""

ComponentMapEditorManager::ComponentMapEditorManager(QObject *parent)
    : QObject(parent)
    , m_extensionStartupLoader(new ExtensionStartupLoader())
    , m_componentTypeRegistry(new TypeRegistry())
    , m_propertySchemaRegistry(new PropertySchemaRegistry())
    , m_dynamicOptionsRegistry(new DynamicOptionsRegistry())
    , m_runtimeClient(std::make_unique<cme::editor::RuntimeClient>(QString()))
{
    log_set_source("editor");
    QString streamError;
    m_runtimeClient->subscribeRuntimeEvents([this](const cme::runtime::v1::RuntimeEventEnvelope &event) {
        QMetaObject::invokeMethod(this, [this, event] { applyRuntimeEvent(event); }, Qt::QueuedConnection);
    }, &streamError);
    if (!streamError.isEmpty()) {
        m_runtimeStreamState = QStringLiteral("disconnected");
        m_runtimeLastError = streamError;
    } else if (m_runtimeClient->address().isEmpty()) {
        m_runtimeStreamState = QStringLiteral("disconnected");
    }
    m_logSinkId = log_add_sink([this](const LogRecord &record) {
        m_logStore.append(record);
        if (QThread::currentThread() == thread()) {
            emit logRecordsChanged();
        } else {
            QMetaObject::invokeMethod(this, [this] { emit logRecordsChanged(); }, Qt::QueuedConnection);
        }
    });
}

ComponentMapEditorManager::ComponentMapEditorManager(const QString &packageStorePath, QObject *parent)
    : ComponentMapEditorManager(parent)
{
    configureGraphComponentPackageStore(packageStorePath);
}

ComponentMapEditorManager::~ComponentMapEditorManager()
{
    m_runtimeStreamState = QStringLiteral("stopping");
    if (m_runtimeClient)
        m_runtimeClient->stopRuntimeEventSubscription();
    delete m_ruleHotReloadService;
    m_ruleHotReloadService = nullptr;

    delete m_extensionStartupLoader;
    delete m_componentTypeRegistry;
    delete m_propertySchemaRegistry;
    delete m_dynamicOptionsRegistry;
    m_runtimeClient.reset();
    log_remove_sink(m_logSinkId);

    m_extensionStartupLoader = nullptr;
    m_componentTypeRegistry = nullptr;
    m_propertySchemaRegistry = nullptr;
    m_dynamicOptionsRegistry = nullptr;
}

void ComponentMapEditorManager::reloadComponentTypes()
{
    if (!m_extensionContracts) {
        LOGW("Cannot reload component types: extension contract registry is not set.");
        return;
    }

    m_componentTypeRegistry->rebuildFromRegistry(*m_extensionContracts);
}

bool ComponentMapEditorManager::refreshRuntimeCatalog()
{
    if (!m_runtimeClient || !m_componentTypeRegistry)
    {
        m_runtimeLastError = QStringLiteral("Runtime catalog is not configured.");
        emit runtimeStatusChanged();
        return false;
    }

    QVariantList descriptors;
    QString error;
    if (!m_runtimeClient->componentCatalog(QString(), QString(), QString(), &descriptors, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }

    m_runtimeCatalog = descriptors;
    m_componentTypeRegistry->overlayFromRuntimeCatalog(m_runtimeCatalog);
    if (m_propertySchemaRegistry)
        m_propertySchemaRegistry->replaceFromRuntimeCatalog(m_runtimeCatalog);
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

void ComponentMapEditorManager::applyRuntimeSnapshot(
    const cme::runtime::v1::RuntimeEventSnapshot &snapshot)
{
    QVariantList eventHistory;
    for (const auto &item : snapshot.event_history().items()) {
        QVariantMap entry;
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("status"), QString::fromStdString(item.status()));
        entry.insert(QStringLiteral("failureCode"), QString::fromStdString(item.failure_code()));
        entry.insert(QStringLiteral("failureMessage"), QString::fromStdString(item.failure_message()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        eventHistory.append(entry);
    }
    QVariantList rejections;
    for (const auto &item : snapshot.rejections().items()) {
        QVariantMap entry;
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("idempotencyKey"), QString::fromStdString(item.idempotency_key()));
        entry.insert(QStringLiteral("targetComponentId"), QString::fromStdString(item.target_component_id()));
        entry.insert(QStringLiteral("routeId"), QString::fromStdString(item.route_id()));
        entry.insert(QStringLiteral("reasonCode"), QString::fromStdString(item.reason_code()));
        entry.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(item.mailbox_depth()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        rejections.append(entry);
    }
    QVariantMap componentStatuses;
    for (const auto &item : snapshot.component_statuses()) {
        QVariantMap entry;
        entry.insert(QStringLiteral("found"), item.found());
        entry.insert(QStringLiteral("componentId"), QString::fromStdString(item.component_id()));
        entry.insert(QStringLiteral("componentType"), QString::fromStdString(item.component_type()));
        entry.insert(QStringLiteral("status"), QString::fromStdString(item.status()));
        entry.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(item.mailbox_depth()));
        entry.insert(QStringLiteral("state"), QByteArray(item.state().data(), static_cast<int>(item.state().size())));
        componentStatuses.insert(QString::fromStdString(item.component_id()), entry);
    }

    // Commit all snapshot models together only after the complete baseline is decoded.
    m_runtimeEventHistoryRecords = std::move(eventHistory);
    m_runtimeRejectionRecords = std::move(rejections);
    m_runtimeComponentStatuses = std::move(componentStatuses);
    emit runtimeEventHistoryRecordsChanged();
    emit runtimeRejectionRecordsChanged();
    emit runtimeComponentStatusesChanged();
    if (snapshot.has_runtime_status()) {
        const auto &status = snapshot.runtime_status();
        m_runtimeStatus = QString::fromStdString(
            cme::runtime::v1::RuntimeStatus_Name(status.status())).toLower();
        m_runtimeActiveGraphVersion = QString::fromStdString(status.graph_version());
        m_runtimeLastError.clear();
        emit runtimeStatusChanged();
    }
}

void ComponentMapEditorManager::applyRuntimeEvent(
    const cme::runtime::v1::RuntimeEventEnvelope &event)
{
    if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT
        && (!event.has_snapshot() || !event.snapshot().has_runtime_status())) {
        m_runtimeStreamState = QStringLiteral("degraded");
        m_runtimeLastError = QStringLiteral("Malformed runtime snapshot: runtime status is missing.");
        emit runtimeStreamStateChanged();
        emit runtimeStatusChanged();
        return;
    }
    if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT
        && event.has_snapshot()) {
        m_runtimeEventIds.clear();
        if (event.stream_sequence() <= m_lastRuntimeStreamSequence)
            m_lastRuntimeStreamSequence = event.stream_sequence() - 1;
    }
    if (event.stream_sequence() && event.stream_sequence() <= m_lastRuntimeStreamSequence)
        return;
    if (!event.event_id().empty() && m_runtimeEventIds.contains(QString::fromStdString(event.event_id())))
        return;
    m_lastRuntimeStreamSequence = qMax(m_lastRuntimeStreamSequence, event.stream_sequence());
    if (!event.event_id().empty()) {
        m_runtimeEventIds.insert(QString::fromStdString(event.event_id()));
        while (m_runtimeEventIds.size() > 512)
            m_runtimeEventIds.remove(*m_runtimeEventIds.cbegin());
    }
    if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT
        && event.has_snapshot() && event.snapshot().has_runtime_status()) {
        m_runtimeStreamState = QStringLiteral("synchronizing");
        emit runtimeStreamStateChanged();
        applyRuntimeSnapshot(event.snapshot());
        m_runtimeStreamState = QStringLiteral("live");
        emit runtimeStreamStateChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_RUNTIME_LOG
               && event.has_runtime_log()) {
        const auto &log = event.runtime_log();
        LogRecord record;
        record.timestamp_ms = log.timestamp_ms();
        record.sequence = log.sequence();
        record.level = log.level();
        record.source = log.source();
        record.code = log.code();
        record.context = log.context();
        record.message = log.message();
        m_logStore.append(record);
        emit logRecordsChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_COMPONENT_STATUS
               && event.has_component_status()) {
        const auto &item = event.component_status();
        QVariantMap entry;
        entry.insert(QStringLiteral("found"), item.found());
        entry.insert(QStringLiteral("componentId"), QString::fromStdString(item.component_id()));
        entry.insert(QStringLiteral("componentType"), QString::fromStdString(item.component_type()));
        entry.insert(QStringLiteral("status"), QString::fromStdString(item.status()));
        entry.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(item.mailbox_depth()));
        entry.insert(QStringLiteral("state"), QByteArray(item.state().data(), static_cast<int>(item.state().size())));
        m_runtimeComponentStatuses.insert(QString::fromStdString(item.component_id()), entry);
        emit runtimeComponentStatusesChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_RUNTIME_STATUS
               && event.has_runtime_status()) {
        const auto &status = event.runtime_status();
        m_runtimeStatus = QString::fromStdString(
            cme::runtime::v1::RuntimeStatus_Name(status.status())).toLower();
        m_runtimeActiveGraphVersion = QString::fromStdString(status.graph_version());
        m_runtimeLastError.clear();
        emit runtimeStatusChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_REJECTION
               && event.has_rejection()) {
        QVariantMap entry;
        const auto &item = event.rejection();
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("idempotencyKey"), QString::fromStdString(item.idempotency_key()));
        entry.insert(QStringLiteral("targetComponentId"), QString::fromStdString(item.target_component_id()));
        entry.insert(QStringLiteral("routeId"), QString::fromStdString(item.route_id()));
        entry.insert(QStringLiteral("reasonCode"), QString::fromStdString(item.reason_code()));
        entry.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(item.mailbox_depth()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        m_runtimeRejectionRecords.append(entry);
        if (m_runtimeRejectionRecords.size() > 50)
            m_runtimeRejectionRecords.removeFirst();
        emit runtimeRejectionRecordsChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_EXECUTION_EVENT
               && event.has_execution_event()) {
        QVariantMap entry;
        const auto &item = event.execution_event();
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("status"), QString::fromStdString(item.status()));
        entry.insert(QStringLiteral("failureCode"), QString::fromStdString(item.failure_code()));
        entry.insert(QStringLiteral("failureMessage"), QString::fromStdString(item.failure_message()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        m_runtimeEventHistoryRecords.append(entry);
        if (m_runtimeEventHistoryRecords.size() > 50)
            m_runtimeEventHistoryRecords.removeFirst();
        emit runtimeEventHistoryRecordsChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_DIAGNOSTIC
               && event.has_diagnostic()) {
        m_runtimeLastError = QString::fromStdString(event.diagnostic().message());
        m_runtimeStreamState = QStringLiteral("degraded");
        emit runtimeStreamStateChanged();
        emit runtimeStatusChanged();
    } else if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_UNSPECIFIED
               || event.payload_case() == cme::runtime::v1::RuntimeEventEnvelope::PAYLOAD_NOT_SET) {
        m_runtimeLastError = QStringLiteral("Ignored unknown or malformed runtime event.");
        m_runtimeStreamState = QStringLiteral("degraded");
        emit runtimeStreamStateChanged();
        emit runtimeStatusChanged();
    }
    emit runtimeEventReceived();
}

QString ComponentMapEditorManager::runtimeAddress() const
{
    return m_runtimeClient ? m_runtimeClient->address() : QString();
}

QString ComponentMapEditorManager::runtimeChannelState() const
{
    return m_runtimeClient
        ? cme::editor::runtimeChannelStateName(m_runtimeClient->channelState())
        : QStringLiteral("unknown");
}

bool ComponentMapEditorManager::runtimeConnected() const
{
    return m_runtimeClient
        && m_runtimeClient->channelState() == cme::editor::RuntimeChannelState::Ready;
}

bool ComponentMapEditorManager::reconnectRuntime()
{
    if (!m_runtimeClient)
        return false;
    QString error;
    if (!m_runtimeClient->reconnect(&error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }
    return refreshRuntimeStatus();
}

void ComponentMapEditorManager::setRuntimeAddress(const QString &address)
{
    if (!m_runtimeClient || address == m_runtimeClient->address())
        return;

    m_runtimeStreamState = QStringLiteral("connecting");
    emit runtimeStreamStateChanged();
    m_runtimeClient->setAddress(address);
    m_lastRuntimeStreamSequence = 0;
    m_runtimeEventIds.clear();
    QString streamError;
    m_runtimeClient->subscribeRuntimeEvents([this](const cme::runtime::v1::RuntimeEventEnvelope &event) {
        QMetaObject::invokeMethod(this, [this, event] { applyRuntimeEvent(event); }, Qt::QueuedConnection);
    }, &streamError);
    clearPackageDeploymentPins();
    if (!streamError.isEmpty()) {
        m_runtimeStreamState = QStringLiteral("disconnected");
        m_runtimeLastError = streamError;
        emit runtimeStreamStateChanged();
    }
    m_runtimeStatus = QStringLiteral("unknown");
    m_runtimeActiveGraphVersion.clear();
    m_runtimeLastError.clear();

    emit runtimeAddressChanged();
    emit runtimeStatusChanged();
}

bool ComponentMapEditorManager::refreshRuntimeStatus()
{
    if (!m_runtimeClient)
        return false;
    if (m_runtimeClient->requestRuntimeSnapshot())
        return true;

    if (m_runtimeClient->address().isEmpty())
    {
        m_runtimeClient->stopRuntimeLogSubscription();
        m_runtimeStatus = QStringLiteral("unconfigured");
        m_runtimeActiveGraphVersion.clear();
        m_runtimeLastError = QStringLiteral("Runtime address is not configured.");
        emit runtimeStatusChanged();
        return false;
    }

    cme::runtime::v1::RuntimeStatusResponse response;
    QString error;
    if (!m_runtimeClient->runtimeStatus(&response, &error))
    {
        m_runtimeClient->stopRuntimeLogSubscription();
        clearPackageDeploymentPins();
        m_runtimeStatus = QStringLiteral("unreachable");
        m_runtimeActiveGraphVersion.clear();
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }

    m_runtimeStatus = QString::fromStdString(
        cme::runtime::v1::RuntimeStatus_Name(response.status())).toLower();
    const QString activeGraphVersion = QString::fromStdString(response.graph_version());
    if (!m_runtimeActiveGraphVersion.isEmpty() && activeGraphVersion != m_runtimeActiveGraphVersion)
        clearPackageDeploymentPins();
    m_runtimeActiveGraphVersion = activeGraphVersion;
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

bool ComponentMapEditorManager::deployAndActivate(GraphModel *graph, const QString &graphVersion)
{
    if (m_deploymentInProgress)
        return false;

    m_deploymentInProgress = true;
    emit deploymentInProgressChanged();
    const auto finish = [this](bool success) {
        m_deploymentInProgress = false;
        emit deploymentInProgressChanged();
        return success;
    };

    if (!m_runtimeClient)
    {
        m_runtimeLastError = QStringLiteral("Runtime client is not configured.");
        emit runtimeStatusChanged();
        return finish(false);
    }

    if (!graph)
    {
        m_runtimeLastError = QStringLiteral("GraphModel must not be null.");
        emit runtimeStatusChanged();
        return finish(false);
    }

    const QString normalizedVersion = graphVersion.trimmed();
    if (normalizedVersion.isEmpty())
    {
        m_runtimeLastError = QStringLiteral("Graph version must not be empty.");
        emit runtimeStatusChanged();
        return finish(false);
    }

    QString error;
    cme::editor::DeploymentGraphExporter::Options options;
    options.graphVersion = normalizedVersion;
    options.runtimePropertyNames = {QStringLiteral("datasetId"), QStringLiteral("normalizeName"),
                                    QStringLiteral("rejectNegativeAmounts"),
                                    QStringLiteral("rejectInactiveRecords")};

    cme::runtime::v1::DeploymentGraph deployment;
    if (!cme::editor::DeploymentGraphExporter::exportGraph(graph, options, &deployment, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return finish(false);
    }

    cme::runtime::v1::RuntimeStatusResponse runtimeResponse;
    if (!m_runtimeClient->runtimeStatus(&runtimeResponse, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return finish(false);
    }

    const auto runtimeStatus = runtimeResponse.status();
    if (runtimeStatus != cme::runtime::v1::RUNTIME_STATUS_STOPPED
        && !m_runtimeClient->stopRuntime(nullptr, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return finish(false);
    }

    cme::runtime::v1::ControlResponse response;
    if (!m_runtimeClient->deployGraph(deployment, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return finish(false);
    }
    if (!m_runtimeClient->activateGraph(normalizedVersion, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return finish(false);
    }

    m_packageDeploymentPins.clear();
    m_packageDeploymentPins.insert(m_pendingPackageVersions);
    m_pendingPackageVersions.clear();
    m_runtimeLastError.clear();
    const bool refreshed = refreshRuntimeStatus();
    if (!refreshed)
    {
        clearPackageDeploymentPins();
        return finish(false);
    }
    return finish(true);
}

bool ComponentMapEditorManager::publishRuntimeEvent(const QString &eventId,
                                                    const QString &componentId,
                                                    const QString &messageType,
                                                    const QByteArray &payload)
{
    if (!m_runtimeClient)
        return false;

    cme::runtime::v1::PublishEventRequest request;
    request.set_event_id(eventId.toStdString());
    request.set_target_component_id(componentId.toStdString());
    request.set_message_type(messageType.toStdString());
    request.set_payload(payload.toStdString());

    QString error;
    if (!m_runtimeClient->publishEvent(request, nullptr, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }

    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

QVariantMap ComponentMapEditorManager::runtimeComponentStatus(const QString &componentId)
{
    QVariantMap result;
    if (!m_runtimeClient)
        return result;

    cme::runtime::v1::ComponentStatusResponse response;
    QString error;
    if (!m_runtimeClient->componentStatus(componentId, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return result;
    }

    result.insert(QStringLiteral("found"), response.found());
    result.insert(QStringLiteral("componentId"), QString::fromStdString(response.component_id()));
    result.insert(QStringLiteral("componentType"), QString::fromStdString(response.component_type()));
    result.insert(QStringLiteral("status"), QString::fromStdString(response.status()));
    result.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(response.mailbox_depth()));
    result.insert(QStringLiteral("state"), QByteArray(response.state().data(), static_cast<int>(response.state().size())));
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return result;
}

QVariantList ComponentMapEditorManager::runtimeEventHistory(int limit)
{
    QVariantList result;
    if (!m_runtimeClient)
        return result;

    cme::runtime::v1::EventHistoryResponse response;
    QString error;
    if (!m_runtimeClient->eventHistory(limit, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return result;
    }

    for (const auto &item : response.items())
    {
        QVariantMap entry;
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("status"), QString::fromStdString(item.status()));
        entry.insert(QStringLiteral("failureCode"), QString::fromStdString(item.failure_code()));
        entry.insert(QStringLiteral("failureMessage"), QString::fromStdString(item.failure_message()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        result.append(entry);
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return result;
}

QVariantList ComponentMapEditorManager::runtimeLogs(int limit)
{
    QVariantList result;
    if (!m_runtimeClient)
        return result;

    cme::runtime::v1::RuntimeLogsResponse response;
    QString error;
    if (!m_runtimeClient->runtimeLogs(limit, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return result;
    }

    for (const auto &item : response.items())
    {
        QVariantMap entry;
        entry.insert(QStringLiteral("level"), QString::fromStdString(item.level()));
        entry.insert(QStringLiteral("code"), QString::fromStdString(item.code()));
        entry.insert(QStringLiteral("message"), QString::fromStdString(item.message()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        result.append(entry);
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return result;
}

QVariantList ComponentMapEditorManager::filteredLogRecords(const QStringList &levels,
                                                              const QString &keyword) const
{
    return m_logStore.filteredRecords(QSet<QString>(levels.begin(), levels.end()), keyword);
}

void ComponentMapEditorManager::clearLogRecords()
{
    m_logStore.clear();
    emit logRecordsChanged();
}

QVariantList ComponentMapEditorManager::runtimeRejections(int limit)
{
    QVariantList result;
    if (!m_runtimeClient)
        return result;

    cme::runtime::v1::RejectionsResponse response;
    QString error;
    if (!m_runtimeClient->rejections(limit, &response, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return result;
    }

    for (const auto &item : response.items())
    {
        QVariantMap entry;
        entry.insert(QStringLiteral("eventId"), QString::fromStdString(item.event_id()));
        entry.insert(QStringLiteral("idempotencyKey"), QString::fromStdString(item.idempotency_key()));
        entry.insert(QStringLiteral("targetComponentId"), QString::fromStdString(item.target_component_id()));
        entry.insert(QStringLiteral("routeId"), QString::fromStdString(item.route_id()));
        entry.insert(QStringLiteral("reasonCode"), QString::fromStdString(item.reason_code()));
        entry.insert(QStringLiteral("mailboxDepth"), QVariant::fromValue<qlonglong>(item.mailbox_depth()));
        entry.insert(QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(item.created_at()));
        result.append(entry);
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return result;
}

QStringList ComponentMapEditorManager::takePackageLatestChanges()
{
    const QStringList changes = m_packageStore.takeLatestChanges();
    if (!changes.isEmpty())
        emit runtimeStatusChanged();
    return changes;
}

bool ComponentMapEditorManager::configureGraphComponentPackageStore(const QString &filePath)
{
    QString error;
    if (!m_packageStore.setStoragePath(filePath, &error)) {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

bool ComponentMapEditorManager::publishGraphComponentPackage(const QByteArray &packageBytes)
{
    QString error;
    if (!m_packageStore.importPackage(packageBytes, &error)) {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

bool ComponentMapEditorManager::publishGraphComponentCatalog(
    const QString &catalogId, const QVariantList &packageBytes)
{
    QList<cme::package::v1::GraphComponentPackage> packages;
    for (const QVariant &value : packageBytes) {
        cme::package::v1::GraphComponentPackage package;
        const QByteArray bytes = value.toByteArray();
        if (!package.ParseFromArray(bytes.constData(), bytes.size())) {
            m_runtimeLastError = QStringLiteral("Catalog item is not a valid package envelope.");
            emit runtimeStatusChanged();
            return false;
        }
        packages.append(std::move(package));
    }
    QString error;
    if (!m_packageStore.publishCatalog(catalogId, packages, &error)) {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }
    m_runtimeLastError.clear();
    emit runtimeStatusChanged();
    return true;
}

QVariantList ComponentMapEditorManager::graphComponentCatalog(const QString &catalogId) const
{
    QVariantList result;
    for (const auto &package : m_packageStore.catalog(catalogId)) {
        result.append(QVariantMap{{QStringLiteral("identity"), QString::fromStdString(package.identity())},
                                  {QStringLiteral("version"), QString::fromStdString(package.version())},
                                  {QStringLiteral("name"), QString::fromStdString(package.name())},
                                  {QStringLiteral("description"), QString::fromStdString(package.description())}});
    }
    return result;
}

QByteArray ComponentMapEditorManager::exportGraphComponentPackage(
    const QString &identity, const QString &version)
{
    QString error;
    const QByteArray bytes = m_packageStore.exportPackage(identity, version, &error);
    m_runtimeLastError = error;
    emit runtimeStatusChanged();
    return bytes;
}

bool ComponentMapEditorManager::importGraphComponentPackage(const QByteArray &packageBytes)
{
    return publishGraphComponentPackage(packageBytes);
}

QByteArray ComponentMapEditorManager::exportGraphComponentPackageForVersion(
    const QString &identity, const QString &version)
{
    return m_packageStore.exportPackage(identity, version, &m_runtimeLastError);
}

QVariantList ComponentMapEditorManager::resolveGraphComponentPackages(
    const QString &identity, const QString &versionOrLatest)
{
    cme::runtime::GraphComponentPackageResolver resolver(&m_packageStore);
    QHash<QString, QString> requestedPins = m_packageDeploymentPins;
    requestedPins.insert(m_pendingPackageVersions);
    if (versionOrLatest == QStringLiteral("latest"))
        resolver.pin(requestedPins);
    const auto resolved = resolver.resolve(identity, versionOrLatest);
    if (resolved.diagnostics.isEmpty() && versionOrLatest == QStringLiteral("latest"))
        m_pendingPackageVersions.insert(resolved.resolvedVersions);
    QVariantList result;
    for (const auto &package : resolved.packages) {
        result.append(QVariantMap{{QStringLiteral("identity"), QString::fromStdString(package.identity())},
                                  {QStringLiteral("requestedVersion"), versionOrLatest},
                                  {QStringLiteral("version"), QString::fromStdString(package.version())}});
    }
    m_runtimeLastError = resolved.diagnostics.join(QStringLiteral("; "));
    emit runtimeStatusChanged();
    return result;
}

void ComponentMapEditorManager::clearPackageDeploymentPins()
{
    m_packageDeploymentPins.clear();
    m_pendingPackageVersions.clear();
}

bool ComponentMapEditorManager::startRuntime()
{
    if (!m_runtimeClient)
        return false;

    QString error;
    if (!m_runtimeClient->startRuntime(nullptr, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }

    return refreshRuntimeStatus();
}

bool ComponentMapEditorManager::stopRuntime()
{
    if (!m_runtimeClient)
        return false;

    QString error;
    if (!m_runtimeClient->stopRuntime(nullptr, &error))
    {
        m_runtimeLastError = error;
        emit runtimeStatusChanged();
        return false;
    }

    const bool refreshed = refreshRuntimeStatus();
    if (refreshed && m_runtimeStatus == QStringLiteral("stopped"))
        clearPackageDeploymentPins();
    return refreshed;
}

void ComponentMapEditorManager::setExtensionContractRegistry(std::unique_ptr<ExtensionContractRegistry> registry)
{
    if (!registry)
    {
        LOGW("Attempted to set a null extension contract registry; ignoring.");
        return;
    }

    m_extensionContracts = std::move(registry);

    // With ruleruntime
    if (!m_ruleHotReloadService)
    {
        m_ruleHotReloadService = new RuleHotReloadService(&ruleRegistry);
    }

    QString providerError;

    if (!m_extensionContracts->registerConnectionPolicyProvider(&compiledConnectionPolicy, &providerError))
    {
        LOGWF("[Rules][ERROR] Failed to register compiled connection policy provider: {}",
              providerError.toStdString());
    }

    if (!m_extensionContracts->registerValidationProvider(&compiledValidation, &providerError))
    {
        LOGWF("[Rules][ERROR] Failed to register compiled validation provider: {}",
              providerError.toStdString());
    }

    if (!m_ruleHotReloadService->startWatchingFile(m_ruleFilePath))
    {
        const QVector<RuleDiagnostic> diagnostics = m_ruleHotReloadService->lastDiagnostics();

        if (!diagnostics.isEmpty())
        {
            const RuleDiagnostic first = diagnostics.first();
            WARNF("[Rules][ERROR] {} file={} jsonPath={} line={} column={}",
                  first.message.toStdString(),
                  first.location.filePath.toStdString(),
                  first.location.jsonPath.toStdString(),
                  first.location.line,
                  first.location.column);
        }
    }


    // Load extensions from the manifest directory
    if (!m_extensionStartupLoader)
    {
        LOGW("Extension startup loader is not initialized; cannot load extensions.");
        return;
    }

    if (m_extensionStartupLoader->registeredFactoryCount() == 0)
    {
        LOGI("No extension pack factories are registered; no extension types will be loaded.");
        return;
    }

    const ExtensionLoadResult result = m_extensionStartupLoader->loadFromDirectory(m_manifestDir, *m_extensionContracts);

    for (const ExtensionLoadDiagnostic &diag : result.diagnostics)
    {
        if (diag.severity == ExtensionLoadDiagnostic::Severity::Error)
        {
            LOGWF("[ExtensionStartupLoader][ERROR] {} extensionId={} manifest={}",
                  diag.message.toStdString(),
                  diag.extensionId.toStdString(),
                  diag.manifestPath.toStdString());
        }
        else
        {
            LOGIF("[ExtensionStartupLoader] {} extensionId={} manifest={}",
                  diag.message.toStdString(),
                  diag.extensionId.toStdString(),
                  diag.manifestPath.toStdString());
        }
    }

    // Rebuild registries to reflect the new contract registry.
    m_componentTypeRegistry->rebuildFromRegistry(*m_extensionContracts);
    m_propertySchemaRegistry->rebuildFromRegistry(*m_extensionContracts);
    m_dynamicOptionsRegistry->rebuildFromRegistry(*m_extensionContracts);


}

void ComponentMapEditorManager::setRuleFilePath(const QString &filePath)
{
    if (filePath.isEmpty())
    {
        LOGW("Attempted to set an empty rule file path; ignoring.");
        return;
    }

    m_ruleFilePath = filePath;

    if (!m_ruleHotReloadService)
    {
        m_ruleHotReloadService = new RuleHotReloadService(&ruleRegistry);
    }

    if (!m_ruleHotReloadService->startWatchingFile(m_ruleFilePath))
    {
        const QVector<RuleDiagnostic> diagnostics = m_ruleHotReloadService->lastDiagnostics();

        if (!diagnostics.isEmpty())
        {
            const RuleDiagnostic first = diagnostics.first();
            WARNF("[Rules][ERROR] {} file={} jsonPath={} line={} column={}",
                  first.message.toStdString(),
                  first.location.filePath.toStdString(),
                  first.location.jsonPath.toStdString(),
                  first.location.line,
                  first.location.column);
        }

    }
}

void ComponentMapEditorManager::registerPackFactoryEntry(PackFactoryEntry entry)
{
    if (!m_extensionStartupLoader)
    {
        LOGW("Attempted to register a pack factory entry, but the extension startup loader is not initialized; ignoring.");
        return;
    }

    m_extensionStartupLoader->registerFactory(entry);
}

void ComponentMapEditorManager::setManifestDirectory(const QString &dirPath)
{
    if (dirPath.isEmpty())
    {
        LOGW("Attempted to set an empty manifest directory path; ignoring.");
        return;
    }

    m_manifestDir = dirPath;

    if (m_extensionContracts)
    {
        const ExtensionLoadResult result = m_extensionStartupLoader->loadFromDirectory(m_manifestDir, *m_extensionContracts);

        for (const ExtensionLoadDiagnostic &diag : result.diagnostics)
        {
            if (diag.severity == ExtensionLoadDiagnostic::Severity::Error)
            {
                LOGWF("[ExtensionStartupLoader][ERROR] {} extensionId={} manifest={}",
                      diag.message.toStdString(),
                      diag.extensionId.toStdString(),
                      diag.manifestPath.toStdString());
            }
            else
            {
                LOGIF("[ExtensionStartupLoader] {} extensionId={} manifest={}",
                      diag.message.toStdString(),
                      diag.extensionId.toStdString(),
                      diag.manifestPath.toStdString());
            }
        }

        // Rebuild registries to reflect the new contract registry.
        m_componentTypeRegistry->rebuildFromRegistry(*m_extensionContracts);
        m_propertySchemaRegistry->rebuildFromRegistry(*m_extensionContracts);
    }
    else
    {
        LOGI("Manifest directory set, but extension contract registry is not yet set. Extension types will not be loaded until the registry is provided.");
    }
}

ComponentMapEditorManagerBuilder::ComponentMapEditorManagerBuilder()
    : m_manager(std::make_unique<ComponentMapEditorManager>())
{
}

ComponentMapEditorManagerBuilder::~ComponentMapEditorManagerBuilder() = default;

ComponentMapEditorManagerBuilder &ComponentMapEditorManagerBuilder::withExtensionContractRegistry(
    std::unique_ptr<ExtensionContractRegistry> registry)
{
    if (m_extensionContracts != nullptr)
    {
        throw std::runtime_error("Extension contract registry has already been set; cannot set it again.");
    }

    m_extensionContracts = std::move(registry);
    return *this;
}

ComponentMapEditorManagerBuilder &ComponentMapEditorManagerBuilder::withRuleFilePath(const QString &filePath)
{
    if (!m_ruleFilePath.isEmpty())
    {
        throw std::runtime_error("Rule file path has already been set; cannot set it again.");
    }

    m_ruleFilePath = filePath;
    return *this;
}

ComponentMapEditorManagerBuilder &ComponentMapEditorManagerBuilder::withManifestDirectory(const QString &dirPath)
{
    if (!m_manifestDir.isEmpty())
    {
        throw std::runtime_error("Manifest directory has already been set; cannot set it again.");
    }

    m_manifestDir = dirPath;
    return *this;
}

ComponentMapEditorManagerBuilder &ComponentMapEditorManagerBuilder::withPackFactoryEntry(
    std::unique_ptr<PackFactoryEntry> entry)
{
    m_packFactoryEntries.push_back(std::move(entry));
    return *this;
}

std::unique_ptr<ComponentMapEditorManager> ComponentMapEditorManagerBuilder::build()
{
    // Verify components
    std::string err;

    if (!m_extensionContracts)
    {
        throw ExtensionContractRegistryMissingException();
    }

    if (m_ruleFilePath.isEmpty())
    {
        // Get system path from DEFAULT_EXTENSION_RULE_FILE
        m_ruleFilePath = QDir::currentPath() + "/" + DEFAULT_EXTENSION_RULE_FILE;
        LOGI("No rule file path provided; using default: {}", m_ruleFilePath.toStdString());
    }

    if (m_manifestDir.isEmpty())
    {
        // Get system path from DEFAULT_EXTENSION_MANIFEST_DIR
        m_manifestDir = QDir::currentPath() + "/" + DEFAULT_EXTENSION_MANIFEST_DIR;
        LOGI("No manifest directory provided; using default: {}", m_manifestDir.toStdString());
    }

    m_manager->setRuleFilePath(m_ruleFilePath);
    m_manager->setManifestDirectory(m_manifestDir);

    if (!m_packFactoryEntries.empty())
    {
        for (const auto &entry : m_packFactoryEntries)
        {
            m_manager->registerPackFactoryEntry(*entry);
        }
    }

    m_manager->setExtensionContractRegistry(std::move(m_extensionContracts));



    return std::move(m_manager);
}

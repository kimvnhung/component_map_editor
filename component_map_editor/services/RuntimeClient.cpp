#include "RuntimeClient.h"

#include "DeploymentValidationAdapter.h"
#include "DiagnosticCodeCatalog.h"
#include "adapters/ValidationAdapter.h"

#include <algorithm>
#include <chrono>
#include <QRegularExpression>
#include <QMetaType>

namespace
{
void clearError(QString *error)
{
    if (error)
        error->clear();
}

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}
}

namespace cme::editor
{

QString runtimeChannelStateName(RuntimeChannelState state)
{
    switch (state)
    {
    case RuntimeChannelState::Idle: return QStringLiteral("idle");
    case RuntimeChannelState::Connecting: return QStringLiteral("connecting");
    case RuntimeChannelState::Ready: return QStringLiteral("ready");
    case RuntimeChannelState::TransientFailure: return QStringLiteral("transient_failure");
    case RuntimeChannelState::Shutdown: return QStringLiteral("shutdown");
    case RuntimeChannelState::Unknown: return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

RuntimeClient::RuntimeClient(const QString &address)
    : m_address(address.trimmed())
{
}

RuntimeClient::~RuntimeClient()
{
    stopRuntimeEventSubscription();
    stopRuntimeLogSubscription();
}

QString RuntimeClient::address() const
{
    return m_address;
}

void RuntimeClient::setAddress(const QString &address)
{
    const QString normalized = address.trimmed();
    if (m_address == normalized)
        return;
    m_address = normalized;
    cancelPendingCalls();
}

void RuntimeClient::setTimeoutMs(int timeoutMs)
{
    m_timeoutMs = qMax(1, timeoutMs);
}

void RuntimeClient::setExpectedProtocolVersion(const QString &version)
{
    m_expectedProtocolVersion = version.trimmed();
}

RuntimeChannelState RuntimeClient::channelState() const
{
    if (!m_channel)
        return RuntimeChannelState::Idle;
    switch (m_channel->GetState(false))
    {
    case GRPC_CHANNEL_IDLE: return RuntimeChannelState::Idle;
    case GRPC_CHANNEL_CONNECTING: return RuntimeChannelState::Connecting;
    case GRPC_CHANNEL_READY: return RuntimeChannelState::Ready;
    case GRPC_CHANNEL_TRANSIENT_FAILURE: return RuntimeChannelState::TransientFailure;
    case GRPC_CHANNEL_SHUTDOWN: return RuntimeChannelState::Shutdown;
    }
    return RuntimeChannelState::Unknown;
}

bool RuntimeClient::reconnect(QString *error) const
{
    if (!checkAddress(error))
        return false;
    cancelPendingCalls();
    rebuildStubs();
    m_channel->GetState(true);
    clearError(error);
    return true;
}

void RuntimeClient::cancelPendingCalls() const
{
    stopRuntimeEventSubscription();
    stopRuntimeLogSubscription();
    m_channel.reset();
    m_control.reset();
    m_events.reset();
    m_query.reset();
}

void RuntimeClient::configureContext(grpc::ClientContext *context) const
{
    context->set_deadline(std::chrono::system_clock::now()
                          + std::chrono::milliseconds(m_timeoutMs));
}

bool RuntimeClient::checkAddress(QString *error) const
{
    if (!m_address.isEmpty())
        return true;
    setError(error, QStringLiteral("Runtime address must not be empty."));
    return false;
}

void RuntimeClient::rebuildStubs() const
{
    if (m_channel)
        return;
    m_channel = grpc::CreateChannel(m_address.toStdString(), grpc::InsecureChannelCredentials());
    m_control = cme::runtime::v1::RuntimeControl::NewStub(m_channel);
    m_events = cme::runtime::v1::RuntimeEvents::NewStub(m_channel);
    m_query = cme::runtime::v1::RuntimeQuery::NewStub(m_channel);
}

void RuntimeClient::reportGrpcFailure(const grpc::Status &status, const QString &operation)
{
    if (status.ok() || status.error_code() == grpc::StatusCode::CANCELLED)
        return;

    const QString statusMessage = QString::fromStdString(status.error_message()).trimmed();
    const QString context = operation.trimmed().isEmpty()
        ? QStringLiteral("gRPC status=%1").arg(static_cast<int>(status.error_code()))
        : QStringLiteral("gRPC %1 status=%2").arg(operation.trimmed())
              .arg(static_cast<int>(status.error_code()));
    const QString message = statusMessage.isEmpty()
        ? QStringLiteral("gRPC request failed") : statusMessage;

    LogRecord record;
    record.level = "error";
    record.source = "editor";
    record.code = QStringLiteral("GRPC_%1").arg(static_cast<int>(status.error_code())).toStdString();
    record.context = context.toStdString();
    record.message = message.toStdString();
    log_emit_record(std::move(record));
}

bool RuntimeClient::checkRpc(const grpc::Status &status, const QString &operation, QString *error) const
{
    if (status.ok())
    {
        clearError(error);
        return true;
    }
    reportGrpcFailure(status, operation);
    const QString detail = QString::fromStdString(status.error_message()).trimmed();
    setError(error, QStringLiteral("Runtime RPC failed (%1): %2")
                       .arg(static_cast<int>(status.error_code()))
                       .arg(detail.isEmpty() ? QStringLiteral("gRPC request failed") : detail));
    return false;
}

bool RuntimeClient::checkApplication(bool success, const QString &code,
                                      const QString &message, QString *error)
{
    if (success)
    {
        clearError(error);
        return true;
    }
    const QString detail = message.isEmpty() ? code : QStringLiteral("%1: %2").arg(code, message);
    setError(error, detail.isEmpty() ? QStringLiteral("Runtime operation was rejected.") : detail);
    return false;
}

bool RuntimeClient::checkProtocol(const QString &actual, QString *error) const
{
    if (m_expectedProtocolVersion.isEmpty() || actual.isEmpty()
        || actual == m_expectedProtocolVersion)
        return true;
    setError(error, QStringLiteral("Runtime protocol mismatch. Expected %1, received %2.")
                       .arg(m_expectedProtocolVersion, actual));
    return false;
}

bool RuntimeClient::deployGraph(const cme::runtime::v1::DeploymentGraph &graph,
                                cme::runtime::v1::ControlResponse *response,
                                QString *error) const
{
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::DeployGraphRequest request;
    *request.mutable_graph() = graph;
    cme::runtime::v1::ControlResponse local;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_control->DeployGraph(&context, request, &local), QStringLiteral("RuntimeControl.DeployGraph"), error)) return false;
    if (response) *response = local;
    return checkApplication(local.success(), QString::fromStdString(local.error_code()),
                            QString::fromStdString(local.error_message()), error);
}

// T002: delegate to the shared normalization helper so editor and runtime
// normalize codes identically.
QString RuntimeClient::stableDiagnosticCode(const QString &code)
{
    return cme::editor::normalizeDiagnosticCode(code);
}

// T007: map runtime issues to the unified shape (code, severity, path, message,
// details) via the shared DeploymentValidationAdapter. RuntimeClient returns
// structured issues; only the UI layer may format them to text.
QVariantMap RuntimeClient::deploymentValidationIssueMap(
    const cme::runtime::v1::DeploymentValidationIssue &issue)
{
    return cme::adapter::deploymentIssueToUnified(issue);
}

QVariantList RuntimeClient::deploymentValidationIssues(
    const cme::runtime::v1::DeploymentValidationResult &result)
{
    QVariantList issues;
    issues.reserve(result.issues_size());
    for (const auto &issue : result.issues())
        issues.append(deploymentValidationIssueMap(issue));
    return issues;
}

// T014/T024: map the editor's ValidationIssue proto to the unified structured
// shape (code, severity string, path, message, details) — no string flattening.
QVariantMap RuntimeClient::validationIssueMap(const cme::ValidationIssue &issue)
{
    return cme::adapter::validationIssueToVariantMap(issue);
}

QVariantList RuntimeClient::validationIssues(const cme::GraphValidationResult &result)
{
    QVariantList issues;
    issues.reserve(result.issues_size());
    for (const auto &issue : result.issues())
        issues.append(validationIssueMap(issue));
    return issues;
}

QString RuntimeClient::componentPathFromFieldPath(const QString &fieldPath)
{
    const int componentStart = fieldPath.indexOf(QStringLiteral("components["));
    if (componentStart < 0)
        return {};
    const int end = fieldPath.indexOf(QLatin1Char(']'), componentStart);
    return end < 0 ? fieldPath.mid(componentStart) : fieldPath.mid(componentStart, end - componentStart + 1);
}

QString RuntimeClient::propertyPathFromFieldPath(const QString &fieldPath)
{
    return fieldPath.contains(QStringLiteral(".properties."))
        ? fieldPath.section(QStringLiteral(".properties."), 1) : QString();
}

QString RuntimeClient::portPathFromFieldPath(const QString &fieldPath)
{
    return fieldPath.contains(QStringLiteral(".ports."))
        ? fieldPath.section(QStringLiteral(".ports."), 1) : QString();
}

// Backward-compat: derive the legacy propertyPath/portPath keys from the
// unified "path" key when they are not already present.
QVariantMap RuntimeClient::enrichValidationIssue(const QVariantMap &issue)
{
    QVariantMap result = issue;
    const QString fieldPath = issue.value(QStringLiteral("path")).toString();
    if (!result.contains(QStringLiteral("propertyPath")))
        result.insert(QStringLiteral("propertyPath"), propertyPathFromFieldPath(fieldPath));
    if (!result.contains(QStringLiteral("portPath")))
        result.insert(QStringLiteral("portPath"), portPathFromFieldPath(fieldPath));
    return result;
}

bool RuntimeClient::activateGraph(const QString &graphVersion,
                                  cme::runtime::v1::ControlResponse *response,
                                  QString *error) const
{
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::ActivateGraphRequest request;
    request.set_graph_version(graphVersion.toStdString());
    cme::runtime::v1::ControlResponse local;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_control->ActivateGraph(&context, request, &local), QStringLiteral("RuntimeControl.ActivateGraph"), error)) return false;
    if (response) *response = local;
    return checkApplication(local.success(), QString::fromStdString(local.error_code()),
                            QString::fromStdString(local.error_message()), error);
}

bool RuntimeClient::startRuntime(cme::runtime::v1::ControlResponse *response, QString *error) const
{
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::EmptyRequest request;
    cme::runtime::v1::ControlResponse local;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_control->StartRuntime(&context, request, &local), QStringLiteral("RuntimeControl.StartRuntime"), error)) return false;
    if (response) *response = local;
    return checkApplication(local.success(), QString::fromStdString(local.error_code()),
                            QString::fromStdString(local.error_message()), error);
}

bool RuntimeClient::stopRuntime(cme::runtime::v1::ControlResponse *response, QString *error) const
{
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::EmptyRequest request;
    cme::runtime::v1::ControlResponse local;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_control->StopRuntime(&context, request, &local), QStringLiteral("RuntimeControl.StopRuntime"), error)) return false;
    if (response) *response = local;
    return checkApplication(local.success(), QString::fromStdString(local.error_code()),
                            QString::fromStdString(local.error_message()), error);
}

bool RuntimeClient::runtimeStatus(cme::runtime::v1::RuntimeStatusResponse *response,
                                  QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Runtime status response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::RuntimeStatusRequest request;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_control->GetRuntimeStatus(&context, request, response), QStringLiteral("RuntimeControl.GetRuntimeStatus"), error)) return false;
    if (!checkProtocol(QString::fromStdString(response->protocol_version()), error)) return false;
    return checkApplication(response->success(), QString::fromStdString(response->error_code()),
                            QString::fromStdString(response->error_message()), error);
}

bool RuntimeClient::publishEvent(const cme::runtime::v1::PublishEventRequest &request,
                                 cme::runtime::v1::PublishEventResponse *response,
                                 QString *error) const
{
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::PublishEventResponse local;
    grpc::ClientContext context;
    configureContext(&context);
    if (!checkRpc(m_events->PublishEvent(&context, request, &local), QStringLiteral("RuntimeEvents.PublishEvent"), error)) return false;
    if (response) *response = local;
    return checkApplication(local.accepted(), QString::fromStdString(local.error_code()),
                            QString::fromStdString(local.error_message()), error);
}

bool RuntimeClient::componentStatus(const QString &componentId,
                                    cme::runtime::v1::ComponentStatusResponse *response,
                                    QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Component status response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::ComponentStatusRequest request;
    request.set_component_id(componentId.toStdString());
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->GetComponentStatus(&context, request, response), QStringLiteral("RuntimeQuery.GetComponentStatus"), error);
}

bool RuntimeClient::componentCatalog(const cme::runtime::v1::ComponentCatalogRequest &request,
                                     cme::runtime::v1::ComponentCatalogResponse *response,
                                     QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Component catalog response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->ListComponentCatalog(&context, request, response), QStringLiteral("RuntimeQuery.ListComponentCatalog"), error);
}

bool RuntimeClient::componentCatalog(const QString &identityFilter,
                                     const QString &sourceFilter,
                                     const QString &statusFilter,
                                     cme::runtime::v1::ComponentCatalogResponse *response,
                                     QString *error) const
{
    cme::runtime::v1::ComponentCatalogRequest request;
    request.add_supported_contract_versions("1.0.0");
    auto *query = request.mutable_query();
    query->set_contract_version("1.0.0");
    query->set_page_size(100);
    query->set_identity_filter(identityFilter.toStdString());
    query->set_source_filter(sourceFilter.toStdString());
    query->set_status_filter(statusFilter.toStdString());
    return componentCatalog(request, response, error);
}

QVariantMap RuntimeClient::componentDescriptorMap(const cme::ComponentDescriptor &descriptor)
{
    QVariantMap result;
    result.insert(QStringLiteral("identity"), QString::fromStdString(descriptor.identity()));
    result.insert(QStringLiteral("version"), QString::fromStdString(descriptor.version()));
    result.insert(QStringLiteral("contractVersion"), QString::fromStdString(descriptor.contract_version()));
    result.insert(QStringLiteral("source"), static_cast<int>(descriptor.source()));
    result.insert(QStringLiteral("sourceId"), QString::fromStdString(descriptor.source_id()));
    result.insert(QStringLiteral("status"), static_cast<int>(descriptor.status()));
    result.insert(QStringLiteral("trustState"), static_cast<int>(descriptor.trust_state()));
    result.insert(QStringLiteral("title"), QString::fromStdString(descriptor.title()));
    result.insert(QStringLiteral("category"), QString::fromStdString(descriptor.category()));
    result.insert(QStringLiteral("icon"), QString::fromStdString(descriptor.icon()));
    result.insert(QStringLiteral("shape"), QString::fromStdString(descriptor.shape()));
    result.insert(QStringLiteral("description"), QString::fromStdString(descriptor.description()));
    result.insert(QStringLiteral("defaultWidth"), descriptor.default_width());
    result.insert(QStringLiteral("defaultHeight"), descriptor.default_height());
    QVariantList properties;
    for (const auto &property : descriptor.properties())
    {
        QVariantMap item;
        item.insert(QStringLiteral("id"), QString::fromStdString(property.id()));
        item.insert(QStringLiteral("type"), QString::fromStdString(property.type()));
        item.insert(QStringLiteral("required"), property.required());
        item.insert(QStringLiteral("default"), QString::fromStdString(property.default_value()));
        item.insert(QStringLiteral("label"), QString::fromStdString(property.label()));
        item.insert(QStringLiteral("description"), QString::fromStdString(property.description()));
        properties.append(item);
    }
    result.insert(QStringLiteral("properties"), properties);
    QVariantMap defaultProperties;
    for (const auto &property : descriptor.properties())
    {
        const QString id = QString::fromStdString(property.id());
        if (!id.isEmpty() && !property.default_value().empty())
            defaultProperties.insert(id, QString::fromStdString(property.default_value()));
    }
    result.insert(QStringLiteral("defaultProperties"), defaultProperties);
    QVariantList outputs;
    for (const auto &property : descriptor.output_properties())
    {
        QVariantMap item;
        item.insert(QStringLiteral("id"), QString::fromStdString(property.id()));
        item.insert(QStringLiteral("type"), QString::fromStdString(property.type()));
        item.insert(QStringLiteral("required"), property.required());
        outputs.append(item);
    }
    result.insert(QStringLiteral("outputProperties"), outputs);
    QVariantList ports;
    for (const auto &port : descriptor.ports())
    {
        QVariantMap item;
        item.insert(QStringLiteral("id"), QString::fromStdString(port.id()));
        item.insert(QStringLiteral("direction"), QString::fromStdString(port.direction()));
        item.insert(QStringLiteral("payloadType"), QString::fromStdString(port.payload_type()));
        item.insert(QStringLiteral("cardinality"), QString::fromStdString(port.cardinality()));
        item.insert(QStringLiteral("required"), port.required());
        ports.append(item);
    }
    result.insert(QStringLiteral("ports"), ports);
    QVariantMap execution;
    execution.insert(QStringLiteral("mode"), static_cast<int>(descriptor.execution().mode()));
    execution.insert(QStringLiteral("protocol"), QString::fromStdString(descriptor.execution().protocol()));
    execution.insert(QStringLiteral("workerCapabilityReference"), QString::fromStdString(descriptor.execution().worker_capability_reference()));
    execution.insert(QStringLiteral("timeoutMs"), descriptor.execution().timeout_ms());
    execution.insert(QStringLiteral("supportsCancellation"), descriptor.execution().supports_cancellation());
    execution.insert(QStringLiteral("retryable"), descriptor.execution().retryable());
    execution.insert(QStringLiteral("idempotent"), descriptor.execution().idempotent());
    result.insert(QStringLiteral("execution"), execution);
    return result;
}

QVariantList RuntimeClient::componentDescriptorMaps(const cme::runtime::v1::ComponentCatalogResponse &response)
{
    QVariantList result;
    if (!response.has_catalog())
        return result;
    for (const auto &descriptor : response.catalog().components())
        result.append(componentDescriptorMap(descriptor));
    return result;
}

bool RuntimeClient::componentCatalog(const QString &identityFilter,
                                     const QString &sourceFilter,
                                     const QString &statusFilter,
                                     QVariantList *descriptors,
                                     QString *error) const
{
    if (!descriptors)
    {
        setError(error, QStringLiteral("Component catalog descriptors must not be null."));
        return false;
    }
    cme::runtime::v1::ComponentCatalogResponse response;
    if (!componentCatalog(identityFilter, sourceFilter, statusFilter, &response, error))
        return false;
    *descriptors = componentDescriptorMaps(response);
    return true;
}

bool RuntimeClient::eventHistory(int limit,
                                 cme::runtime::v1::EventHistoryResponse *response,
                                 QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Event history response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::QueryRequest request;
    request.set_limit(limit);
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->ListEventHistory(&context, request, response), QStringLiteral("RuntimeQuery.ListEventHistory"), error);
}

QVariantMap RuntimeClient::discoveryLifecycleEventMap(
    const cme::runtime::v1::ComponentDiscoveryLifecycleEvent &event)
{
    QVariantMap result;
    result.insert(QStringLiteral("eventId"), QString::fromStdString(event.event_id()));
    result.insert(QStringLiteral("sourceId"), QString::fromStdString(event.source_id()));
    result.insert(QStringLiteral("componentIdentity"), QString::fromStdString(event.component_identity()));
    result.insert(QStringLiteral("componentVersion"), QString::fromStdString(event.version()));
    result.insert(QStringLiteral("kind"), QString::fromStdString(event.kind()));
    result.insert(QStringLiteral("status"), QString::fromStdString(event.status()));
    result.insert(QStringLiteral("occurredAtUnixMs"),
                  QVariant::fromValue<qlonglong>(event.occurred_at_unix_ms()));
    result.insert(QStringLiteral("contractVersion"), QString::fromStdString(event.contract_version()));

    QVariantList diagnostics;
    for (const auto &diagnostic : event.diagnostics())
    {
        QVariantMap item;
        item.insert(QStringLiteral("code"), stableDiagnosticCode(QString::fromStdString(diagnostic.code())));
        item.insert(QStringLiteral("message"), QString::fromStdString(diagnostic.message()));
        item.insert(QStringLiteral("fieldPath"), QString::fromStdString(diagnostic.field_path()));
        item.insert(QStringLiteral("retryable"), diagnostic.retryable());
        diagnostics.append(item);
    }
    result.insert(QStringLiteral("diagnostics"), diagnostics);
    return result;
}

QVariantList RuntimeClient::discoveryLifecycleEventMaps(
    const cme::runtime::v1::ComponentDiscoveryLifecycleResponse &response)
{
    QVariantList result;
    if (!response.has_history())
        return result;
    for (const auto &event : response.history().events())
        result.append(discoveryLifecycleEventMap(event));
    return result;
}

bool RuntimeClient::discoveryLifecycle(
    const cme::runtime::v1::ComponentDiscoveryLifecycleQuery &query,
    cme::runtime::v1::ComponentDiscoveryLifecycleResponse *response,
    QString *error) const
{
    if (!response)
    {
        setError(error, QStringLiteral("Discovery lifecycle response must not be null."));
        return false;
    }
    if (!checkAddress(error))
        return false;
    rebuildStubs();
    cme::runtime::v1::ComponentDiscoveryLifecycleRequest request;
    *request.mutable_query() = query;
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->ListComponentDiscoveryLifecycle(&context, request, response), QStringLiteral("RuntimeQuery.ListComponentDiscoveryLifecycle"), error);
}

bool RuntimeClient::runtimeLogs(int limit,
                                cme::runtime::v1::RuntimeLogsResponse *response,
                                QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Runtime logs response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::QueryRequest request;
    request.set_limit(limit);
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->ListRuntimeLogs(&context, request, response), QStringLiteral("RuntimeQuery.ListRuntimeLogs"), error);
}

bool RuntimeClient::subscribeRuntimeLogs(RuntimeLogCallback callback, QString *error) const
{
    std::lock_guard subscriptionLock(m_logSubscriptionMutex);
    if (m_logSubscriptionThread.joinable()) {
        clearError(error);
        return true;
    }
    if (!callback) { setError(error, QStringLiteral("Runtime log callback must not be empty.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    m_logSubscriptionCancelled = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = m_logSubscriptionCancelled;
    const QString address = m_address;
    m_logSubscriptionContext = std::make_shared<grpc::ClientContext>();
    const auto contextHolder = m_logSubscriptionContext;
    m_logSubscriptionThread = std::thread([address, cancelled, contextHolder, callback] {
        auto channel = grpc::CreateChannel(address.toStdString(), grpc::InsecureChannelCredentials());
        auto stub = cme::runtime::v1::RuntimeEvents::NewStub(channel);
        grpc::ClientContext &context = *contextHolder;
        cme::runtime::v1::LogSubscriptionRequest request;
        request.set_subscriber_id("editor");
        auto reader = stub->SubscribeRuntimeLogs(&context, request);
        cme::runtime::v1::RuntimeLogRecord item;
        while (!cancelled->load() && reader->Read(&item)) {
            LogRecord record;
            record.timestamp_ms = item.timestamp_ms();
            record.sequence = item.sequence();
            record.level = item.level();
            record.source = item.source();
            record.code = item.code();
            record.context = item.context();
            record.message = item.message();
            callback(record);
        }
        const grpc::Status status = reader->Finish();
        if (!cancelled->load() && !status.ok() && status.error_code() != grpc::StatusCode::CANCELLED)
            reportGrpcFailure(status, QStringLiteral("RuntimeEvents.SubscribeRuntimeLogs"));
    });
    clearError(error);
    return true;
}

void RuntimeClient::stopRuntimeLogSubscription() const
{
    std::lock_guard subscriptionLock(m_logSubscriptionMutex);
    if (m_logSubscriptionCancelled)
        m_logSubscriptionCancelled->store(true);
    if (m_logSubscriptionContext)
        m_logSubscriptionContext->TryCancel();
    if (m_logSubscriptionThread.joinable())
        m_logSubscriptionThread.join();
    m_logSubscriptionCancelled.reset();
}

bool RuntimeClient::subscribeRuntimeEvents(RuntimeEventCallback callback, QString *error) const
{
    std::unique_lock subscriptionLock(m_runtimeEventSubscriptionMutex);
    if (m_runtimeEventSubscriptionThread.joinable()) {
        if (m_runtimeEventSubscriptionCancelled && !m_runtimeEventSubscriptionCancelled->load()) {
            clearError(error);
            return true;
        }
        if (m_runtimeEventSubscriptionContext)
            m_runtimeEventSubscriptionContext->TryCancel();
        std::thread oldReader = std::move(m_runtimeEventSubscriptionThread);
        subscriptionLock.unlock();
        oldReader.join();
        subscriptionLock.lock();
    }
    if (!callback) {
        setError(error, QStringLiteral("Runtime event callback must not be empty."));
        return false;
    }
    if (!checkAddress(error))
        return false;

    m_runtimeEventCallback = callback;
    m_runtimeEventSubscriptionCancelled = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = m_runtimeEventSubscriptionCancelled;
    const QString address = m_address;
    m_runtimeEventSubscriptionContext = std::make_shared<grpc::ClientContext>();
    const auto initialContext = m_runtimeEventSubscriptionContext;
    m_runtimeEventSubscriptionThread = std::thread([this, address, cancelled, initialContext, callback] {
        constexpr auto maxBackoff = std::chrono::milliseconds(2000);
        auto backoff = std::chrono::milliseconds(100);
        bool firstAttempt = true;
        while (!cancelled->load()) {
            auto channel = grpc::CreateChannel(address.toStdString(), grpc::InsecureChannelCredentials());
            auto stub = cme::runtime::v1::RuntimeEvents::NewStub(channel);
            std::shared_ptr<grpc::ClientContext> attemptContext;
            {
                std::lock_guard lock(m_runtimeEventSubscriptionMutex);
                attemptContext = firstAttempt ? initialContext : std::make_shared<grpc::ClientContext>();
                m_runtimeEventSubscriptionContext = attemptContext;
            }
            grpc::ClientContext &context = *attemptContext;
            context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(2));
            cme::runtime::v1::RuntimeEventSubscriptionRequest request;
            request.set_subscriber_id("editor");
            request.add_supported_contract_versions("1.0");
            request.set_requested_snapshot(true);
            auto reader = stub->SubscribeRuntimeEvents(&context, request);
            cme::runtime::v1::RuntimeEventEnvelope item;
            bool receivedSnapshot = false;
            while (!cancelled->load() && reader->Read(&item)) {
                receivedSnapshot = receivedSnapshot
                    || item.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT;
                callback(item);
            }
            const grpc::Status status = reader->Finish();
            if (cancelled->load())
                break;
            if (!status.ok())
                reportGrpcFailure(status, QStringLiteral("RuntimeEvents.SubscribeRuntimeEvents"));
            cme::runtime::v1::RuntimeEventEnvelope termination;
            termination.set_event_type(cme::runtime::v1::RUNTIME_EVENT_TYPE_DIAGNOSTIC);
            termination.set_event_id("stream-terminated");
            termination.mutable_diagnostic()->set_code(status.ok() ? "STREAM_CLOSED" : "STREAM_ERROR");
            termination.mutable_diagnostic()->set_severity("warning");
            termination.mutable_diagnostic()->set_message(status.ok()
                ? "Runtime event stream closed; reconnecting with a fresh snapshot."
                : QStringLiteral("Runtime event stream ended: %1").arg(QString::fromStdString(status.error_message())).toStdString());
            callback(termination);
            if (receivedSnapshot)
                backoff = std::chrono::milliseconds(100);
            firstAttempt = false;
            std::this_thread::sleep_for(backoff);
            backoff = std::min(backoff * 2, maxBackoff);
        }
    });
    clearError(error);
    return true;
}

bool RuntimeClient::requestRuntimeSnapshot(QString *error) const
{
    RuntimeEventCallback callback;
    {
        std::lock_guard subscriptionLock(m_runtimeEventSubscriptionMutex);
        callback = m_runtimeEventCallback;
    }
    if (!callback) {
        setError(error, QStringLiteral("Unified runtime event subscription is not active."));
        return false;
    }
    if (!checkAddress(error))
        return false;
    rebuildStubs();
    cme::runtime::v1::RuntimeEventSubscriptionRequest request;
    request.set_subscriber_id("editor-refresh");
    request.add_supported_contract_versions("1.0");
    request.set_requested_snapshot(true);
    request.set_force_fresh_snapshot(true);
    auto channel = grpc::CreateChannel(m_address.toStdString(), grpc::InsecureChannelCredentials());
    auto stub = cme::runtime::v1::RuntimeEvents::NewStub(channel);
    grpc::ClientContext context;
    auto reader = stub->SubscribeRuntimeEvents(&context, request);
    cme::runtime::v1::RuntimeEventEnvelope envelope;
    if (!reader->Read(&envelope)) {
        const grpc::Status status = reader->Finish();
        return checkRpc(status, QStringLiteral("RuntimeEvents.RequestRuntimeSnapshot"), error);
    }
    callback(envelope);
    context.TryCancel();
    reader->Finish();
    clearError(error);
    return true;
}

void RuntimeClient::stopRuntimeEventSubscription() const
{
    std::lock_guard subscriptionLock(m_runtimeEventSubscriptionMutex);
    if (m_runtimeEventSubscriptionCancelled)
        m_runtimeEventSubscriptionCancelled->store(true);
    if (m_runtimeEventSubscriptionContext)
        m_runtimeEventSubscriptionContext->TryCancel();
    if (m_runtimeEventSubscriptionThread.joinable())
        m_runtimeEventSubscriptionThread.join();
    m_runtimeEventSubscriptionCancelled.reset();
    m_runtimeEventSubscriptionContext.reset();
}

bool RuntimeClient::rejections(int limit,
                               cme::runtime::v1::RejectionsResponse *response,
                               QString *error) const
{
    if (!response) { setError(error, QStringLiteral("Rejections response must not be null.")); return false; }
    if (!checkAddress(error)) return false;
    rebuildStubs();
    cme::runtime::v1::QueryRequest request;
    request.set_limit(limit);
    grpc::ClientContext context;
    configureContext(&context);
    return checkRpc(m_query->ListRejections(&context, request, response), QStringLiteral("RuntimeQuery.ListRejections"), error);
}

} // namespace cme::editor

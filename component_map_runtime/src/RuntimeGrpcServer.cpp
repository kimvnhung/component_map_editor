#include "component_map_runtime/RuntimeGrpcServer.h"

#include <algorithm>
#include <chrono>
#include <thread>
#include <QDateTime>
#include <QSet>

namespace
{
using namespace cme::runtime;
using namespace cme::runtime::v1;

void setError(ControlResponse *response, const QString &code, const QString &message)
{
    response->set_success(false);
    response->set_error_code(code.toStdString());
    response->set_error_message(message.toStdString());
}
}

namespace cme::runtime
{

RuntimeGrpcServer::RuntimeGrpcServer(RuntimeEngine *engine,
                                     DeploymentManager *deploymentManager,
                                     RuntimeService *runtimeService,
                                     RuntimePersistence *persistence,
                                     ComponentCatalog *catalog)
    : m_engine(engine)
    , m_deploymentManager(deploymentManager)
    , m_runtimeService(runtimeService)
    , m_persistence(persistence)
    , m_catalog(catalog)
    , m_controlService(this)
    , m_eventService(this)
    , m_queryService(this)
{
    log_set_source("core");
    if (m_persistence) {
        m_persistence->setRuntimeLogPublisher([this](const PersistedRuntimeLog &log) {
            LogRecord record;
            record.timestamp_ms = log.createdAt;
            record.level = log.level.toStdString();
            record.source = "core";
            record.code = log.code.toStdString();
            record.context = record.code;
            record.message = log.message.toStdString();
            publishLog(record);
        });
    }
    m_logSinkId = log_add_sink([this](const LogRecord &record) { publishLog(record); });
    if (m_engine) {
        m_engine->setObservationPublisher([this](const RuntimeEvent &event) {
            RuntimeEventEnvelope envelope;
            envelope.set_contract_version("1.0");
            envelope.set_event_type(RUNTIME_EVENT_TYPE_EXECUTION_EVENT);
            envelope.set_occurred_at_unix_ms(QDateTime::currentMSecsSinceEpoch());
            auto *execution = envelope.mutable_execution_event();
            execution->set_event_id(event.eventId.toStdString());
            execution->set_status("accepted");
            publishRuntimeEvent(std::move(envelope));
        });
        m_engine->setRejectionPublisher([this](const RejectionRecord &record) {
            RuntimeEventEnvelope envelope;
            envelope.set_contract_version("1.0");
            envelope.set_event_type(RUNTIME_EVENT_TYPE_REJECTION);
            envelope.set_occurred_at_unix_ms(QDateTime::currentMSecsSinceEpoch());
            auto *rejection = envelope.mutable_rejection();
            rejection->set_event_id(record.eventId.toStdString());
            rejection->set_idempotency_key(record.idempotencyKey.toStdString());
            rejection->set_target_component_id(record.targetComponentId.toStdString());
            rejection->set_route_id(record.routeId.toStdString());
            rejection->set_reason_code(record.reasonCode.toStdString());
            rejection->set_mailbox_depth(record.mailboxDepth);
            {
                std::lock_guard lock(m_runtimeEventSubscribersMutex);
                if (m_runtimeEventRejections.size() == 50)
                    m_runtimeEventRejections.pop_front();
                m_runtimeEventRejections.push_back(*rejection);
            }
            publishRuntimeEvent(std::move(envelope));
        });
    }
}

RuntimeGrpcServer::~RuntimeGrpcServer()
{
    shutdown();
    log_remove_sink(m_logSinkId);
    if (m_persistence)
        m_persistence->setRuntimeLogPublisher({});
}

bool RuntimeGrpcServer::start(const QString &address, QString *error)
{
    if (m_server)
    {
        if (error) error->clear();
        return true;
    }
    grpc::ServerBuilder builder;
    builder.AddListeningPort(address.toStdString(), grpc::InsecureServerCredentials());
    builder.RegisterService(&m_controlService);
    builder.RegisterService(&m_eventService);
    builder.RegisterService(&m_queryService);
    m_server = builder.BuildAndStart();
    if (!m_server)
    {
        if (error) *error = QStringLiteral("Unable to start gRPC server.");
        return false;
    }
    if (error) error->clear();
    return true;
}

void RuntimeGrpcServer::publishRuntimeEvent(RuntimeEventEnvelope event)
{
    std::lock_guard subscribersLock(m_runtimeEventSubscribersMutex);
    event.set_stream_sequence(m_runtimeEventSequence++);
    if (event.event_id().empty())
        event.set_event_id(QStringLiteral("runtime-event-%1").arg(event.stream_sequence()).toStdString());
    for (const auto &subscriber : m_runtimeEventSubscribers) {
        {
            std::lock_guard lock(subscriber->mutex);
            if (!subscriber->closed) {
                constexpr size_t maxQueueSize = 512;
                if (subscriber->events.size() >= maxQueueSize) {
                    subscriber->events.pop_front();
                    RuntimeEventEnvelope diagnostic;
                    diagnostic.set_contract_version("1.0");
                    diagnostic.set_stream_sequence(m_runtimeEventSequence++);
                    diagnostic.set_event_id(QStringLiteral("overflow-%1").arg(diagnostic.stream_sequence()).toStdString());
                    diagnostic.set_event_type(RUNTIME_EVENT_TYPE_DIAGNOSTIC);
                    diagnostic.set_occurred_at_unix_ms(QDateTime::currentMSecsSinceEpoch());
                    diagnostic.mutable_diagnostic()->set_code("BUFFER_OVERFLOW");
                    diagnostic.mutable_diagnostic()->set_severity("warning");
                    diagnostic.mutable_diagnostic()->set_message("Runtime event buffer overflow; oldest event was dropped.");
                    subscriber->events.push_back(std::move(diagnostic));
                    if (subscriber->events.size() >= maxQueueSize)
                        subscriber->events.pop_front();
                }
                subscriber->events.push_back(event);
            }
        }
        subscriber->condition.notify_one();
    }
}

void RuntimeGrpcServer::publishRuntimeLog(const LogRecord &record)
{
    RuntimeEventEnvelope envelope;
    envelope.set_contract_version("1.0");
    envelope.set_event_type(RUNTIME_EVENT_TYPE_RUNTIME_LOG);
    envelope.set_occurred_at_unix_ms(record.timestamp_ms);
    auto *log = envelope.mutable_runtime_log();
    log->set_timestamp_ms(record.timestamp_ms);
    log->set_level(record.level);
    log->set_source(record.source);
    log->set_code(record.code);
    log->set_message(record.message);
    log->set_context(record.context);
    log->set_sequence(record.sequence);
    publishRuntimeEvent(std::move(envelope));
}

void RuntimeGrpcServer::publishLog(const LogRecord &record)
{
    publishRuntimeLog(record);
    std::lock_guard subscribersLock(m_logSubscribersMutex);
    for (const auto &subscriber : m_logSubscribers) {
        {
            std::lock_guard lock(subscriber->mutex);
            if (!subscriber->closed)
                subscriber->records.push_back(record);
        }
        subscriber->condition.notify_one();
    }
}

void RuntimeGrpcServer::shutdown()
{
    {
        std::lock_guard subscribersLock(m_logSubscribersMutex);
        for (const auto &subscriber : m_logSubscribers) {
            std::lock_guard lock(subscriber->mutex);
            subscriber->closed = true;
            subscriber->condition.notify_one();
        }
    }
    {
        std::lock_guard subscribersLock(m_runtimeEventSubscribersMutex);
        for (const auto &subscriber : m_runtimeEventSubscribers) {
            std::lock_guard lock(subscriber->mutex);
            subscriber->closed = true;
            subscriber->condition.notify_one();
        }
    }
    if (m_server)
    {
        m_server->Shutdown();
        m_server->Wait();
        m_server.reset();
    }
    {
        std::lock_guard subscribersLock(m_logSubscribersMutex);
        m_logSubscribers.clear();
    }
    std::lock_guard subscribersLock(m_runtimeEventSubscribersMutex);
    m_runtimeEventSubscribers.clear();
}

bool RuntimeGrpcServer::isRunning() const
{
    return m_server != nullptr;
}

grpc::Status RuntimeGrpcServer::ControlService::DeployGraph(
    grpc::ServerContext *, const DeployGraphRequest *request, ControlResponse *response)
{
    if (!request->has_graph())
    {
        setError(response, QStringLiteral("GRAPH_REQUIRED"), QStringLiteral("Graph is required."));
        return grpc::Status::OK;
    }
    const auto result = m_owner->m_deploymentManager->deploy(request->graph());
    if (!result.valid())
    {
        const auto &issue = result.issues(0);
        setError(response, QString::fromStdString(issue.code()), QString::fromStdString(issue.message()));
        return grpc::Status::OK;
    }
    if (m_owner->m_persistence)
    {
        QString error;
        if (!m_owner->m_persistence->saveGraph(request->graph(), &error))
        {
            setError(response, QStringLiteral("PERSISTENCE_FAILURE"), error);
            return grpc::Status::OK;
        }
    }
    response->set_success(true);
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::ControlService::ActivateGraph(
    grpc::ServerContext *, const ActivateGraphRequest *, ControlResponse *response)
{
    const auto result = m_owner->m_deploymentManager->activate();
    if (!result.valid())
    {
        const auto &issue = result.issues(0);
        setError(response, QString::fromStdString(issue.code()), QString::fromStdString(issue.message()));
        return grpc::Status::OK;
    }
    response->set_success(true);
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::ControlService::StartRuntime(
    grpc::ServerContext *, const EmptyRequest *, ControlResponse *response)
{
    QString error;
    if (!m_owner->m_engine->start(&error))
    {
        setError(response, QStringLiteral("START_FAILED"), error);
        return grpc::Status::OK;
    }
    response->set_success(true);
    response->set_status(m_owner->m_runtimeService->status());
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::ControlService::StopRuntime(
    grpc::ServerContext *, const EmptyRequest *, ControlResponse *response)
{
    QString error;
    if (!m_owner->m_engine->stop(&error))
    {
        setError(response, QStringLiteral("STOP_FAILED"), error);
        return grpc::Status::OK;
    }
    response->set_success(true);
    response->set_status(m_owner->m_runtimeService->status());
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::ControlService::GetRuntimeStatus(
    grpc::ServerContext *, const RuntimeStatusRequest *, RuntimeStatusResponse *response)
{
    response->set_success(true);
    response->set_status(m_owner->m_runtimeService->status());
    response->set_runtime_id(m_owner->m_runtimeService->descriptor().runtime_id());
    response->set_protocol_version(m_owner->m_runtimeService->descriptor().protocol_version());
    if (m_owner->m_deploymentManager->hasActiveGraph())
    {
        response->set_graph_version(m_owner->m_deploymentManager->activeGraph().graph_version());
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::EventService::SubscribeRuntimeEvents(
    grpc::ServerContext *context, const RuntimeEventSubscriptionRequest *request,
    grpc::ServerWriter<RuntimeEventEnvelope> *writer)
{
    if (!request->requested_snapshot())
    {
        RuntimeEventEnvelope diagnostic;
        diagnostic.set_contract_version("1.0");
        diagnostic.set_stream_sequence(1);
        diagnostic.set_event_id("contract-error");
        diagnostic.set_event_type(RUNTIME_EVENT_TYPE_DIAGNOSTIC);
        diagnostic.mutable_diagnostic()->set_code("SNAPSHOT_REQUIRED");
        diagnostic.mutable_diagnostic()->set_severity("error");
        diagnostic.mutable_diagnostic()->set_message("A runtime event subscription must request a snapshot.");
        writer->Write(diagnostic);
        return grpc::Status::OK;
    }

    bool supported = false;
    for (const auto &version : request->supported_contract_versions())
        supported = supported || version == "1.0";
    if (!supported)
    {
        RuntimeEventEnvelope diagnostic;
        diagnostic.set_contract_version("1.0");
        diagnostic.set_stream_sequence(1);
        diagnostic.set_event_id("contract-error");
        diagnostic.set_event_type(RUNTIME_EVENT_TYPE_DIAGNOSTIC);
        diagnostic.mutable_diagnostic()->set_code("UNSUPPORTED_CONTRACT_VERSION");
        diagnostic.mutable_diagnostic()->set_severity("error");
        diagnostic.mutable_diagnostic()->set_message("No mutually supported runtime event contract version.");
        writer->Write(diagnostic);
        return grpc::Status::OK;
    }

    RuntimeEventEnvelope snapshot;
    snapshot.set_contract_version("1.0");
    snapshot.set_event_id(QStringLiteral("snapshot-%1").arg(m_owner->m_runtimeEventSequence).toStdString());
    snapshot.set_event_type(RUNTIME_EVENT_TYPE_SNAPSHOT);
    snapshot.set_occurred_at_unix_ms(QDateTime::currentMSecsSinceEpoch());
    auto *status = snapshot.mutable_snapshot()->mutable_runtime_status();
    status->set_success(true);
    status->set_status(m_owner->m_runtimeService->status());
    status->set_runtime_id(m_owner->m_runtimeService->descriptor().runtime_id());
    status->set_protocol_version(m_owner->m_runtimeService->descriptor().protocol_version());
    if (m_owner->m_deploymentManager->hasActiveGraph()) {
        const auto &graph = m_owner->m_deploymentManager->activeGraph();
        status->set_graph_version(graph.graph_version());
        for (const auto &component : graph.components()) {
            cme::runtime::v1::ComponentStatusResponse componentStatus;
            const QString id = QString::fromStdString(component.instance_id());
            componentStatus.set_component_id(component.instance_id());
            componentStatus.set_component_type(component.component_type());
            componentStatus.set_found(m_owner->m_engine->stateStore().contains(id)
                                      || m_owner->m_engine->actorStatus(id) != ActorStatus::Stopped);
            componentStatus.set_status(QString::number(static_cast<int>(m_owner->m_engine->actorStatus(id))).toStdString());
            componentStatus.set_mailbox_depth(m_owner->m_engine->mailboxDepth(id));
            const QByteArray state = m_owner->m_engine->componentState(id);
            componentStatus.set_state(state.constData(), state.size());
            *snapshot.mutable_snapshot()->add_component_statuses() = componentStatus;
        }
    }
    QSet<std::string> snapshotRejectionIds;
    {
        std::lock_guard lock(m_owner->m_runtimeEventSubscribersMutex);
        for (const auto &item : m_owner->m_runtimeEventRejections) {
            *snapshot.mutable_snapshot()->mutable_rejections()->add_items() = item;
            snapshotRejectionIds.insert(item.event_id());
        }
    }
    if (m_owner->m_persistence) {
        QString error;
        const auto persistedRejections = m_owner->m_persistence->rejections(50, &error);
        for (const auto &item : persistedRejections) {
            if (snapshotRejectionIds.contains(item.eventId.toStdString()))
                continue;
            auto *out = snapshot.mutable_snapshot()->mutable_rejections()->add_items();
            out->set_event_id(item.eventId.toStdString());
            out->set_idempotency_key(item.idempotencyKey.toStdString());
            out->set_target_component_id(item.targetComponentId.toStdString());
            out->set_route_id(item.routeId.toStdString());
            out->set_reason_code(item.reasonCode.toStdString());
            out->set_mailbox_depth(item.mailboxDepth);
        }

        const auto history = m_owner->m_persistence->eventHistory(50, &error);
        for (const auto &item : history) {
            auto *out = snapshot.mutable_snapshot()->mutable_event_history()->add_items();
            out->set_event_id(item.eventId.toStdString());
            out->set_status(item.status.toStdString());
            out->set_failure_code(item.failureCode.toStdString());
            out->set_failure_message(item.failureMessage.toStdString());
            out->set_created_at(item.createdAt);
        }
        const auto logs = m_owner->m_persistence->runtimeLogs(50, &error);
        for (const auto &item : logs) {
            auto *out = snapshot.mutable_snapshot()->mutable_runtime_logs()->add_items();
            out->set_level(item.level.toStdString());
            out->set_code(item.code.toStdString());
            out->set_message(item.message.toStdString());
            out->set_created_at(item.createdAt);
        }
    }
    if (request->force_fresh_snapshot()) {
        snapshot.set_stream_sequence(1);
        if (!writer->Write(snapshot))
            return grpc::Status::OK;
        return grpc::Status::OK;
    }

    auto subscriber = std::make_shared<RuntimeGrpcServer::RuntimeEventSubscriber>();
    {
        std::lock_guard lock(m_owner->m_runtimeEventSubscribersMutex);
        snapshot.set_stream_sequence(m_owner->m_runtimeEventSequence++);
        snapshot.set_event_id(QStringLiteral("snapshot-%1").arg(snapshot.stream_sequence()).toStdString());
        m_owner->m_runtimeEventSubscribers.push_back(subscriber);
    }
    if (!writer->Write(snapshot)) {
        std::lock_guard lock(m_owner->m_runtimeEventSubscribersMutex);
        auto &subscribers = m_owner->m_runtimeEventSubscribers;
        subscribers.erase(std::remove(subscribers.begin(), subscribers.end(), subscriber), subscribers.end());
        return grpc::Status::OK;
    }
    while (!context->IsCancelled()) {
        RuntimeEventEnvelope event;
        {
            std::unique_lock lock(subscriber->mutex);
            subscriber->condition.wait(lock, [&] {
                return subscriber->closed || !subscriber->events.empty() || context->IsCancelled();
            });
            if (subscriber->closed || context->IsCancelled())
                break;
            event = std::move(subscriber->events.front());
            subscriber->events.pop_front();
        }
        if (!writer->Write(event))
            break;
    }
    {
        std::lock_guard lock(m_owner->m_runtimeEventSubscribersMutex);
        auto &subscribers = m_owner->m_runtimeEventSubscribers;
        subscribers.erase(std::remove(subscribers.begin(), subscribers.end(), subscriber), subscribers.end());
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::EventService::SubscribeRuntimeLogs(
    grpc::ServerContext *context, const LogSubscriptionRequest *,
    grpc::ServerWriter<RuntimeLogRecord> *writer)
{
    auto subscriber = std::make_shared<RuntimeGrpcServer::LogSubscriber>();
    {
        std::lock_guard lock(m_owner->m_logSubscribersMutex);
        m_owner->m_logSubscribers.push_back(subscriber);
    }

    while (!context->IsCancelled()) {
        LogRecord record;
        {
            std::unique_lock lock(subscriber->mutex);
            subscriber->condition.wait(lock, [&] {
                return subscriber->closed || !subscriber->records.empty() || context->IsCancelled();
            });
            if (subscriber->closed || context->IsCancelled())
                break;
            record = std::move(subscriber->records.front());
            subscriber->records.pop_front();
        }
        RuntimeLogRecord output;
        output.set_timestamp_ms(record.timestamp_ms);
        output.set_level(record.level);
        output.set_source(record.source);
        output.set_code(record.code);
        output.set_message(record.message);
        output.set_context(record.context);
        output.set_sequence(record.sequence);
        if (!writer->Write(output))
            break;
    }

    {
        std::lock_guard lock(m_owner->m_logSubscribersMutex);
        auto &subscribers = m_owner->m_logSubscribers;
        subscribers.erase(std::remove(subscribers.begin(), subscribers.end(), subscriber), subscribers.end());
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::EventService::PublishEvent(
    grpc::ServerContext *, const PublishEventRequest *request, PublishEventResponse *response)
{
    RuntimeEvent event;
    event.eventId = QString::fromStdString(request->event_id());
    event.idempotencyKey = QString::fromStdString(request->idempotency_key());
    event.messageType = QString::fromStdString(request->message_type());
    event.targetComponentId = QString::fromStdString(request->target_component_id());
    event.payload = QByteArray(request->payload().data(), static_cast<int>(request->payload().size()));
    RuntimeFailure failure;
    if (!m_owner->m_engine->publish(event, &failure))
    {
        response->set_error_code(failure.code.toStdString());
        response->set_error_message(failure.message.toStdString());
        response->set_duplicate(failure.code == QStringLiteral("IDEMPOTENCY_IN_FLIGHT"));
        return grpc::Status::OK;
    }
    if (!m_owner->m_engine->backgroundExecution())
        m_owner->m_engine->processAll();
    else
        m_owner->m_engine->waitForIdle(5000);

    response->set_accepted(true);
    response->set_duplicate(false);
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::GetComponentStatus(
    grpc::ServerContext *, const ComponentStatusRequest *request, ComponentStatusResponse *response)
{
    const QString componentId = QString::fromStdString(request->component_id());
    response->set_component_id(request->component_id());
    if (!m_owner->m_engine->stateStore().contains(componentId)
        && m_owner->m_engine->actorStatus(componentId) == ActorStatus::Stopped)
    {
        return grpc::Status::OK;
    }
    response->set_found(true);
    response->set_status(QString::number(static_cast<int>(m_owner->m_engine->actorStatus(componentId))).toStdString());
    if (m_owner->m_deploymentManager->hasActiveGraph())
    {
        for (const auto &component : m_owner->m_deploymentManager->activeGraph().components())
        {
            if (component.instance_id() == request->component_id())
            {
                response->set_component_type(component.component_type());
                break;
            }
        }
    }
    response->set_mailbox_depth(m_owner->m_engine->mailboxDepth(componentId));
    response->set_state(m_owner->m_engine->componentState(componentId).constData(),
                        m_owner->m_engine->componentState(componentId).size());
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::ListComponentCatalog(
    grpc::ServerContext *, const cme::runtime::v1::ComponentCatalogRequest *request,
    cme::runtime::v1::ComponentCatalogResponse *response)
{
    if (!m_owner->m_catalog)
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "Component catalog is not configured.");

    CatalogFilter filter;
    int pageSize = 0;
    int pageOffset = 0;
    QString requestedContract = QStringLiteral("1.0.0");
    if (!request->supported_contract_versions().empty())
    {
        requestedContract = QString::fromStdString(request->supported_contract_versions(0));
    }
    if (request->has_query())
    {
        requestedContract = request->query().contract_version().empty()
            ? requestedContract : QString::fromStdString(request->query().contract_version());
        pageSize = request->query().page_size();
        bool pageOk = false;
        pageOffset = QString::fromStdString(request->query().page_token()).toInt(&pageOk);
        if (!pageOk)
            pageOffset = 0;
    }
    if (requestedContract != QStringLiteral("1.0.0"))
    {
        auto *diagnostic = response->mutable_catalog()->add_diagnostics();
        diagnostic->set_code("UNSUPPORTED_CONTRACT_VERSION");
        diagnostic->set_message("Requested component contract version is not supported.");
        diagnostic->set_field_path("query.contract_version");
        diagnostic->set_retryable(false);
        return grpc::Status::OK;
    }
    if (request->has_query())
    {
        const auto &query = request->query();
        if (!query.identity_filter().empty())
            filter.identity = QString::fromStdString(query.identity_filter());
        if (!query.category_filter().empty())
            filter.category = QString::fromStdString(query.category_filter());
        if (!query.source_filter().empty())
        {
            filter.filterSource = true;
            filter.source = QString::fromStdString(query.source_filter()) == QStringLiteral("network")
                                ? ComponentSource::Network : ComponentSource::Builtin;
        }
        if (!query.status_filter().empty())
        {
            filter.filterStatus = true;
            const QString status = QString::fromStdString(query.status_filter());
            if (status == QStringLiteral("available")) filter.status = ComponentStatus::Available;
            else if (status == QStringLiteral("unavailable")) filter.status = ComponentStatus::Unavailable;
            else if (status == QStringLiteral("rejected")) filter.status = ComponentStatus::Rejected;
            else if (status == QStringLiteral("removed")) filter.status = ComponentStatus::Removed;
            else filter.status = ComponentStatus::Registered;
        }
    }

    auto *catalogResponse = response->mutable_catalog();
    catalogResponse->set_catalog_version(m_owner->m_catalog->snapshotVersion());
    const QList<ComponentDescriptor> descriptors = m_owner->m_catalog->snapshot(filter);
    const int begin = qBound(0, pageOffset, descriptors.size());
    const int end = pageSize > 0 ? qMin(begin + pageSize, descriptors.size()) : descriptors.size();
    for (int descriptorIndex = begin; descriptorIndex < end; ++descriptorIndex)
    {
        const auto &descriptor = descriptors.at(descriptorIndex);
        auto *output = catalogResponse->add_components();
        output->set_identity(descriptor.identity.toStdString());
        output->set_version(descriptor.version.toStdString());
        output->set_contract_version(descriptor.contractVersion.toStdString());
        output->set_source(descriptor.source == ComponentSource::Network
                               ? cme::COMPONENT_SOURCE_NETWORK : cme::COMPONENT_SOURCE_BUILTIN);
        output->set_source_id(descriptor.sourceId.toStdString());
        output->set_status(static_cast<cme::ComponentStatus>(static_cast<int>(descriptor.status) + 1));
        output->set_trust_state(static_cast<cme::TrustState>(static_cast<int>(descriptor.trustState) + 1));
        output->set_title(descriptor.title.toStdString());
        output->set_category(descriptor.category.toStdString());
        output->set_icon(descriptor.icon.toStdString());
        output->set_shape(descriptor.shape.toStdString());
        output->set_description(descriptor.description.toStdString());
        output->set_default_width(descriptor.defaultWidth);
        output->set_default_height(descriptor.defaultHeight);
        for (const auto &property : descriptor.properties)
        {
            auto *item = output->add_properties();
            item->set_id(property.id.toStdString());
            item->set_type(property.type.toStdString());
            item->set_required(property.required);
            item->set_default_value(property.defaultValue.toStdString());
            item->set_label(property.label.toStdString());
            item->set_description(property.description.toStdString());
            for (auto it = property.constraints.cbegin(); it != property.constraints.cend(); ++it)
                (*item->mutable_constraints())[it.key().toStdString()] = it.value().toStdString();
        }
        for (const auto &property : descriptor.outputProperties)
        {
            auto *item = output->add_output_properties();
            item->set_id(property.id.toStdString());
            item->set_type(property.type.toStdString());
            item->set_required(property.required);
            item->set_default_value(property.defaultValue.toStdString());
            item->set_label(property.label.toStdString());
            item->set_description(property.description.toStdString());
            for (auto it = property.constraints.cbegin(); it != property.constraints.cend(); ++it)
                (*item->mutable_constraints())[it.key().toStdString()] = it.value().toStdString();
        }
        for (const auto &port : descriptor.ports)
        {
            auto *item = output->add_ports();
            item->set_id(port.id.toStdString());
            item->set_direction(port.direction.toStdString());
            item->set_payload_type(port.payloadType.toStdString());
            item->set_cardinality(port.cardinality.toStdString());
            item->set_required(port.required);
            item->set_label(port.label.toStdString());
            item->set_description(port.description.toStdString());
        }
        auto *execution = output->mutable_execution();
        execution->set_mode(descriptor.execution.mode == ExecutionMode::RemoteWorker
                                ? cme::COMPONENT_EXECUTION_MODE_REMOTE_WORKER
                                : cme::COMPONENT_EXECUTION_MODE_BUILTIN);
        for (const auto &value : descriptor.execution.capabilities)
            execution->add_capabilities(value.toStdString());
        for (const auto &value : descriptor.execution.inputRequirements)
            execution->add_input_requirements(value.toStdString());
        for (const auto &value : descriptor.execution.outputGuarantees)
            execution->add_output_guarantees(value.toStdString());
        execution->set_worker_capability_reference(descriptor.execution.workerCapabilityReference.toStdString());
        execution->set_protocol(descriptor.execution.protocol.toStdString());
        execution->set_timeout_ms(descriptor.execution.timeoutMs);
        execution->set_supports_cancellation(descriptor.execution.supportsCancellation);
        execution->set_retryable(descriptor.execution.retryable);
        execution->set_idempotent(descriptor.execution.idempotent);
        execution->set_error_behavior(descriptor.execution.errorBehavior.toStdString());
    }
    if (pageSize > 0 && end < descriptors.size())
        catalogResponse->set_next_page_token(QString::number(end).toStdString());
    for (const auto &diagnostic : m_owner->m_catalog->allDiagnostics())
    {
        auto *outputDiagnostic = catalogResponse->add_diagnostics();
        outputDiagnostic->set_code(diagnostic.code.toStdString());
        outputDiagnostic->set_message(diagnostic.message.toStdString());
        outputDiagnostic->set_field_path(diagnostic.fieldPath.toStdString());
        outputDiagnostic->set_retryable(diagnostic.retryable);
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::ListComponentDiscoveryLifecycle(
    grpc::ServerContext *, const ComponentDiscoveryLifecycleRequest *request,
    ComponentDiscoveryLifecycleResponse *response)
{
    if (!m_owner->m_persistence)
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION,
                            "Persistence is not configured.");

    PersistedDiscoveryLifecycleQuery query;
    if (request->has_query())
    {
        const auto &input = request->query();
        query.sourceId = QString::fromStdString(input.source_id());
        query.componentIdentity = QString::fromStdString(input.component_identity());
        query.version = QString::fromStdString(input.version());
        query.kind = QString::fromStdString(input.kind());
        query.limit = input.limit() > 0 ? input.limit() : 100;
        bool validPageToken = false;
        query.offset = QString::fromStdString(input.page_token()).toInt(&validPageToken);
        if (!validPageToken)
            query.offset = 0;
    }

    QString error;
    const auto history = m_owner->m_persistence->discoveryLifecycleHistory(query, &error);
    if (!error.isEmpty())
        return grpc::Status(grpc::StatusCode::INTERNAL, error.toStdString());

    auto *outputHistory = response->mutable_history();
    if (history.nextOffset >= 0)
        outputHistory->set_next_page_token(QString::number(history.nextOffset).toStdString());
    for (const auto &item : history.events)
    {
        auto *event = outputHistory->add_events();
        event->set_event_id(item.eventId.toStdString());
        event->set_source_id(item.sourceId.toStdString());
        event->set_component_identity(item.componentIdentity.toStdString());
        event->set_version(item.version.toStdString());
        event->set_kind(item.kind.toStdString());
        event->set_status(item.status.toStdString());
        event->set_occurred_at_unix_ms(item.occurredAt);
        event->set_contract_version(item.contractVersion.toStdString());
        for (const auto &diagnostic : item.diagnostics)
        {
            auto *outputDiagnostic = event->add_diagnostics();
            outputDiagnostic->set_code(diagnostic.code.toStdString());
            outputDiagnostic->set_message(diagnostic.message.toStdString());
            outputDiagnostic->set_field_path(diagnostic.fieldPath.toStdString());
            outputDiagnostic->set_retryable(diagnostic.retryable);
        }
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::ListEventHistory(
    grpc::ServerContext *, const QueryRequest *request, EventHistoryResponse *response)
{
    if (!m_owner->m_persistence)
    {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "Persistence is not configured.");
    }
    QString error;
    const auto items = m_owner->m_persistence->eventHistory(request->limit() > 0 ? request->limit() : 100,
                                                            &error);
    if (!error.isEmpty())
    {
        return grpc::Status(grpc::StatusCode::INTERNAL, error.toStdString());
    }
    for (const auto &item : items)
    {
        auto *output = response->add_items();
        output->set_event_id(item.eventId.toStdString());
        output->set_status(item.status.toStdString());
        output->set_failure_code(item.failureCode.toStdString());
        output->set_failure_message(item.failureMessage.toStdString());
        output->set_created_at(item.createdAt);
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::ListRuntimeLogs(
    grpc::ServerContext *, const QueryRequest *request, RuntimeLogsResponse *response)
{
    if (!m_owner->m_persistence)
    {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "Persistence is not configured.");
    }
    QString error;
    const auto items = m_owner->m_persistence->runtimeLogs(request->limit() > 0 ? request->limit() : 100,
                                                           &error);
    if (!error.isEmpty())
    {
        return grpc::Status(grpc::StatusCode::INTERNAL, error.toStdString());
    }
    for (const auto &item : items)
    {
        auto *output = response->add_items();
        output->set_level(item.level.toStdString());
        output->set_code(item.code.toStdString());
        output->set_message(item.message.toStdString());
        output->set_created_at(item.createdAt);
    }
    return grpc::Status::OK;
}

grpc::Status RuntimeGrpcServer::QueryService::ListRejections(
    grpc::ServerContext *, const QueryRequest *request, RejectionsResponse *response)
{
    if (!m_owner->m_persistence)
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "Persistence is not configured.");
    QString error;
    const auto items = m_owner->m_persistence->rejections(request->limit() > 0 ? request->limit() : 100, &error);
    if (!error.isEmpty())
        return grpc::Status(grpc::StatusCode::INTERNAL, error.toStdString());
    for (const auto &item : items) {
        auto *output = response->add_items();
        output->set_event_id(item.eventId.toStdString());
        output->set_idempotency_key(item.idempotencyKey.toStdString());
        output->set_target_component_id(item.targetComponentId.toStdString());
        output->set_route_id(item.routeId.toStdString());
        output->set_reason_code(item.reasonCode.toStdString());
        output->set_mailbox_depth(item.mailboxDepth);
    }
    return grpc::Status::OK;
}

} // namespace cme::runtime

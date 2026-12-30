#include "component_map_runtime/RuntimeCore.h"
#include "component_map_runtime/RuntimePersistence.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QIODevice>
#include <QMutexLocker>
#include <QSet>
#include <utility>

namespace
{
using namespace cme::runtime;
using namespace cme::runtime::v1;

void setFailure(RuntimeFailure *failure, const QString &code, const QString &message,
                const RuntimeEvent &event, const QString &componentId)
{
    if (!failure)
    {
        return;
    }
    failure->code = code;
    failure->message = message;
    failure->eventId = event.eventId;
    failure->componentId = componentId;
}
}

namespace cme::runtime
{

Mailbox::Mailbox(qsizetype capacity)
    : m_capacity(qMax<qsizetype>(0, capacity))
{
}

bool Mailbox::enqueue(const RuntimeEvent &event)
{
    if (m_events.size() >= m_capacity)
    {
        return false;
    }
    m_events.enqueue(event);
    return true;
}

bool Mailbox::dequeue(RuntimeEvent *event)
{
    if (!event || m_events.isEmpty())
    {
        return false;
    }
    *event = m_events.dequeue();
    return true;
}

void Mailbox::clear()
{
    m_events.clear();
}

qsizetype Mailbox::size() const
{
    return m_events.size();
}

qsizetype Mailbox::capacity() const
{
    return m_capacity;
}

bool Mailbox::empty() const
{
    return m_events.isEmpty();
}

QByteArray ComponentStateStore::value(const QString &instanceId) const
{
    QMutexLocker locker(&m_mutex);
    return m_states.value(instanceId);
}

void ComponentStateStore::setValue(const QString &instanceId, const QByteArray &state)
{
    QMutexLocker locker(&m_mutex);
    m_states.insert(instanceId, state);
}

void ComponentStateStore::clear()
{
    QMutexLocker locker(&m_mutex);
    m_states.clear();
}

bool ComponentStateStore::contains(const QString &instanceId) const
{
    QMutexLocker locker(&m_mutex);
    return m_states.contains(instanceId);
}

RuntimeEngine::RuntimeEngine(RuntimeService *runtimeService,
                             DeploymentManager *deploymentManager,
                             const RuntimeHandlerRegistry *handlerRegistry,
                             qsizetype mailboxCapacity,
                             RuntimePersistence *persistence)
    : m_runtimeService(runtimeService)
    , m_deploymentManager(deploymentManager)
    , m_handlerRegistry(handlerRegistry)
    , m_mailboxCapacity(mailboxCapacity)
    , m_persistence(persistence)
{
}

RuntimeEngine::~RuntimeEngine()
{
    stop(nullptr);
}

void RuntimeEngine::setBackgroundExecution(bool enabled, int maxConcurrency)
{
    if (m_running)
        return;
    m_backgroundExecution = enabled;
    if (enabled)
        m_scheduler = std::make_unique<RuntimeActorScheduler>(maxConcurrency, m_mailboxCapacity);
    else
        m_scheduler.reset();
}

bool RuntimeEngine::backgroundExecution() const
{
    return m_backgroundExecution;
}

void RuntimeEngine::setObservationPublisher(std::function<void(const RuntimeEvent &)> publisher)
{
    m_observationPublisher = std::move(publisher);
}

void RuntimeEngine::setRejectionPublisher(std::function<void(const RejectionRecord &)> publisher)
{
    m_rejectionPublisher = std::move(publisher);
}

bool RuntimeEngine::submitToScheduler(const QString &actorId)
{
    if (!m_scheduler)
        return false;
    return m_scheduler->submit(actorId, [this, actorId] {
        auto it = m_actors.find(actorId);
        if (it == m_actors.end())
            return;
        it->queuedForScheduling = false;
        dispatchFromActor(actorId);
        it = m_actors.find(actorId);
        if (it != m_actors.end() && !it->mailbox.empty())
            submitToScheduler(actorId);
    });
}

bool RuntimeEngine::start(QString *error)
{
    if (!m_runtimeService || !m_deploymentManager || !m_handlerRegistry)
    {
        if (error)
        {
            *error = QStringLiteral("Runtime dependencies are required.");
        }
        return false;
    }
    if (!m_deploymentManager->hasActiveGraph())
    {
        if (error)
        {
            *error = QStringLiteral("An active graph is required before starting.");
        }
        return false;
    }
    if (m_running)
    {
        if (error)
        {
            error->clear();
        }
        return true;
    }
    if (!m_runtimeService->start(error))
    {
        return false;
    }
    if (!resolveActors(error))
    {
        m_runtimeService->stop();
        return false;
    }
    if (m_persistence)
    {
        if (!m_persistence->saveGraph(m_deploymentManager->activeGraph(), error)
            || !recover(error))
        {
            m_runtimeService->stop();
            return false;
        }
    }
    m_running = true;
    if (m_backgroundExecution)
    {
        if (!m_scheduler)
            m_scheduler = std::make_unique<RuntimeActorScheduler>(1, m_mailboxCapacity);
        m_scheduler->start();
        for (auto it = m_actors.cbegin(); it != m_actors.cend(); ++it)
        {
            if (!it->mailbox.empty())
                submitToScheduler(it.key());
        }
    }
    if (error)
    {
        error->clear();
    }
    return true;
}

bool RuntimeEngine::stop(QString *error)
{
    if (!m_running)
    {
        if (m_runtimeService && m_runtimeService->status() != v1::RUNTIME_STATUS_STOPPED)
        {
            return m_runtimeService->stop(error);
        }
        if (error)
        {
            error->clear();
        }
        return true;
    }
    m_running = false;
    if (m_scheduler)
    {
        m_scheduler->stop();
        m_scheduler.reset();
    }
    if (m_persistence)
    {
        for (auto it = m_actors.cbegin(); it != m_actors.cend(); ++it)
        {
            m_persistence->saveComponentState(it.key(), it->componentType,
                                              m_stateStore.value(it.key()), 1);
        }
    }
    m_readyActors.clear();
    for (auto it = m_actors.begin(); it != m_actors.end(); ++it)
    {
        it.value().mailbox.clear();
        it.value().queuedForScheduling = false;
        it.value().status = ActorStatus::Stopped;
    }
    return m_runtimeService->stop(error);
}

bool RuntimeEngine::publish(const RuntimeEvent &event, RuntimeFailure *failure)
{
    if (!m_running)
    {
        setFailure(failure, QStringLiteral("RUNTIME_NOT_RUNNING"),
                   QStringLiteral("Runtime is not running."), event, event.targetComponentId);
        recordRejection(event, event.targetComponentId, QString(), QStringLiteral("RUNTIME_NOT_RUNNING"), 0);
        return false;
    }
    if (event.eventId.isEmpty() || event.targetComponentId.isEmpty())
    {
        setFailure(failure, QStringLiteral("INVALID_EVENT"),
                   QStringLiteral("Event ID and target are required."), event, event.targetComponentId);
        recordRejection(event, event.targetComponentId, QString(), QStringLiteral("INVALID_EVENT"), 0);
        return false;
    }
    if (!event.idempotencyKey.isEmpty())
    {
        const QByteArray currentFingerprint = fingerprint(event);
        const auto existing = m_idempotency.constFind(event.idempotencyKey);
        if (existing != m_idempotency.cend())
        {
            if (existing->requestFingerprint != currentFingerprint)
            {
                setFailure(failure, QStringLiteral("IDEMPOTENCY_CONFLICT"),
                           QStringLiteral("Idempotency key has a different request fingerprint."),
                           event, event.targetComponentId);
                recordRejection(event, event.targetComponentId, QString(),
                                QStringLiteral("IDEMPOTENCY_CONFLICT"), 0);
                return false;
            }
            if (!existing->completed)
            {
                setFailure(failure, QStringLiteral("IDEMPOTENCY_IN_FLIGHT"),
                           QStringLiteral("Idempotency key is already being processed."),
                           event, event.targetComponentId);
                recordRejection(event, event.targetComponentId, QString(),
                                QStringLiteral("IDEMPOTENCY_IN_FLIGHT"), 0);
                return false;
            }
            if (!existing->succeeded && failure)
            {
                *failure = existing->failure;
            }
            return existing->succeeded;
        }
        m_idempotency.insert(event.idempotencyKey, {currentFingerprint, false, false, {}});
    }

    ++m_dispatchedCount;
    const bool accepted = enqueueToActor(event, event.targetComponentId, QString(), failure);
    if (accepted && m_observationPublisher)
        m_observationPublisher(event);
    if (accepted && m_persistence)
    {
        QString persistenceError;
        if (!m_persistence->recordAcceptedEvent(event, fingerprint(event), &persistenceError))
        {
            setFailure(failure, QStringLiteral("PERSISTENCE_FAILURE"), persistenceError,
                       event, event.targetComponentId);
            return false;
        }
    }
    if (!accepted && !event.idempotencyKey.isEmpty())
    {
        auto it = m_idempotency.find(event.idempotencyKey);
        if (it != m_idempotency.end())
        {
            it->completed = true;
            it->succeeded = false;
            it->failure = failure ? *failure : RuntimeFailure{};
        }
    }
    return accepted;
}

bool RuntimeEngine::waitForIdle(int timeoutMs)
{
    if (!m_backgroundExecution || !m_scheduler)
        return true;
    return m_scheduler->waitForIdle(timeoutMs);
}

qsizetype RuntimeEngine::processAll()
{
    qsizetype processed = 0;
    while (!m_readyActors.isEmpty())
    {
        const QString actorId = m_readyActors.dequeue();
        auto actorIt = m_actors.find(actorId);
        if (actorIt == m_actors.end())
        {
            continue;
        }
        actorIt->queuedForScheduling = false;
        if (dispatchFromActor(actorId))
        {
            ++processed;
        }
    }
    return processed;
}

ActorStatus RuntimeEngine::actorStatus(const QString &instanceId) const
{
    const auto it = m_actors.constFind(instanceId);
    return it == m_actors.cend() ? ActorStatus::Stopped : it->status;
}

qsizetype RuntimeEngine::mailboxDepth(const QString &instanceId) const
{
    const auto it = m_actors.constFind(instanceId);
    return it == m_actors.cend() ? 0 : it->mailbox.size();
}

bool RuntimeEngine::recover(QString *error)
{
    if (!m_persistence || !m_persistence->isOpen())
    {
        if (error) *error = QStringLiteral("Persistence is not open.");
        return false;
    }

    m_idempotency.clear();
    const auto states = m_persistence->loadComponentStates(error);
    if (error && !error->isEmpty()) return false;
    for (auto it = states.cbegin(); it != states.cend(); ++it)
    {
        if (m_actors.contains(it.key())) m_stateStore.setValue(it.key(), it.value());
    }

    const auto inbox = m_persistence->loadInboxEvents(error);
    if (error && !error->isEmpty()) return false;
    for (const auto &persisted : inbox)
    {
        if (!persisted.event.idempotencyKey.isEmpty())
        {
            IdempotencyRecord record;
            record.requestFingerprint = persisted.requestFingerprint.isEmpty()
                                            ? fingerprint(persisted.event)
                                            : persisted.requestFingerprint;
            record.completed = persisted.status == QStringLiteral("completed")
                               || persisted.status == QStringLiteral("failed");
            record.succeeded = persisted.status == QStringLiteral("completed");
            record.failure = persisted.failure;
            m_idempotency.insert(persisted.event.idempotencyKey, record);
        }

        if (persisted.status == QStringLiteral("accepted")
            || persisted.status == QStringLiteral("processing"))
        {
            RuntimeFailure failure;
            if (!enqueueToActor(persisted.event, persisted.event.targetComponentId,
                                QString(), &failure))
            {
                if (error)
                    *error = QStringLiteral("Unable to restore event %1: %2")
                                 .arg(persisted.event.eventId, failure.message);
                return false;
            }
        }
    }
    return true;
}

QByteArray RuntimeEngine::componentState(const QString &instanceId) const
{
    return m_stateStore.value(instanceId);
}

ComponentStateStore &RuntimeEngine::stateStore()
{
    return m_stateStore;
}

const ComponentStateStore &RuntimeEngine::stateStore() const
{
    return m_stateStore;
}

const QList<FailureRecord> &RuntimeEngine::failureLog() const
{
    return m_failureLog;
}

const QList<RejectionRecord> &RuntimeEngine::rejections() const
{
    return m_rejections;
}

qsizetype RuntimeEngine::dispatchedCount() const
{
    return m_dispatchedCount;
}

qsizetype RuntimeEngine::completedCount() const
{
    return m_completedCount;
}

qsizetype RuntimeEngine::rejectedCount() const
{
    return m_rejectedCount;
}

bool RuntimeEngine::isRunning() const
{
    return m_running;
}

bool RuntimeEngine::enqueueToActor(const RuntimeEvent &event,
                                   const QString &targetId,
                                   const QString &routeId,
                                   RuntimeFailure *failure)
{
    auto actorIt = m_actors.find(targetId);
    if (actorIt == m_actors.end())
    {
        setFailure(failure, QStringLiteral("DELIVERY_TARGET_NOT_FOUND"),
                   QStringLiteral("Target actor does not exist."), event, targetId);
        recordFailure(failure ? *failure : RuntimeFailure{}, routeId);
        recordRejection(event, targetId, routeId, QStringLiteral("DELIVERY_TARGET_NOT_FOUND"), 0);
        return false;
    }
    if (!actorIt->mailbox.enqueue(event))
    {
        setFailure(failure, QStringLiteral("MAILBOX_FULL"),
                   QStringLiteral("Target mailbox is full."), event, targetId);
        recordRejection(event, targetId, routeId, QStringLiteral("MAILBOX_FULL"),
                        actorIt->mailbox.size());
        return false;
    }
    if (!actorIt->queuedForScheduling)
    {
        actorIt->queuedForScheduling = true;
        if (m_backgroundExecution)
            submitToScheduler(targetId);
        else
            m_readyActors.enqueue(targetId);
    }
    return true;
}

void RuntimeEngine::recordRejection(const RuntimeEvent &event,
                                    const QString &targetId,
                                    const QString &routeId,
                                    const QString &reasonCode,
                                    qsizetype depth)
{
    const RejectionRecord record{event.eventId, event.idempotencyKey, targetId, routeId, reasonCode, depth};
    m_rejections.append(record);
    if (m_persistence)
    {
        m_persistence->recordRejection(record);
        m_persistence->recordLog(QStringLiteral("warning"), reasonCode,
                                 QStringLiteral("Runtime event rejected."));
    }
    ++m_rejectedCount;
    if (m_rejectionPublisher)
        m_rejectionPublisher(record);
}

void RuntimeEngine::recordFailure(const RuntimeFailure &failure, const QString &routeId)
{
    m_failureLog.append({failure, failure.code, routeId});
}

bool RuntimeEngine::dispatchFromActor(const QString &instanceId)
{
    auto actorIt = m_actors.find(instanceId);
    if (actorIt == m_actors.end())
    {
        return false;
    }
    const QString stateKey = actorIt->qualifiedPath.startsWith(QStringLiteral("root/"))
        ? actorIt->qualifiedPath.mid(5) : actorIt->qualifiedPath;
    RuntimeEvent event;
    if (!actorIt->mailbox.dequeue(&event))
    {
        actorIt->status = ActorStatus::Idle;
        return false;
    }
    actorIt->status = ActorStatus::Busy;
    if (m_persistence)
    {
        QString persistenceError;
        if (!m_persistence->markEventProcessing(event.eventId, &persistenceError))
        {
            actorIt->status = ActorStatus::Failed;
            recordFailure({QStringLiteral("PERSISTENCE_FAILURE"), persistenceError,
                           event.eventId, instanceId}, QString());
            return false;
        }
    }
    QByteArray state = m_stateStore.value(stateKey);
    RuntimeContext context(actorIt->qualifiedPath, actorIt->componentType, state, actorIt->properties);
    RuntimeHandlerResult handlerResult;
    ++m_dispatchedCount;
    if (actorIt->handler->providedOutputKeys().isEmpty())
    {
        RuntimeEvent output;
        RuntimeFailure failure;
        if (!actorIt->handler->process(event, state, &output, &failure))
            handlerResult = {false, failure, {}};
        else
            handlerResult = {true, {}, output.eventId.isEmpty() ? QList<RuntimeEvent>{} : QList<RuntimeEvent>{output}};
        context.setState(state);
    }
    else
    {
        handlerResult = invokeHandler(*actorIt->handler, event, context);
    }
    RuntimeFailure failure = handlerResult.failure;
    if (!handlerResult.succeeded)
    {
        actorIt->status = ActorStatus::Failed;
        if (failure.code.isEmpty())
        {
            failure.code = QStringLiteral("HANDLER_FAILURE");
        }
        if (failure.eventId.isEmpty())
        {
            failure.eventId = event.eventId;
        }
        if (failure.componentId.isEmpty())
        {
            failure.componentId = instanceId;
        }
        recordFailure(failure, QString());
        if (m_persistence)
        {
            m_persistence->recordEventCompletion(event.eventId, false, failure);
        }
        if (!event.idempotencyKey.isEmpty())
        {
            auto idempotencyIt = m_idempotency.find(event.idempotencyKey);
            if (idempotencyIt != m_idempotency.end())
            {
                idempotencyIt->completed = true;
                idempotencyIt->succeeded = false;
                idempotencyIt->failure = failure;
            }
        }
        return true;
    }
    state = context.state();
    m_stateStore.setValue(stateKey, state);

    if (m_persistence)
    {
        QString persistenceError;
        if (!m_persistence->saveEventResult(event.eventId, QString(), instanceId,
                                            actorIt->componentType, state, 1, true,
                                            {}, &persistenceError))
        {
            RuntimeFailure persistenceFailure{QStringLiteral("PERSISTENCE_FAILURE"),
                                               persistenceError, event.eventId, instanceId};
            recordFailure(persistenceFailure, QString());
            actorIt->status = ActorStatus::Failed;
            return false;
        }
    }

    const auto &graph = m_deploymentManager->activeGraph();
    const auto &executionPlan = m_deploymentManager->activePlan();
    const auto routes = executionPlan.routes;
    QHash<QString, QString> flattenedToActor;
    for (const auto &component : graph.components()) {
        const QString id = QString::fromStdString(component.instance_id());
        flattenedToActor.insert(QStringLiteral("root/") + id, id);
    }
    for (const auto &definition : graph.graph_definitions()) {
        const QString scope = QString::fromStdString(definition.graph_id()) + QLatin1Char('@')
                              + QString::fromStdString(definition.graph_version());
        for (const auto &component : definition.components()) {
            const QString path = scope + QLatin1Char('/') + QString::fromStdString(component.instance_id());
            flattenedToActor.insert(path, QStringLiteral("root/") + path);
        }
    }
    const QStringList outputKeys = actorIt->handler->providedOutputKeys();
    QSet<QString> emittedKeys;
    for (const RuntimeEvent &output : handlerResult.outputs)
    {
        if (!output.outputKey.isEmpty())
        {
            if (!outputKeys.contains(output.outputKey) || emittedKeys.contains(output.outputKey))
            {
                RuntimeFailure routeFailure;
                setFailure(&routeFailure, QStringLiteral("OUTPUT_KEY_INVALID"),
                           QStringLiteral("Handler emitted an undeclared or duplicate output key."), output,
                           instanceId);
                recordFailure(routeFailure, QString());
                continue;
            }
            emittedKeys.insert(output.outputKey);
        }
        for (const auto &route : routes)
        {
            if (route.sourceLeafPath != actorIt->qualifiedPath || !route.enabled)
                continue;
            if (route.messageType != output.messageType)
            {
                RuntimeFailure routeFailure;
                setFailure(&routeFailure, QStringLiteral("DELIVERY_MESSAGE_TYPE_MISMATCH"),
                           QStringLiteral("Event message type does not match route."), output,
                           route.targetLeafPath);
                recordFailure(routeFailure, route.routeId);
                continue;
            }
            if (!route.outputKey.isEmpty() && route.outputKey != output.outputKey)
                continue;
            RuntimeFailure deliveryFailure;
            const QString targetActor = flattenedToActor.value(route.targetLeafPath);
            RuntimeEvent routed = output;
            routed.targetComponentId = targetActor;
            enqueueToActor(routed, targetActor, route.routeId, &deliveryFailure);
        }
    }
    actorIt->status = actorIt->mailbox.empty() ? ActorStatus::Idle : ActorStatus::Busy;
    if (!actorIt->mailbox.empty() && !actorIt->queuedForScheduling)
    {
        actorIt->queuedForScheduling = true;
        m_readyActors.enqueue(instanceId);
    }
    ++m_completedCount;
    if (m_persistence)
    {
        m_persistence->recordLog(QStringLiteral("info"), QStringLiteral("EVENT_PROCESSED"),
                                 QStringLiteral("Runtime event processed by component %1.").arg(instanceId));
    }
    if (!event.idempotencyKey.isEmpty())
    {
        auto idempotencyIt = m_idempotency.find(event.idempotencyKey);
        if (idempotencyIt != m_idempotency.end())
        {
            idempotencyIt->completed = true;
            idempotencyIt->succeeded = true;
        }
    }
    return true;
}

QByteArray RuntimeEngine::fingerprint(const RuntimeEvent &event) const
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream << event.eventId << event.messageType << event.sourceComponentId
           << event.targetComponentId << event.payload;
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
}

bool RuntimeEngine::resolveActors(QString *error)
{
    m_actors.clear();
    m_readyActors.clear();
    m_stateStore.clear();
    const auto &graph = m_deploymentManager->activeGraph();
    const auto flattened = m_deploymentManager->activePlan();
    QHash<QString, const cme::runtime::v1::ComponentInstance *> components;
    QHash<QString, QString> flattenedToActor;
    for (const auto &component : graph.components()) {
        const QString id = QString::fromStdString(component.instance_id());
        components.insert(QStringLiteral("root/") + id, &component);
        flattenedToActor.insert(QStringLiteral("root/") + id, id);
    }
    for (const auto &definition : graph.graph_definitions()) {
        const QString scope = QString::fromStdString(definition.graph_id()) + QLatin1Char('@')
                              + QString::fromStdString(definition.graph_version());
        for (const auto &component : definition.components()) {
            const QString componentPath = scope + QLatin1Char('/') + QString::fromStdString(component.instance_id());
            components.insert(componentPath, &component);
            flattenedToActor.insert(componentPath, componentPath);
        }
    }
    for (const auto &leaf : flattened.leaves)
    {
        const QString instanceId = leaf.qualifiedPath.startsWith(QStringLiteral("root/"))
            ? leaf.qualifiedPath.mid(5) : leaf.qualifiedPath.mid(leaf.qualifiedPath.lastIndexOf(QLatin1Char('/')) + 1);
        m_stateStore.setValue(instanceId, QByteArray{});
        const auto componentId = leaf.qualifiedPath.section(QLatin1Char('/'), -1);
        const auto component = components.value(
            leaf.graphScope + QLatin1Char('/') + componentId,
            components.value(leaf.qualifiedPath, nullptr));
        if (!component) {
            if (error) *error = QStringLiteral("Flattened component not found: %1").arg(leaf.qualifiedPath);
            m_actors.clear();
            return false;
        }
        const QString componentType = leaf.componentType;
        auto handler = m_handlerRegistry->create(componentType);
        if (!handler)
        {
            if (error)
                *error = QStringLiteral("Handler not found for component type: %1").arg(componentType);
            m_actors.clear();
            return false;
        }
        QHash<QString, QString> properties;
        for (const auto &entry : component->properties())
            properties.insert(QString::fromStdString(entry.first), QString::fromStdString(entry.second));
        Actor actor;
        actor.componentType = componentType;
        actor.qualifiedPath = leaf.qualifiedPath;
        actor.properties = properties;
        actor.mailbox = Mailbox(m_mailboxCapacity);
        actor.handler = std::shared_ptr<RuntimeHandler>(std::move(handler));
        actor.status = ActorStatus::Idle;
        actor.queuedForScheduling = false;
        flattenedToActor.insert(leaf.qualifiedPath, instanceId);
        m_actors.insert(instanceId, std::move(actor));
        const QString routedPath = leaf.qualifiedPath.startsWith(QStringLiteral("root/"))
            ? leaf.qualifiedPath.mid(5) : leaf.qualifiedPath;
        if (routedPath != instanceId)
            m_actors.insert(routedPath, m_actors.value(instanceId));
    }
    return true;
}

} // namespace cme::runtime

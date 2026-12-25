#include "GraphEditorController.h"

#include <QUuid>
#include <QSet>
#include <QPointF>
#include <QtMath>

#include "adapters/PolicyAdapter.h"
#include "commands/GraphCommands.h"
#include "InvariantChecker.h"

namespace {

QString sanitizeTokenKeySegment(const QString &segment)
{
    QString out;
    out.reserve(segment.size());
    for (const QChar ch : segment) {
        if (ch.isLetterOrNumber() || ch == QLatin1Char('_')
            || ch == QLatin1Char('-') || ch == QLatin1Char('.')) {
            out.append(ch);
        } else {
            out.append(QLatin1Char('_'));
        }
    }
    return out;
}

} // namespace

GraphEditorController::GraphEditorController(QObject *parent)
    : QObject(parent)
{}

// ---------------------------------------------------------------------------
// Property accessors
// ---------------------------------------------------------------------------

GraphModel *GraphEditorController::graph() const        { return m_graph; }
UndoStack  *GraphEditorController::undoStack() const    { return m_undoStack; }
TypeRegistry *GraphEditorController::typeRegistry() const { return m_typeRegistry; }

void GraphEditorController::setGraph(GraphModel *graph)
{
    if (m_graph == graph)
        return;
    m_graph = graph;
    emit graphChanged();
}

void GraphEditorController::setUndoStack(UndoStack *undoStack)
{
    if (m_undoStack == undoStack)
        return;
    m_undoStack = undoStack;
    emit undoStackChanged();
}

void GraphEditorController::setTypeRegistry(TypeRegistry *registry)
{
    if (m_typeRegistry == registry)
        return;
    m_typeRegistry = registry;
    emit typeRegistryChanged();
}

InvariantChecker *GraphEditorController::invariantChecker() const { return m_invariantChecker; }
bool              GraphEditorController::strictMode()        const { return m_strictMode; }

void GraphEditorController::setInvariantChecker(InvariantChecker *checker)
{
    if (m_invariantChecker == checker)
        return;
    m_invariantChecker = checker;
    emit invariantCheckerChanged();
}

void GraphEditorController::setStrictMode(bool strict)
{
    if (m_strictMode == strict)
        return;
    m_strictMode = strict;
    emit strictModeChanged();
}

// ---------------------------------------------------------------------------
// Strict-mode invariant helpers
// ---------------------------------------------------------------------------

// Runs pre-mutation invariant check when strictMode is on.
// Returns true (pass through) or false (mutation blocked).
// Emits mutationBlocked on failure.
bool GraphEditorController::preCheckInvariants(const QString &operationType, QString *error)
{
    if (!m_strictMode || !m_invariantChecker || !m_graph)
        return true;

    QString violation;
    if (!m_invariantChecker->checkAll(m_graph, &violation)) {
        const QString msg =
            QStringLiteral("Pre-mutation invariant violation [%1]: %2")
                .arg(operationType, violation);
        if (error)
            *error = msg;
        emit mutationBlocked(operationType, msg);
        return false;
    }
    return true;
}

// Runs post-mutation invariant check when strictMode is on.
// On failure: rolls back the last-pushed command, emits signals, returns false.
bool GraphEditorController::postCheckAndRollback(const QString &operationType, QString *error)
{
    if (!m_strictMode || !m_invariantChecker || !m_graph)
        return true;

    QString violation;
    if (!m_invariantChecker->checkAll(m_graph, &violation)) {
        if (m_undoStack && m_undoStack->canUndo())
            m_undoStack->undo();
        if (m_undoStack)
            m_undoStack->discardRedoHistory();

        if (error)
            *error = violation;
        emit invariantViolationRolledBack(operationType, violation);
        emit mutationBlocked(operationType, violation);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

GraphEditorController::ComponentDefaults
GraphEditorController::resolveComponentDefaults(const QString &typeId) const
{
    ComponentDefaults d; // built-in fallback values

    if (!m_typeRegistry || typeId.isEmpty() || !m_typeRegistry->hasComponentType(typeId))
        return d;

    const QVariantMap desc = m_typeRegistry->componentTypeDescriptor(typeId);
    if (desc.contains(QStringLiteral("defaultWidth")))
        d.width  = desc.value(QStringLiteral("defaultWidth")).toReal();
    if (desc.contains(QStringLiteral("defaultHeight")))
        d.height = desc.value(QStringLiteral("defaultHeight")).toReal();
    if (desc.contains(QStringLiteral("defaultColor")))
        d.color  = desc.value(QStringLiteral("defaultColor")).toString();
    if (desc.contains(QStringLiteral("shape")))
        d.shape  = desc.value(QStringLiteral("shape")).toString();

    return d;
}

QVariantMap GraphEditorController::buildConnectionPolicyContext(const QString &sourceId,
                                                                const QString &targetId) const
{
    int sourceOutgoingCount = 0;
    int sourceIncomingCount = 0;
    int targetOutgoingCount = 0;
    int targetIncomingCount = 0;

    if (m_graph) {
        const QList<ConnectionModel *> connections = m_graph->connectionList();
        for (const ConnectionModel *connection : connections) {
            if (!connection)
                continue;

            const QString existingSourceId = connection->sourceId();
            const QString existingTargetId = connection->targetId();

            if (existingSourceId == sourceId)
                ++sourceOutgoingCount;
            if (existingTargetId == sourceId)
                ++sourceIncomingCount;
            if (existingSourceId == targetId)
                ++targetOutgoingCount;
            if (existingTargetId == targetId)
                ++targetIncomingCount;
        }
    }

    QVariantMap context;
    context.insert(QStringLiteral("sourceComponentId"), sourceId);
    context.insert(QStringLiteral("targetComponentId"), targetId);
    context.insert(QStringLiteral("sourceOutgoingCount"), sourceOutgoingCount);
    context.insert(QStringLiteral("sourceIncomingCount"), sourceIncomingCount);
    context.insert(QStringLiteral("targetOutgoingCount"), targetOutgoingCount);
    context.insert(QStringLiteral("targetIncomingCount"), targetIncomingCount);
    context.insert(QStringLiteral("graphConnectionCount"),
                   m_graph ? m_graph->connectionCount() : 0);
    return context;
}

// ── Phase 4: Typed connection policy context building ────────────────────
// Builds a typed ConnectionPolicyContext proto message with component IDs,
// type IDs, port information, and connection statistics.
cme::ConnectionPolicyContext GraphEditorController::buildTypedConnectionPolicyContext(
    const QString &sourceId,
    const QString &targetId,
    const QString &sourceTypeId,
    const QString &targetTypeId,
    const QString &sourcePort,
    const QString &targetPort) const
{
    cme::ConnectionPolicyContext context;

    // Set component identifiers
    context.set_source_component_id(sourceId.toStdString());
    context.set_target_component_id(targetId.toStdString());
    context.set_source_type_id(sourceTypeId.toStdString());
    context.set_target_type_id(targetTypeId.toStdString());

    // Set port/side information
    context.set_source_port(sourcePort.toStdString());
    context.set_target_port(targetPort.toStdString());

    // Count connections for cardinality checks
    int sourceOutgoingCount = 0;
    int sourceIncomingCount = 0;
    int targetOutgoingCount = 0;
    int targetIncomingCount = 0;

    if (m_graph) {
        const QList<ConnectionModel *> connections = m_graph->connectionList();
        for (const ConnectionModel *connection : connections) {
            if (!connection)
                continue;

            const QString existingSourceId = connection->sourceId();
            const QString existingTargetId = connection->targetId();

            if (existingSourceId == sourceId)
                ++sourceOutgoingCount;
            if (existingTargetId == sourceId)
                ++sourceIncomingCount;
            if (existingSourceId == targetId)
                ++targetOutgoingCount;
            if (existingTargetId == targetId)
                ++targetIncomingCount;
        }
    }

    // Set connection statistics
    context.set_source_outgoing_count(sourceOutgoingCount);
    context.set_source_incoming_count(sourceIncomingCount);
    context.set_target_outgoing_count(targetOutgoingCount);
    context.set_target_incoming_count(targetIncomingCount);
    context.set_graph_connection_count(m_graph ? m_graph->connectionCount() : 0);

    return context;
}

QString GraphEditorController::resolveConnectionTokenKey(const QString &sourceId,
                                                         const QString &targetId,
                                                         const QString &fallbackTokenKey) const
{
    const QString fallback = fallbackTokenKey.trimmed();
    const QString sourceSegment = sanitizeTokenKeySegment(sourceId.trimmed());
    const QString targetSegment = sanitizeTokenKeySegment(targetId.trimmed());

    QString base = QStringLiteral("tok.%1.%2").arg(sourceSegment, targetSegment);
    if (base.trimmed().isEmpty())
        base = fallback;
    if (base.trimmed().isEmpty())
        return {};

    QSet<QString> used;
    if (m_graph) {
        const QList<ConnectionModel *> connections = m_graph->connectionList();
        for (const ConnectionModel *connection : connections) {
            if (!connection)
                continue;
            const QString tokenKey = connection->tokenKey().trimmed();
            if (!tokenKey.isEmpty())
                used.insert(tokenKey);
        }
    }

    if (!used.contains(base))
        return base;

    for (int suffix = 2; suffix < 1000000; ++suffix) {
        const QString candidate = QStringLiteral("%1_%2").arg(base).arg(suffix);
        if (!used.contains(candidate))
            return candidate;
    }

    return fallback;
}

// ---------------------------------------------------------------------------
// createComponent
// ---------------------------------------------------------------------------

bool GraphEditorController::appendGraph(const GraphModel *source, const QString &instancePrefix)
{
    if (!m_graph || !m_undoStack || !source || source == m_graph)
        return false;
    if (!preCheckInvariants(QStringLiteral("appendGraph"), nullptr))
        return false;
    GraphModel candidate;
    candidate.replaceStateFrom(*m_graph);
    if (!candidate.appendStateFrom(*source, instancePrefix))
        return false;
    m_undoStack->pushReplaceGraphState(m_graph, &candidate);
    return postCheckAndRollback(QStringLiteral("appendGraph"), nullptr);
}

QString GraphEditorController::createComponent(const QString &typeId, qreal x, qreal y)
{
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return createComponentWithId(id, typeId, x, y);
}

QString GraphEditorController::createComponentWithId(const QString &id,
                                                     const QString &typeId,
                                                     qreal x,
                                                     qreal y)
{
    if (!m_graph || !m_undoStack || id.isEmpty())
        return {};

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("createComponentWithId"), &err))
            return {};
    }

    const ComponentDefaults d = resolveComponentDefaults(typeId);

    auto *component = new ComponentModel(id, typeId.isEmpty()
                                             ? QStringLiteral("New Component")
                                             : typeId,
                                         x, y, d.color, typeId);
    component->setWidth(d.width);
    component->setHeight(d.height);
    component->setShape(d.shape);

    // Runtime catalog descriptors are authoritative when available. Legacy
    // provider defaults remain supported for descriptors without an identity/version.
    if (m_typeRegistry && m_typeRegistry->hasComponentType(typeId)) {
        const QVariantMap descriptor = m_typeRegistry->componentTypeDescriptor(typeId);
        if (!component->applyRuntimeDescriptor(descriptor)) {
            const QVariantMap extras = m_typeRegistry->defaultComponentProperties(typeId);
            for (auto it = extras.constBegin(); it != extras.constEnd(); ++it)
                component->setProperty(it.key().toUtf8().constData(), it.value());
        }
    }

    m_undoStack->pushAddComponent(m_graph, component);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("createComponentWithId"), &err))
            return {};
    }

    emit componentCreated(id, typeId);
    return id;
}

QString GraphEditorController::createPaletteComponent(const QString &typeId,
                                                      const QString &title,
                                                      const QString &icon,
                                                      const QString &color,
                                                      qreal x,
                                                      qreal y,
                                                      qreal width,
                                                      qreal height)
{
    if (!m_graph || !m_undoStack)
        return {};

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("createPaletteComponent"), &err))
            return {};
    }

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const ComponentDefaults d = resolveComponentDefaults(typeId);

    auto *component = new ComponentModel(id,
                                         title.isEmpty() ? (typeId.isEmpty() ? QStringLiteral("Component") : typeId)
                                                         : title,
                                         x,
                                         y,
                                         color.isEmpty() ? d.color : color,
                                         typeId,
                                         m_graph);
    component->setIcon(icon.isEmpty() ? QStringLiteral("cube") : icon);
    component->setWidth(width > 0.0 ? width : d.width);
    component->setHeight(height > 0.0 ? height : d.height);
    component->setShape(d.shape);

    if (m_typeRegistry && m_typeRegistry->hasComponentType(typeId)) {
        const QVariantMap descriptor = m_typeRegistry->componentTypeDescriptor(typeId);
        if (!component->applyRuntimeDescriptor(descriptor)) {
            const QVariantMap extras = m_typeRegistry->defaultComponentProperties(typeId);
            for (auto it = extras.constBegin(); it != extras.constEnd(); ++it)
                component->setProperty(it.key().toUtf8().constData(), it.value());
        }
    }

    m_undoStack->pushAddComponent(m_graph, component);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("createPaletteComponent"), &err))
            return {};
    }

    emit componentCreated(id, typeId);
    return id;
}

QString GraphEditorController::duplicateComponent(const QString &sourceId,
                                                  qreal offsetX,
                                                  qreal offsetY)
{
    if (!m_graph || !m_undoStack || sourceId.isEmpty())
        return {};

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("duplicateComponent"), &err))
            return {};
    }

    ComponentModel *source = m_graph->componentById(sourceId);
    if (!source)
        return {};

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto *copy = new ComponentModel(id,
                                    source->title() + QStringLiteral(" Copy"),
                                    source->x() + offsetX,
                                    source->y() + offsetY,
                                    source->color(),
                                    source->type(),
                                    m_graph);
    copy->setContent(source->content());
    copy->setIcon(source->icon());
    copy->setWidth(source->width());
    copy->setHeight(source->height());
    copy->setShape(source->shape());

    m_undoStack->pushAddComponent(m_graph, copy);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("duplicateComponent"), &err))
            return {};
    }

    emit componentCreated(id, copy->type());
    return id;
}

// ---------------------------------------------------------------------------
// connectComponents
// ---------------------------------------------------------------------------

QString GraphEditorController::connectComponents(const QString &sourceId,
                                                 const QString &targetId)
{
    if (!m_graph || !m_undoStack)
        return {};

    ComponentModel *src = m_graph->componentById(sourceId);
    ComponentModel *tgt = m_graph->componentById(targetId);
    if (!src || !tgt)
        return {};

    const QString srcType = src->type();
    const QString tgtType = tgt->type();

    // ── Build typed context for connection policy providers ───────────────
    cme::ConnectionPolicyContext typedContext = buildTypedConnectionPolicyContext(
        sourceId, targetId, srcType, tgtType);

    // Connection-policy gate
    if (m_typeRegistry) {
        QString reason;
        if (!m_typeRegistry->canConnect(typedContext, &reason)) {
            m_lastRejectionReason = reason;
            emit connectionRejected(sourceId, targetId, reason);
            return {};
        }
    }

    m_lastRejectionReason.clear();

    // Normalize properties through policy providers
    QVariantMap props;
    if (m_typeRegistry)
        props = m_typeRegistry->normalizeConnectionProperties(typedContext);

    const QString connId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString label  = props.value(QStringLiteral("label")).toString();

    auto *connection = new ConnectionModel(connId, sourceId, targetId, label);
    QString tokenKey = resolveConnectionTokenKey(sourceId, targetId, connId);
    if (tokenKey.isEmpty())
        tokenKey = connId;
    connection->setTokenKey(tokenKey);

    m_undoStack->pushAddConnection(m_graph, connection);
    emit connectionCreated(connId, sourceId, targetId);
    return connId;
}

QString GraphEditorController::connectComponentsFromDrag(const QString &sourceId,
                                                         const QString &targetId,
                                                         int sourceSide,
                                                         int targetSide,
                                                         const QString &preferredConnectionId,
                                                         const QString &fallbackLabel)
{
    if (!m_graph || !m_undoStack)
        return {};
    if (sourceId.isEmpty() || targetId.isEmpty() || sourceId == targetId)
        return {};

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("connectComponentsFromDrag"), &err))
            return {};
    }

    ComponentModel *src = m_graph->componentById(sourceId);
    ComponentModel *tgt = m_graph->componentById(targetId);
    if (!src || !tgt)
        return {};

    const QString srcType = src->type();
    const QString tgtType = tgt->type();

    // ── Phase 4: Build typed context with port information ────────────────
    const QString srcPort = sourceSide >= 0 ? QString::number(sourceSide) : QString();
    const QString tgtPort = targetSide >= 0 ? QString::number(targetSide) : QString();
    cme::ConnectionPolicyContext typedContext = buildTypedConnectionPolicyContext(
        sourceId, targetId, srcType, tgtType, srcPort, tgtPort);

    if (m_typeRegistry) {
        QString reason;
        if (!m_typeRegistry->canConnect(typedContext, &reason)) {
            m_lastRejectionReason = reason;
            emit connectionRejected(sourceId, targetId, reason);
            return {};
        }
    }

    m_lastRejectionReason.clear();

    QString connId = preferredConnectionId;
    if (connId.isEmpty())
        connId = QStringLiteral("conn_%1_%2").arg(sourceId, targetId);

    if (m_graph->connectionById(connId))
        return {};

    QVariantMap props;
    if (m_typeRegistry)
        props = m_typeRegistry->normalizeConnectionProperties(typedContext);

    const QString label = props.value(QStringLiteral("label")).toString().isEmpty()
        ? fallbackLabel
        : props.value(QStringLiteral("label")).toString();

    auto normalizeSide = [](int sideValue) {
        switch (sideValue) {
        case ConnectionModel::SideAuto:
        case ConnectionModel::SideTop:
        case ConnectionModel::SideRight:
        case ConnectionModel::SideBottom:
        case ConnectionModel::SideLeft:
            return static_cast<ConnectionModel::Side>(sideValue);
        default:
            return ConnectionModel::SideAuto;
        }
    };

    auto *connection = new ConnectionModel(connId, sourceId, targetId, label, m_graph);
    connection->setSourceSide(normalizeSide(sourceSide));
    connection->setTargetSide(normalizeSide(targetSide));
    QString tokenKey = resolveConnectionTokenKey(sourceId, targetId, connId);
    if (tokenKey.isEmpty())
        tokenKey = connId;
    connection->setTokenKey(tokenKey);

    m_undoStack->pushAddConnection(m_graph, connection);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("connectComponentsFromDrag"), &err))
            return {};
    }

    emit connectionCreated(connId, sourceId, targetId);
    return connId;
}

bool GraphEditorController::previewMoveBatch(const QVariantList &moves)
{
    if (!m_graph || moves.isEmpty())
        return false;
    QList<ComponentModel *> components;
    QList<QPointF> positions;
    for (const QVariant &value : moves) {
        const QVariantMap move = value.toMap();
        auto *component = m_graph->componentById(move.value(QStringLiteral("id")).toString());
        bool validX = false;
        bool validY = false;
        const qreal x = move.value(QStringLiteral("newX")).toReal(&validX);
        const qreal y = move.value(QStringLiteral("newY")).toReal(&validY);
        if (!component || !validX || !validY || !qIsFinite(x) || !qIsFinite(y))
            return false;
        components.append(component);
        positions.append(QPointF(x, y));
    }
    m_graph->beginBatchUpdate();
    for (int i = 0; i < moves.size(); ++i) {
        components.at(i)->setX(positions.at(i).x());
        components.at(i)->setY(positions.at(i).y());
    }
    m_graph->endBatchUpdate();
    return true;
}

bool GraphEditorController::previewResize(const QString &componentId, qreal x, qreal y,
                                          qreal width, qreal height)
{
    auto *component = m_graph ? m_graph->componentById(componentId) : nullptr;
    if (!component || !qIsFinite(x) || !qIsFinite(y) || !qIsFinite(width) || !qIsFinite(height)
        || width < 1.0 || height < 1.0)
        return false;
    component->setX(x);
    component->setY(y);
    component->setWidth(width);
    component->setHeight(height);
    return true;
}

bool GraphEditorController::commitMoveBatch(const QVariantList &moves)
{
    if (!m_graph || !m_undoStack || moves.isEmpty())
        return false;

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("commitMoveBatch"), &err))
            return false;
    }

    const int before = m_undoStack->count();
    m_undoStack->pushMoveComponents(m_graph, moves);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("commitMoveBatch"), &err))
            return false;
    }

    return m_undoStack->count() > before;
}

bool GraphEditorController::commitResize(const QString &componentId,
                                         qreal oldX,
                                         qreal oldY,
                                         qreal oldWidth,
                                         qreal oldHeight,
                                         qreal newX,
                                         qreal newY,
                                         qreal newWidth,
                                         qreal newHeight)
{
    if (!m_undoStack || componentId.isEmpty())
        return false;

    ComponentModel *component = m_graph ? m_graph->componentById(componentId) : nullptr;
    if (!component)
        return false;

    {
        QString err;
        if (!preCheckInvariants(QStringLiteral("commitResize"), &err))
            return false;
    }

    const int before = m_undoStack->count();
    m_undoStack->pushSetComponentGeometry(component,
                                          oldX,
                                          oldY,
                                          oldWidth,
                                          oldHeight,
                                          newX,
                                          newY,
                                          newWidth,
                                          newHeight);

    {
        QString err;
        if (!postCheckAndRollback(QStringLiteral("commitResize"), &err))
            return false;
    }

    return m_undoStack->count() > before;
}

QString GraphEditorController::lastConnectionRejectionReason() const
{
    return m_lastRejectionReason;
}

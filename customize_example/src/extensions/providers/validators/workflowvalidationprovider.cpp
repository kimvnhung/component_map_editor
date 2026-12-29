#include "workflowvalidationprovider.h"

#include <QSet>

namespace {

QVariantMap makeIssue(const QString &code,
                      const QString &severity,
                      const QString &message,
                      const QString &entityType,
                      const QString &entityId)
{
    return QVariantMap{
        { QStringLiteral("code"), code },
        { QStringLiteral("severity"), severity },
        { QStringLiteral("message"), message },
        { QStringLiteral("entityType"), entityType },
        { QStringLiteral("entityId"), entityId }
    };
}

} // namespace

QString WorkflowValidationProvider::providerId() const
{
    return QStringLiteral("customize.workflow.validation.structure");
}

bool WorkflowValidationProvider::validateGraph(const cme::GraphSnapshot &graphSnapshot,
                                               cme::GraphValidationResult *outResult,
                                               QString *error) const
{
    if (!outResult) {
        if (error)
            *error = QStringLiteral("outResult pointer is null");
        return false;
    }

    outResult->Clear();

    const QVariantMap snapshotMap = cme::adapter::graphSnapshotForValidationToVariantMap(graphSnapshot);
    const QVariantList components = snapshotMap.value(QStringLiteral("components")).toList();
    QVariantList issues;

    QSet<QString> componentIds;
    int startCount = 0;
    int stopCount  = 0;
    bool hasPipeline = false;
    QSet<QString> orderTypes;
    for (const QVariant &v : components) {
        const QVariantMap component = v.toMap();
        const QString type = component.value(QStringLiteral("type")).toString();
        if (type.startsWith(QStringLiteral("order/")))
            orderTypes.insert(type);
    }
    const bool hasOrderWorkflow = !orderTypes.isEmpty();

    for (const QVariant &v : components) {
        const QVariantMap component = v.toMap();
        const QString id = component.value(QStringLiteral("id")).toString();
        const QString type = component.value(QStringLiteral("type")).toString();
        if (id.isEmpty()) {
            issues.append(makeIssue(QStringLiteral("W005"),
                                    QStringLiteral("error"),
                                    QStringLiteral("Component has an empty id"),
                                    QStringLiteral("component"),
                                    QString()));
            continue;
        }

        if (componentIds.contains(id)) {
            issues.append(makeIssue(QStringLiteral("W005"),
                                    QStringLiteral("error"),
                                    QStringLiteral("Duplicate component id: %1").arg(id),
                                    QStringLiteral("component"),
                                    id));
        } else {
            componentIds.insert(id);
        }

        if (type.startsWith(QStringLiteral("pipeline/")))
            hasPipeline = true;
        if (type == QStringLiteral("start"))
            ++startCount;
        if (type == QStringLiteral("stop"))
            ++stopCount;

        if (component.value(QStringLiteral("width")).toDouble() <= 0.0) {
            issues.append(makeIssue(QStringLiteral("W005"),
                                    QStringLiteral("error"),
                                    QStringLiteral("Component '%1' has non-positive width").arg(id),
                                    QStringLiteral("component"),
                                    id));
        }
        if (component.value(QStringLiteral("height")).toDouble() <= 0.0) {
            issues.append(makeIssue(QStringLiteral("W005"),
                                    QStringLiteral("error"),
                                    QStringLiteral("Component '%1' has non-positive height").arg(id),
                                    QStringLiteral("component"),
                                    id));
        }
    }

    if (!hasPipeline && startCount != 1) {
        issues.append(makeIssue(QStringLiteral("W001"),
                                QStringLiteral("error"),
                                QStringLiteral("Graph must contain exactly one start component (found %1).").arg(startCount),
                                QStringLiteral("graph"),
                                QString()));
    }

    if (!hasPipeline && stopCount != 1) {
        issues.append(makeIssue(QStringLiteral("W002"),
                                QStringLiteral("error"),
                                QStringLiteral("Graph must contain exactly one stop component (found %1).").arg(stopCount),
                                QStringLiteral("graph"),
                                QString()));
    }

    if (hasOrderWorkflow) {
        const QVariantList connections = snapshotMap.value(QStringLiteral("connections")).toList();
        QHash<QString, QString> typeById;
        bool unresolvedOrderRoute = false;
        for (const QVariant &value : components) {
            const QVariantMap component = value.toMap();
            typeById.insert(component.value(QStringLiteral("id")).toString(),
                            component.value(QStringLiteral("type")).toString());
        }

        QSet<QString> orderEdges;
        for (const QVariant &value : connections) {
            const QVariantMap connection = value.toMap();
            const QString sourceId = connection.value(QStringLiteral("sourceId")).toString();
            const QString targetId = connection.value(QStringLiteral("targetId")).toString();
            const QString sourceType = typeById.value(sourceId);
            const QString targetType = typeById.value(targetId);
            if (sourceType.isEmpty() || targetType.isEmpty()) {
                unresolvedOrderRoute = true;
                continue;
            }
            orderEdges.insert(sourceType + QStringLiteral("->") + targetType);
        }
        const bool inventoryLoop = orderEdges.contains(QStringLiteral("order/inventory-check->order/inventory-recovery"))
            && orderEdges.contains(QStringLiteral("order/inventory-recovery->order/inventory-check"));
        const bool deliveryLoop = orderEdges.contains(QStringLiteral("order/delivery->order/delivery-retry"))
            && orderEdges.contains(QStringLiteral("order/delivery-retry->order/shipment"));
        if (unresolvedOrderRoute)
            issues.append(makeIssue(QStringLiteral("ORDER_LOOP_INVALID"), QStringLiteral("error"),
                                    QStringLiteral("Order recovery loop contains an unresolved connection endpoint."),
                                    QStringLiteral("graph"), QString()));
        if (!inventoryLoop)
            issues.append(makeIssue(QStringLiteral("ORDER_LOOP_INVALID"), QStringLiteral("error"),
                                    QStringLiteral("Inventory recovery loop requires both inventory-check → inventory-recovery and inventory-recovery → inventory-check connections."),
                                    QStringLiteral("graph"), QString()));
        if (!deliveryLoop)
            issues.append(makeIssue(QStringLiteral("ORDER_LOOP_INVALID"), QStringLiteral("error"),
                                    QStringLiteral("Delivery retry loop requires both delivery → delivery-retry and delivery-retry → shipment connections."),
                                    QStringLiteral("graph"), QString()));
    }

    bool hasErrorSeverity = false;
    for (const QVariant &issueValue : issues) {
        const QVariantMap issueMap = issueValue.toMap();
        if (issueMap.isEmpty())
            continue;

        cme::ValidationIssue issueProto;
        const cme::adapter::ConversionError conversionErr =
            cme::adapter::variantMapToValidationIssue(issueMap, issueProto);
        if (conversionErr.has_error) {
            if (error) {
                *error = QStringLiteral("Failed to convert validation issue from provider '%1': %2")
                             .arg(providerId(), conversionErr.error_message);
            }
            return false;
        }

        if (issueProto.severity() == cme::VALIDATION_SEVERITY_ERROR
            || issueProto.severity() == cme::VALIDATION_SEVERITY_UNSPECIFIED) {
            hasErrorSeverity = true;
        }

        *outResult->add_issues() = issueProto;
    }

    outResult->set_is_valid(!hasErrorSeverity);
    return true;
}
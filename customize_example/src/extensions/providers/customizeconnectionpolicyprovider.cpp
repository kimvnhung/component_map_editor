#include "customizeconnectionpolicyprovider.h"

#include "extensions/runtime/templates/ConnectionPolicyTemplateAdapter.h"
#include "extensions/runtime/templates/TemplateProtoHelpers.h"
#include "customizecomponenttypeprovider.h"
#include "provider_templates.pb.h"

namespace {

cme::templates::v1::ConnectionPolicyTemplateBundle buildTemplateBundle()
{
    cme::templates::v1::ConnectionPolicyTemplateBundle bundle;
    bundle.set_provider_id("customize.workflow.connectionPolicy");
    bundle.set_schema_version("1.0.0");
    bundle.set_default_allowed(true);
    bundle.set_default_reason("Unknown connection between types '%1' and '%2'.");
    bundle.set_normalized_type_key("type");
    bundle.set_normalized_type_value("flow");
    *bundle.mutable_transport() = cme::runtime::templates::makeConnectionTransportMetadataTemplate(
        QString(), QString(), QStringLiteral("broadcast"), QStringLiteral("preserve-per-edge"));

    *bundle.add_rules() = cme::runtime::templates::makeConnectionPolicyRuleTemplate(
        QString(),
        QString::fromLatin1(CustomizeComponentTypeProvider::TypeStart),
        false,
        QStringLiteral("Start component does not accept incoming connections."));
    *bundle.add_rules() = cme::runtime::templates::makeConnectionPolicyRuleTemplate(
        QString::fromLatin1(CustomizeComponentTypeProvider::TypeStop),
        QString(),
        false,
        QStringLiteral("Stop component does not have outgoing connections."));

    return bundle;
}

const cme::templates::v1::ConnectionPolicyTemplateBundle &templateBundle()
{
    static const cme::templates::v1::ConnectionPolicyTemplateBundle kBundle = buildTemplateBundle();
    return kBundle;
}

std::optional<cme::runtime::templates::ConnectionPolicyDecision> customizePolicyStrategy(
    const cme::ConnectionPolicyContext &context,
    const cme::runtime::templates::ConnectionPolicyDecision &baseDecision)
{
    const QString sourceTypeId = QString::fromStdString(context.source_type_id());
    const QString targetTypeId = QString::fromStdString(context.target_type_id());
    const int targetIncomingCount = context.target_incoming_count();
    const int sourceOutgoingCount = context.source_outgoing_count();
    Q_UNUSED(sourceTypeId);
    Q_UNUSED(targetTypeId);
    Q_UNUSED(targetIncomingCount);
    Q_UNUSED(sourceOutgoingCount);
    Q_UNUSED(baseDecision);

    if (sourceTypeId.startsWith(QStringLiteral("order/"))
        && targetTypeId.startsWith(QStringLiteral("order/"))) {
        const bool allowed =
            (sourceTypeId == QStringLiteral("order/intake") && targetTypeId == QStringLiteral("order/inventory-check"))
            || (sourceTypeId == QStringLiteral("order/inventory-check")
                && (targetTypeId == QStringLiteral("order/packing") || targetTypeId == QStringLiteral("order/inventory-recovery")))
            || (sourceTypeId == QStringLiteral("order/inventory-recovery") && targetTypeId == QStringLiteral("order/inventory-check"))
            || (sourceTypeId == QStringLiteral("order/packing") && targetTypeId == QStringLiteral("order/shipment"))
            || (sourceTypeId == QStringLiteral("order/shipment") && targetTypeId == QStringLiteral("order/delivery"))
            || (sourceTypeId == QStringLiteral("order/delivery")
                && (targetTypeId == QStringLiteral("order/export") || targetTypeId == QStringLiteral("order/delivery-retry")))
            || (sourceTypeId == QStringLiteral("order/delivery-retry") && targetTypeId == QStringLiteral("order/shipment"));
        if (!allowed)
            return cme::runtime::templates::ConnectionPolicyDecision{
                false, QStringLiteral("Incompatible order route: %1 → %2").arg(sourceTypeId, targetTypeId)};
        return cme::runtime::templates::ConnectionPolicyDecision{
            true, QString()};
    }

    return std::nullopt;
}

} // namespace

QString CustomizeConnectionPolicyProvider::providerId() const
{
    return cme::runtime::templates::ConnectionPolicyTemplateAdapter::providerId(templateBundle());
}

bool CustomizeConnectionPolicyProvider::canConnect(const cme::ConnectionPolicyContext &context,
                                                   QString *reason) const
{
    cme::runtime::templates::ConnectionPolicyDecision decision =
        cme::runtime::templates::ConnectionPolicyTemplateAdapter::evaluate(
            templateBundle(), context, customizePolicyStrategy);

    if (!decision.allowed && decision.reason.contains(QStringLiteral("%1")))
        decision.reason = cme::runtime::templates::formatUnknownConnectionReason(context, decision.reason);

    if (reason)
        *reason = decision.reason;
    return decision.allowed;
}

QVariantMap CustomizeConnectionPolicyProvider::normalizeConnectionProperties(
    const cme::ConnectionPolicyContext &context,
    const QVariantMap &rawProperties) const
{
    return cme::runtime::templates::ConnectionPolicyTemplateAdapter::normalizeConnectionProperties(
        templateBundle(), rawProperties, context);
}
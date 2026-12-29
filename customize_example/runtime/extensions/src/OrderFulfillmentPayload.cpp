#include "component_map_runtime/OrderFulfillmentPayload.h"

namespace cme::runtime::order_payload {
namespace {

bool fail(QString *reason, const QString &message)
{
    if (reason)
        *reason = message;
    return false;
}

} // namespace

bool validateOrder(const cme::order::v1::CustomerOrder &order, QString *reason)
{
    if (order.schema_version() != kSupportedSchemaVersion)
        return fail(reason, QStringLiteral("ORDER_INVALID: unsupported order schema version"));
    if (order.order_id().empty())
        return fail(reason, QStringLiteral("ORDER_INVALID: order identity is required"));
    if (order.items_size() == 0)
        return fail(reason, QStringLiteral("ORDER_INVALID: at least one order item is required"));
    const auto &destination = order.destination();
    if (destination.recipient().empty() || destination.street().empty()
        || destination.city().empty() || destination.postal_code().empty())
        return fail(reason, QStringLiteral("ORDER_INVALID: delivery destination is incomplete"));
    for (const auto &item : order.items()) {
        if (item.product_id().empty() || item.quantity() == 0)
            return fail(reason, QStringLiteral("ORDER_INVALID: each item needs a product identity and positive quantity"));
        if (item.reserved_quantity() > item.quantity())
            return fail(reason, QStringLiteral("ORDER_INVALID: reserved quantity exceeds requested quantity"));
    }
    return true;
}

bool validateBatch(const cme::order::v1::OrderBatch &batch, QString *reason)
{
    if (batch.schema_version() != kSupportedSchemaVersion)
        return fail(reason, QStringLiteral("ORDER_PAYLOAD_INVALID: unsupported batch schema version"));
    if (batch.orders_size() == 0)
        return fail(reason, QStringLiteral("ORDER_PAYLOAD_INVALID: order batch is empty"));
    for (const auto &order : batch.orders()) {
        if (!validateOrder(order, reason))
            return false;
    }
    return true;
}

bool isValidTransition(cme::order::v1::OrderStatus from, cme::order::v1::OrderStatus to)
{
    using S = cme::order::v1::OrderStatus;
    if (from == S::ORDER_STATUS_UNSPECIFIED)
        return to == S::RECEIVED || to == S::INVALID;
    return (from == S::RECEIVED && to == S::VALIDATED)
        || (from == S::VALIDATED && (to == S::INVENTORY_RESERVED || to == S::INVENTORY_EXCEPTION))
        || (from == S::INVENTORY_EXCEPTION && to == S::VALIDATED)
        || (from == S::INVENTORY_RESERVED && to == S::PACKED)
        || (from == S::PACKED && to == S::SHIPPED)
        || (from == S::SHIPPED && (to == S::DELIVERY_EXCEPTION || to == S::DELIVERED
                                   || to == S::DELIVERY_FAILED_TERMINAL))
        || (from == S::DELIVERY_EXCEPTION && (to == S::SHIPPED || to == S::DELIVERY_FAILED_TERMINAL));
}

} // namespace cme::runtime::order_payload

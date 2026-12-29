#include "component_map_runtime/OrderFulfillmentState.h"
#include "component_map_runtime/OrderFulfillmentPayload.h"

namespace cme::runtime::order_state
{

bool validateOrder(const cme::order::v1::CustomerOrder &order, QString *reason)
{
    return order_payload::validateOrder(order, reason);
}

bool isClosed(cme::order::v1::OrderStatus status)
{
    return status == cme::order::v1::DELIVERED
        || status == cme::order::v1::DELIVERY_FAILED_TERMINAL;
}

bool isActiveRetry(cme::order::v1::OrderStatus status)
{
    return status == cme::order::v1::DELIVERY_EXCEPTION
        || status == cme::order::v1::SHIPPED;
}

void clearReservations(cme::order::v1::CustomerOrder *order)
{
    if (!order) return;
    for (auto &item : *order->mutable_items()) {
        item.set_reserved_quantity(0);
        if (item.availability() == cme::order::v1::RESERVED)
            item.set_availability(cme::order::v1::AVAILABLE);
    }
}

void reserveAll(cme::order::v1::CustomerOrder *order)
{
    if (!order) return;
    for (auto &item : *order->mutable_items()) {
        item.set_availability(cme::order::v1::RESERVED);
        item.set_reserved_quantity(item.quantity());
    }
}

} // namespace cme::runtime::order_state

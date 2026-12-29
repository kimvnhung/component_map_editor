#ifndef COMPONENT_MAP_RUNTIME_ORDER_FULFILLMENT_STATE_H
#define COMPONENT_MAP_RUNTIME_ORDER_FULFILLMENT_STATE_H

#include "order_fulfillment.pb.h"

#include <QString>

namespace cme::runtime::order_state
{

bool validateOrder(const cme::order::v1::CustomerOrder &order, QString *reason = nullptr);
bool isClosed(cme::order::v1::OrderStatus status);
bool isActiveRetry(cme::order::v1::OrderStatus status);
void clearReservations(cme::order::v1::CustomerOrder *order);
void reserveAll(cme::order::v1::CustomerOrder *order);

} // namespace cme::runtime::order_state

#endif // COMPONENT_MAP_RUNTIME_ORDER_FULFILLMENT_STATE_H

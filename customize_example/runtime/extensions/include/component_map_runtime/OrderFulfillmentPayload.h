#ifndef COMPONENT_MAP_RUNTIME_ORDER_FULFILLMENT_PAYLOAD_H
#define COMPONENT_MAP_RUNTIME_ORDER_FULFILLMENT_PAYLOAD_H

#include <QString>

#include "order_fulfillment.pb.h"

namespace cme::runtime::order_payload {

constexpr int kSupportedSchemaVersion = 1;

bool validateOrder(const cme::order::v1::CustomerOrder &order, QString *reason = nullptr);
bool validateBatch(const cme::order::v1::OrderBatch &batch, QString *reason = nullptr);
bool isValidTransition(cme::order::v1::OrderStatus from,
                       cme::order::v1::OrderStatus to);

} // namespace cme::runtime::order_payload

#endif

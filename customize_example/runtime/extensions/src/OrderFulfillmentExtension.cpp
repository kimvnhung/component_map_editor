#include "component_map_runtime/OrderFulfillmentExtension.h"

#include "order_fulfillment.pb.h"
#include "component_map_runtime/OrderFulfillmentState.h"
#include "component_map_runtime/OrderFulfillmentPayload.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QSet>
#include <memory>

namespace cme::runtime
{
namespace
{
constexpr auto kBatchType = "cme.order.v1.OrderBatch";
constexpr auto kOrdersKey = "orders";
constexpr auto kExceptionsKey = "exceptions";
constexpr auto kDeliveredKey = "delivered";
constexpr auto kFixtureDataset = "order-fulfillment-v1";
constexpr auto kRetryLimit = 2;

void setFailure(RuntimeContext &context, const QString &code, const QString &message,
                const RuntimeEvent &event)
{
    context.setFailure({code, message, event.eventId, context.componentId()});
}

QString statusName(cme::order::v1::OrderStatus status)
{
    return QString::fromStdString(cme::order::v1::OrderStatus_Name(status)).toLower();
}

bool decodeBatch(const RuntimeEvent &event, cme::order::v1::OrderBatch *batch)
{
    if (event.messageType != QString::fromLatin1(kBatchType)
        || !batch->ParseFromArray(event.payload.constData(), event.payload.size()))
        return false;
    return batch->schema_version() == order_payload::kSupportedSchemaVersion;
}

RuntimeEvent outputFor(const RuntimeEvent &input, const QString &key,
                       const cme::order::v1::OrderBatch &batch)
{
    RuntimeEvent output = input;
    output.eventId += QStringLiteral(":") + key;
    output.sourceComponentId = input.targetComponentId;
    output.outputKey = key;
    output.payload.clear();
    std::string bytes;
    batch.SerializeToString(&bytes);
    output.payload = QByteArray(bytes.data(), static_cast<int>(bytes.size()));
    return output;
}

void appendTransition(cme::order::v1::CustomerOrder *order,
                      cme::order::v1::OrderStatus next,
                      const QString &reason = {})
{
    auto *transition = order->add_history();
    transition->set_from_status(order->status());
    transition->set_to_status(next);
    transition->set_reason(reason.toStdString());
    transition->set_attempt(order->retry_count());
    order->set_status(next);
    if (!reason.isEmpty())
        order->set_last_error(reason.toStdString());
}

class OrderHandler final : public RuntimeHandler
{
public:
    explicit OrderHandler(QString type) : m_type(std::move(type)) {}

    QString componentType() const override { return m_type; }

    QStringList providedOutputKeys() const override
    {
        if (m_type == QStringLiteral("order/inventory-check"))
            return {QString::fromLatin1(kOrdersKey), QString::fromLatin1(kExceptionsKey)};
        if (m_type == QStringLiteral("order/delivery"))
            return {QString::fromLatin1(kDeliveredKey), QString::fromLatin1(kExceptionsKey)};
        if (m_type == QStringLiteral("order/export"))
            return {QString::fromLatin1(kDeliveredKey), QString::fromLatin1(kExceptionsKey)};
        return {QString::fromLatin1(kOrdersKey)};
    }

    bool process(const RuntimeEvent &, QByteArray &, RuntimeEvent *, RuntimeFailure *) override
    {
        return false;
    }

    void onEvent(const RuntimeEvent &event, RuntimeContext &context,
                 RuntimeEmitter &emitter) override
    {
        cme::order::v1::OrderBatch batch;
        if (!decodeBatch(event, &batch)) {
            context.setFailure({QStringLiteral("ORDER_PAYLOAD_INVALID"),
                                QStringLiteral("Expected cme.order.v1.OrderBatch schema version 1."),
                                event.eventId, context.componentId()});
            return;
        }

        if (m_type == QStringLiteral("order/intake")) {
            const QString dataset = context.property(QStringLiteral("datasetId"),
                                                      QString::fromLatin1(kFixtureDataset));
            if (dataset != QString::fromLatin1(kFixtureDataset)) {
                context.setFailure({QStringLiteral("ORDER_DATASET_UNAVAILABLE"),
                                    QStringLiteral("Included order dataset is unavailable: %1").arg(dataset),
                                    event.eventId, context.componentId()});
                return;
            }
            for (auto &order : *batch.mutable_orders()) {
                QString reason;
                if (order.schema_version() != order_payload::kSupportedSchemaVersion) {
                    setFailure(context, QStringLiteral("ORDER_INVALID"),
                               QStringLiteral("Order %1 has an unsupported schema version")
                                   .arg(QString::fromStdString(order.order_id())), event);
                    return;
                }
                if (!order_state::validateOrder(order, &reason)) {
                    appendTransition(&order, cme::order::v1::INVALID,
                                     reason.isEmpty() ? QStringLiteral("ORDER_INVALID: invalid order") : reason);
                } else {
                    order.set_status(cme::order::v1::RECEIVED);
                    appendTransition(&order, cme::order::v1::VALIDATED);
                }
            }
        } else if (m_type == QStringLiteral("order/inventory-check")) {
            for (auto &order : *batch.mutable_orders()) {
                if (order.status() == cme::order::v1::INVALID
                    || order.status() == cme::order::v1::DELIVERED
                    || order.status() == cme::order::v1::DELIVERY_FAILED_TERMINAL)
                    continue;
                bool unavailable = false;
                for (const auto &item : order.items()) {
                    if (item.availability() == cme::order::v1::UNAVAILABLE)
                        unavailable = true;
                }
                if (unavailable) {
                    order_state::clearReservations(&order);
                    appendTransition(&order, cme::order::v1::INVENTORY_EXCEPTION,
                                     QStringLiteral("ORDER_INVENTORY_UNAVAILABLE: one or more requested items are unavailable"));
                    continue;
                }
                order_state::reserveAll(&order);
                appendTransition(&order, cme::order::v1::INVENTORY_RESERVED);
            }
        } else if (m_type == QStringLiteral("order/inventory-recovery")) {
            const bool applyCorrection = context.property(QStringLiteral("stockCorrection"), QStringLiteral("true")) == QStringLiteral("true");
            if (applyCorrection) {
                for (auto &order : *batch.mutable_orders()) {
                    if (order.status() != cme::order::v1::INVENTORY_EXCEPTION)
                        continue;
                    order_state::clearReservations(&order);
                    for (auto &item : *order.mutable_items())
                        item.set_availability(cme::order::v1::AVAILABLE);
                    appendTransition(&order, cme::order::v1::VALIDATED,
                                     QStringLiteral("inventory correction applied; rechecking stock"));
                }
            }
        } else if (m_type == QStringLiteral("order/packing")) {
            for (auto &order : *batch.mutable_orders())
                if (order.status() == cme::order::v1::INVENTORY_RESERVED)
                    appendTransition(&order, cme::order::v1::PACKED);
        } else if (m_type == QStringLiteral("order/shipment")) {
            for (auto &order : *batch.mutable_orders())
                if (order.status() == cme::order::v1::PACKED
                    || order.status() == cme::order::v1::DELIVERY_EXCEPTION)
                    appendTransition(&order, cme::order::v1::SHIPPED);
        } else if (m_type == QStringLiteral("order/delivery")) {
            for (auto &order : *batch.mutable_orders()) {
                if (order.status() != cme::order::v1::SHIPPED)
                    continue;
                if (order.destination().delivery_instruction() == QStringLiteral("Unknown address")) {
                    if (order.retry_count() + 1 >= kRetryLimit) {
                        order.set_retry_count(kRetryLimit);
                        appendTransition(&order, cme::order::v1::DELIVERY_FAILED_TERMINAL,
                                         QStringLiteral("ORDER_RETRY_LIMIT_REACHED: delivery retry limit reached"));
                    }
                    else {
                        order.set_retry_count(order.retry_count() + 1);
                        appendTransition(&order, cme::order::v1::DELIVERY_EXCEPTION,
                                         QStringLiteral("ORDER_DELIVERY_FAILED: delivery address could not be confirmed"));
                    }
                } else {
                    appendTransition(&order, cme::order::v1::DELIVERED);
                }
            }
        } else if (m_type == QStringLiteral("order/delivery-retry")) {
            const QString correctedInstruction = context.property(QStringLiteral("correctedInstruction"),
                                                                    QStringLiteral("Call on arrival"));
            for (auto &order : *batch.mutable_orders()) {
                if (order.status() == cme::order::v1::DELIVERED) {
                    setFailure(context, QStringLiteral("ORDER_ALREADY_DELIVERED"),
                               QStringLiteral("Order %1 is already delivered").arg(QString::fromStdString(order.order_id())), event);
                    return;
                }
                if (order.status() == cme::order::v1::SHIPPED) {
                    setFailure(context, QStringLiteral("ORDER_DUPLICATE_RETRY"),
                               QStringLiteral("A retry for order %1 is already active").arg(QString::fromStdString(order.order_id())), event);
                    return;
                }
                if (order.status() == cme::order::v1::DELIVERY_FAILED_TERMINAL) {
                    setFailure(context, QStringLiteral("ORDER_TERMINAL_FAILURE"),
                               QStringLiteral("Order %1 is permanently closed after terminal delivery failure").arg(QString::fromStdString(order.order_id())), event);
                    return;
                }
                if (order.status() != cme::order::v1::DELIVERY_EXCEPTION)
                    continue;
                if (order.retry_count() >= kRetryLimit) {
                    appendTransition(&order, cme::order::v1::DELIVERY_FAILED_TERMINAL,
                                     QStringLiteral("ORDER_RETRY_LIMIT_REACHED: delivery retry limit reached"));
                    continue;
                }
                order.mutable_destination()->set_delivery_instruction(correctedInstruction.toStdString());
                appendTransition(&order, cme::order::v1::SHIPPED,
                                 QStringLiteral("delivery instruction corrected; retrying shipment"));
            }
        } else if (m_type == QStringLiteral("order/export")) {
            cme::order::v1::OrderBatch delivered;
            cme::order::v1::OrderBatch exceptions;
            delivered.set_schema_version(1);
            exceptions.set_schema_version(1);
            for (const auto &order : batch.orders()) {
                if (order.status() == cme::order::v1::DELIVERED)
                    *delivered.add_orders() = order;
                else
                    *exceptions.add_orders() = order;
            }
            if (delivered.orders_size() > 0)
                emitter.emitEvent(outputFor(event, QString::fromLatin1(kDeliveredKey), delivered));
            if (exceptions.orders_size() > 0)
                emitter.emitEvent(outputFor(event, QString::fromLatin1(kExceptionsKey), exceptions));
            return;
        }

        std::string bytes;
        batch.SerializeToString(&bytes);
        context.setState(QByteArray(bytes.data(), static_cast<int>(bytes.size())));
        if (m_type == QStringLiteral("order/inventory-check")) {
            cme::order::v1::OrderBatch orders;
            orders.set_schema_version(1);
            cme::order::v1::OrderBatch exceptions;
            exceptions.set_schema_version(1);
            for (const auto &order : batch.orders()) {
                if (order.status() == cme::order::v1::INVENTORY_EXCEPTION)
                    *exceptions.add_orders() = order;
                else
                    *orders.add_orders() = order;
            }
            if (orders.orders_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kOrdersKey), orders));
            if (exceptions.orders_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kExceptionsKey), exceptions));
        } else if (m_type == QStringLiteral("order/delivery")) {
            cme::order::v1::OrderBatch delivered;
            cme::order::v1::OrderBatch exceptions;
            delivered.set_schema_version(1);
            exceptions.set_schema_version(1);
            for (const auto &order : batch.orders()) {
                if (order.status() == cme::order::v1::DELIVERED)
                    *delivered.add_orders() = order;
                else if (order.status() == cme::order::v1::DELIVERY_EXCEPTION
                         || order.status() == cme::order::v1::DELIVERY_FAILED_TERMINAL)
                    *exceptions.add_orders() = order;
            }
            if (delivered.orders_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kDeliveredKey), delivered));
            if (exceptions.orders_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kExceptionsKey), exceptions));
        } else {
            emitter.emitEvent(outputFor(event, QString::fromLatin1(kOrdersKey), batch));
        }
    }

private:
    QString m_type;
};

RuntimeComponentDefinition definition(const QString &type, const QString &inputPort,
                                      const QString &outputPort,
                                      const QStringList &outputKeys)
{
    RuntimeComponentDefinition result;
    result.componentType = type;
    result.handlerId = type;
    result.inputMessageTypes = {QString::fromLatin1(kBatchType)};
    result.outputMessageTypes = {QString::fromLatin1(kBatchType)};
    result.outputKeys = outputKeys;
    auto &descriptor = result.descriptor;
    descriptor.identity = type;
    descriptor.version = QStringLiteral("1.0.0");
    descriptor.contractVersion = QStringLiteral("1.0.0");
    descriptor.sourceId = QStringLiteral("component-map.order-fulfillment");
    descriptor.status = ComponentStatus::Available;
    descriptor.trustState = TrustState::Trusted;
    descriptor.title = type;
    descriptor.category = QStringLiteral("order");
    descriptor.execution.mode = ExecutionMode::Builtin;
    descriptor.execution.inputRequirements = result.inputMessageTypes;
    descriptor.execution.outputGuarantees = result.outputMessageTypes;
    descriptor.execution.errorBehavior = QStringLiteral("structured");
    if (!inputPort.isEmpty())
        descriptor.ports.append({QStringLiteral("input"), QStringLiteral("input"), QString::fromLatin1(kBatchType), QStringLiteral("single"), true, inputPort, {}});
    for (const auto &key : outputKeys)
        descriptor.ports.append({key, QStringLiteral("output"), QString::fromLatin1(kBatchType), QStringLiteral("single"), false, key, {}});
    result.hasDescriptor = true;
    return result;
}
}

RuntimeExtensionPack makeOrderFulfillmentExtension()
{
    RuntimeExtensionPack pack;
    pack.extensionId = QStringLiteral("component-map.order-fulfillment");
    pack.version = QStringLiteral("1.0.0");
    const QList<QPair<QString, QString>> entries = {
        {QStringLiteral("order/intake"), QStringLiteral("orders")},
        {QStringLiteral("order/inventory-check"), QStringLiteral("orders")},
        {QStringLiteral("order/packing"), QStringLiteral("orders")},
        {QStringLiteral("order/shipment"), QStringLiteral("orders")},
        {QStringLiteral("order/delivery"), QStringLiteral("delivered")},
        {QStringLiteral("order/inventory-recovery"), QStringLiteral("orders")},
        {QStringLiteral("order/delivery-retry"), QStringLiteral("orders")},
        {QStringLiteral("order/export"), QStringLiteral("delivered")}
    };
    for (const auto &entry : entries) {
        const QString &type = entry.first;
        QStringList keys = {entry.second};
        if (type == QStringLiteral("order/inventory-check") || type == QStringLiteral("order/delivery"))
            keys.append(QStringLiteral("exceptions"));
        pack.components.append(definition(type, type == QStringLiteral("order/intake") ? QString() : QStringLiteral("orders-in"),
                                          entry.second, keys));
        pack.factories.insert(type, [type] { return std::make_unique<OrderHandler>(type); });
    }
    return pack;
}

} // namespace cme::runtime

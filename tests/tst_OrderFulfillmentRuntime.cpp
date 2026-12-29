#include <QtTest>

#include "order_fulfillment.pb.h"
#include "component_map_runtime/OrderFulfillmentExtension.h"
#include "component_map_runtime/RuntimeHandlerRegistry.h"

namespace {

QByteArray encode(const cme::order::v1::OrderBatch &batch)
{
    std::string bytes;
    batch.SerializeToString(&bytes);
    return QByteArray(bytes.data(), static_cast<int>(bytes.size()));
}

cme::order::v1::OrderBatch decode(const cme::runtime::RuntimeEvent &event)
{
    cme::order::v1::OrderBatch result;
    if (!result.ParseFromArray(event.payload.constData(), event.payload.size()))
        return {};
    return result;
}

cme::runtime::RuntimeEvent eventFor(const QString &target, const QByteArray &payload,
                                    const QString &key = {})
{
    cme::runtime::RuntimeEvent event;
    event.eventId = QStringLiteral("order-test");
    event.messageType = QStringLiteral("cme.order.v1.OrderBatch");
    event.targetComponentId = target;
    event.outputKey = key;
    event.payload = payload;
    return event;
}

cme::order::v1::OrderBatch availableOrder();

cme::order::v1::OrderBatch deliveryFailureOrder()
{
    auto batch = availableOrder();
    batch.mutable_orders(0)->mutable_destination()->set_delivery_instruction("Unknown address");
    return batch;
}

cme::order::v1::OrderBatch availableOrder()
{
    cme::order::v1::OrderBatch batch;
    batch.set_schema_version(1);
    auto *order = batch.add_orders();
    order->set_schema_version(1);
    order->set_order_id("O-TEST-1");
    auto *address = order->mutable_destination();
    address->set_recipient("Ada Lovelace");
    address->set_street("1 Analytical Engine Way");
    address->set_city("London");
    address->set_postal_code("EC1A 1BB");
    address->set_delivery_instruction("Leave with reception");
    auto *item = order->add_items();
    item->set_product_id("SKU-BOOK-001");
    item->set_quantity(1);
    item->set_availability(cme::order::v1::AVAILABLE);
    return batch;
}

cme::order::v1::OrderBatch run(cme::runtime::RuntimeHandlerRegistry *registry,
                               const QString &type,
                               const cme::order::v1::OrderBatch &input,
                               const QString &componentId,
                               QString *failure = nullptr)
{
    auto handler = registry->create(type);
    if (!handler)
        return {};
    QByteArray state;
    cme::runtime::RuntimeContext context(componentId, type, state);
    cme::runtime::RuntimeEmitter emitter;
    handler->onEvent(eventFor(componentId, encode(input)), context, emitter);
    if (context.hasFailure()) {
        if (failure) *failure = context.failure().code + QStringLiteral(": ") + context.failure().message;
        return {};
    }
    if (emitter.outputs().isEmpty())
        return {};
    return decode(emitter.outputs().first());
}

}

class tst_OrderFulfillmentRuntime : public QObject
{
    Q_OBJECT
private slots:
    void availableOrderReachesDelivered();
    void invalidOrderGetsActionableStatus();
    void unavailableInventoryDoesNotPack();
    void deliveryFailureCanRetry();
    void deliveryRetryLimitIsTerminal();
    void inventoryRecoveryReturnsToValidation();
    void deliveredResubmissionIsRejected();
    void terminalFailureResubmissionIsRejected();
    void duplicateActiveRetryIsRejected();
    void unsupportedSchemaIsRejected();
    void reservationIsAllOrNothing();
    void mixedBatchKeepsIndependentOutcomes();
    void exceptionCategoriesRemainDistinct();
};

void tst_OrderFulfillmentRuntime::availableOrderReachesDelivered()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));

    auto batch = availableOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery"));

    QCOMPARE(batch.orders_size(), 1);
    QCOMPARE(batch.orders(0).order_id(), std::string("O-TEST-1"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::DELIVERED);
    QCOMPARE(batch.orders(0).history_size(), 5);
    QCOMPARE(batch.orders(0).items(0).reserved_quantity(), 1u);
}

void tst_OrderFulfillmentRuntime::invalidOrderGetsActionableStatus()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    cme::order::v1::OrderBatch batch;
    batch.set_schema_version(1);
    auto *order = batch.add_orders();
    order->set_schema_version(1);
    order->set_order_id("O-INVALID");
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::INVALID);
    QVERIFY(QString::fromStdString(batch.orders(0).last_error()).contains(QStringLiteral("item")));
}

void tst_OrderFulfillmentRuntime::unavailableInventoryDoesNotPack()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    batch.mutable_orders(0)->mutable_items(0)->set_availability(cme::order::v1::UNAVAILABLE);
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::INVENTORY_EXCEPTION);
    QVERIFY(QString::fromStdString(batch.orders(0).last_error()).contains(QStringLiteral("unavailable")));
}

void tst_OrderFulfillmentRuntime::deliveryFailureCanRetry()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = deliveryFailureOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::DELIVERY_EXCEPTION);
    batch = run(&registry, QStringLiteral("order/delivery-retry"), batch, QStringLiteral("retry"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::SHIPPED);
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery-2"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::DELIVERED);
    QCOMPARE(batch.orders(0).retry_count(), 1u);
}

void tst_OrderFulfillmentRuntime::deliveryRetryLimitIsTerminal()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = deliveryFailureOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    for (int attempt = 0; attempt < 3; ++attempt) {
        batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery-%1").arg(attempt));
        if (batch.orders(0).status() == cme::order::v1::DELIVERY_FAILED_TERMINAL)
            break;
        batch = run(&registry, QStringLiteral("order/delivery-retry"), batch, QStringLiteral("retry-%1").arg(attempt));
        if (attempt < 2)
            batch.mutable_orders(0)->mutable_destination()->set_delivery_instruction("Unknown address");
    }
    QCOMPARE(batch.orders(0).status(), cme::order::v1::DELIVERY_FAILED_TERMINAL);
    QCOMPARE(batch.orders(0).retry_count(), 2u);
}

void tst_OrderFulfillmentRuntime::deliveredResubmissionIsRejected()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery"));
    QVERIFY(batch.orders(0).status() == cme::order::v1::DELIVERED);
    QString failure;
    const auto rejected = run(&registry, QStringLiteral("order/delivery-retry"), batch,
                              QStringLiteral("retry-after-delivery"), &failure);
    QVERIFY(rejected.orders().empty());
    QVERIFY(failure.startsWith(QStringLiteral("ORDER_ALREADY_DELIVERED:")));
}

void tst_OrderFulfillmentRuntime::terminalFailureResubmissionIsRejected()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = deliveryFailureOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery"));
    batch = run(&registry, QStringLiteral("order/delivery-retry"), batch, QStringLiteral("retry"));
    batch.mutable_orders(0)->mutable_destination()->set_delivery_instruction("Unknown address");
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery-2"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::DELIVERY_FAILED_TERMINAL);
    QString failure;
    const auto rejected = run(&registry, QStringLiteral("order/delivery-retry"), batch,
                              QStringLiteral("retry-after-terminal"), &failure);
    QVERIFY(rejected.orders().empty());
    QVERIFY(failure.startsWith(QStringLiteral("ORDER_TERMINAL_FAILURE:")));
}

void tst_OrderFulfillmentRuntime::duplicateActiveRetryIsRejected()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = deliveryFailureOrder();
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    batch = run(&registry, QStringLiteral("order/packing"), batch, QStringLiteral("packing"));
    batch = run(&registry, QStringLiteral("order/shipment"), batch, QStringLiteral("shipment"));
    batch = run(&registry, QStringLiteral("order/delivery"), batch, QStringLiteral("delivery"));
    batch = run(&registry, QStringLiteral("order/delivery-retry"), batch, QStringLiteral("retry"));
    QString failure;
    const auto rejected = run(&registry, QStringLiteral("order/delivery-retry"), batch,
                              QStringLiteral("retry-duplicate"), &failure);
    QVERIFY(rejected.orders().empty());
    QVERIFY(failure.startsWith(QStringLiteral("ORDER_DUPLICATE_RETRY:")));
}

void tst_OrderFulfillmentRuntime::unsupportedSchemaIsRejected()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    batch.set_schema_version(99);
    QString failure;
    const auto rejected = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"), &failure);
    QVERIFY(rejected.orders().empty());
    QVERIFY(failure.startsWith(QStringLiteral("ORDER_PAYLOAD_INVALID:")));
}

void tst_OrderFulfillmentRuntime::reservationIsAllOrNothing()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    auto *second = batch.mutable_orders(0)->add_items();
    second->set_product_id("SKU-MISSING");
    second->set_quantity(2);
    second->set_availability(cme::order::v1::UNAVAILABLE);
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::INVENTORY_EXCEPTION);
    QCOMPARE(batch.orders(0).items(0).reserved_quantity(), 0u);
    QCOMPARE(batch.orders(0).items(1).reserved_quantity(), 0u);
}

void tst_OrderFulfillmentRuntime::mixedBatchKeepsIndependentOutcomes()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    auto *invalid = batch.add_orders();
    invalid->set_schema_version(1);
    invalid->set_order_id("O-INVALID-MIXED");
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    QCOMPARE(batch.orders_size(), 2);
    QCOMPARE(batch.orders(0).status(), cme::order::v1::VALIDATED);
    QCOMPARE(batch.orders(1).status(), cme::order::v1::INVALID);
}

void tst_OrderFulfillmentRuntime::exceptionCategoriesRemainDistinct()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto inventory = availableOrder();
    inventory.mutable_orders(0)->mutable_items(0)->set_availability(cme::order::v1::UNAVAILABLE);
    inventory = run(&registry, QStringLiteral("order/intake"), inventory, QStringLiteral("inventory-intake"));
    inventory = run(&registry, QStringLiteral("order/inventory-check"), inventory, QStringLiteral("inventory-check"));
    QCOMPARE(inventory.orders(0).status(), cme::order::v1::INVENTORY_EXCEPTION);
    auto delivery = deliveryFailureOrder();
    delivery = run(&registry, QStringLiteral("order/intake"), delivery, QStringLiteral("delivery-intake"));
    delivery = run(&registry, QStringLiteral("order/inventory-check"), delivery, QStringLiteral("delivery-check"));
    delivery = run(&registry, QStringLiteral("order/packing"), delivery, QStringLiteral("packing"));
    delivery = run(&registry, QStringLiteral("order/shipment"), delivery, QStringLiteral("shipment"));
    delivery = run(&registry, QStringLiteral("order/delivery"), delivery, QStringLiteral("delivery"));
    QCOMPARE(delivery.orders(0).status(), cme::order::v1::DELIVERY_EXCEPTION);
    QVERIFY(QString::fromStdString(inventory.orders(0).last_error()).contains("ORDER_INVENTORY_UNAVAILABLE"));
    QVERIFY(QString::fromStdString(delivery.orders(0).last_error()).contains("ORDER_DELIVERY_FAILED"));
}

void tst_OrderFulfillmentRuntime::inventoryRecoveryReturnsToValidation()
{
    cme::runtime::RuntimeHandlerRegistry registry;
    QString error;
    QVERIFY2(registry.registerExtension(cme::runtime::makeOrderFulfillmentExtension(), &error), qPrintable(error));
    auto batch = availableOrder();
    batch.mutable_orders(0)->mutable_items(0)->set_availability(cme::order::v1::UNAVAILABLE);
    batch = run(&registry, QStringLiteral("order/intake"), batch, QStringLiteral("intake"));
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::INVENTORY_EXCEPTION);
    batch = run(&registry, QStringLiteral("order/inventory-recovery"), batch, QStringLiteral("recovery"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::VALIDATED);
    batch = run(&registry, QStringLiteral("order/inventory-check"), batch, QStringLiteral("inventory-2"));
    QCOMPARE(batch.orders(0).status(), cme::order::v1::INVENTORY_RESERVED);
}

QTEST_MAIN(tst_OrderFulfillmentRuntime)
#include "tst_OrderFulfillmentRuntime.moc"

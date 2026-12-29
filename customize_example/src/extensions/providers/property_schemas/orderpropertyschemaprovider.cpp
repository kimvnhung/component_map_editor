#include "orderpropertyschemaprovider.h"

#include <utils/PropertySchemaHelper.h>
#include <extensions/runtime/templates/PropertySchemaTemplateAdapter.h>

namespace {
using cme::runtime::SchemaFieldSection;
using cme::runtime::SchemaFieldType;
}

QString OrderPropertySchemaProvider::providerId() const
{
    return QStringLiteral("customize.order.propertySchema");
}

QStringList OrderPropertySchemaProvider::schemaTargets() const
{
    return {QStringLiteral("component/order/intake"),
            QStringLiteral("component/order/inventory-check"),
            QStringLiteral("component/order/packing"),
            QStringLiteral("component/order/shipment"),
            QStringLiteral("component/order/delivery"),
            QStringLiteral("component/order/inventory-recovery"),
            QStringLiteral("component/order/delivery-retry"),
            QStringLiteral("component/order/export")};
}

QVariantList OrderPropertySchemaProvider::propertySchema(const QString &targetId) const
{
    using cme::helper::property_schemas::Field;
    if (!schemaTargets().contains(targetId))
        return {};

    cme::templates::v1::PropertySchemaTemplateBundle bundle;
    bundle.set_provider_id("customize.order.propertySchema");
    bundle.set_schema_version("1.0.0");
    auto *target = bundle.add_targets();
    target->set_target_id(targetId.toStdString());
    if (targetId == QStringLiteral("component/order/intake")) {
        *target->add_entries() = Field(QStringLiteral("datasetId"))
            .type(SchemaFieldType::String).title(QStringLiteral("Order dataset"))
            .required().defaultValue(QStringLiteral("order-fulfillment-v1"))
            .textField().section(SchemaFieldSection::General).order(1).build();
    } else if (targetId == QStringLiteral("component/order/delivery-retry")) {
        *target->add_entries() = Field(QStringLiteral("correctedInstruction"))
            .type(SchemaFieldType::String).title(QStringLiteral("Corrected delivery instruction"))
            .defaultValue(QStringLiteral("Call on arrival"))
            .textField().section(SchemaFieldSection::General).order(1).build();
        *target->add_entries() = Field(QStringLiteral("retryLimit"))
            .type(SchemaFieldType::Number).title(QStringLiteral("Delivery retry limit"))
            .defaultValue(2).spinBox(0, 10).section(SchemaFieldSection::General).order(2).build();
    } else if (targetId == QStringLiteral("component/order/inventory-recovery")) {
        *target->add_entries() = Field(QStringLiteral("stockCorrection"))
            .type(SchemaFieldType::Boolean).title(QStringLiteral("Apply stock correction"))
            .defaultValue(true).checkbox().section(SchemaFieldSection::General).order(1).build();
    }
    return cme::runtime::templates::PropertySchemaTemplateAdapter::schemaForTarget(bundle, targetId);
}

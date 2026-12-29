#include "customizecomponenttypeprovider.h"

#include "extensions/runtime/templates/ComponentTypeTemplateAdapter.h"
#include "extensions/runtime/templates/TemplateProtoHelpers.h"
#include "provider_templates.pb.h"

namespace
{

    cme::templates::v1::ComponentTypeTemplateBundle buildTemplateBundle()
    {
        cme::templates::v1::ComponentTypeTemplateBundle bundle;
        bundle.set_provider_id("customize.workflow.componentTypes");
        bundle.set_schema_version("1.0.0");

        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeStart),
                                            QStringLiteral("Start"),
                                            QStringLiteral("control"),
                                            92.0,
                                            92.0,
                                            QStringLiteral("#66bb6a"),
                                            false,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeStop),
                                            QStringLiteral("Stop"),
                                            QStringLiteral("control"),
                                            92.0,
                                            92.0,
                                            QStringLiteral("#ef5350"),
                                            true,
                                            false);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeLoop),
                                            QStringLiteral("Loop Control"),
                                            QStringLiteral("control"),
                                            200.0,
                                            108.0,
                                            QStringLiteral("#ffa726"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeIfElse),
                                            QStringLiteral("If/Else Control"),
                                            QStringLiteral("control"),
                                            200.0,
                                            108.0,
                                            QStringLiteral("#ffb300"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeAdd),
                                            QStringLiteral("Add (a + b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#7e57c2"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeSubtract),
                                            QStringLiteral("Subtract (a - b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#5c6bc0"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeMultiply),
                                            QStringLiteral("Multiply (a * b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#26a69a"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeDivide),
                                            QStringLiteral("Divide (a / b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#42a5f5"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeSqrt),
                                            QStringLiteral("Square Root"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#29b6f6"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeErrorHandler),
                                            QStringLiteral("Error Handler"),
                                            QStringLiteral("system"),
                                            200.0,
                                            108.0,
                                            QStringLiteral("#e53935"),
                                            true,
                                            false);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeMod),
                                            QStringLiteral("Modulus (a % b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#8d6e63"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeLessThan),
                                            QStringLiteral("Less Than (a < b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#00897b"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeLessOrEqual),
                                            QStringLiteral("Less or Equal (a <= b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#00796b"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeEqual),
                                            QStringLiteral("Equal (a == b)"),
                                            QStringLiteral("math"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#00695c"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeLogicAnd),
                                            QStringLiteral("Logical AND (a && b)"),
                                            QStringLiteral("logic"),
                                            180.0,
                                            108.0,
                                            QStringLiteral("#2baf2b"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeSqrtGraph),
                                            QStringLiteral("Sqrt Graph"),
                                            QStringLiteral("workflow"),
                                            220.0,
                                            116.0,
                                            QStringLiteral("#1e88e5"),
                                            true,
                                            true);
        *bundle.add_component_types() = cme::runtime::templates::makeComponentTypeTemplate(
                                            QString::fromLatin1(CustomizeComponentTypeProvider::TypeRightTriangleLongestEdge),
                                            QStringLiteral("Right Triangle Longest Edge"),
                                            QStringLiteral("workflow"),
                                            240.0,
                                            124.0,
                                            QStringLiteral("#3949ab"),
                                            true,
                                            true);
        const auto addPipelineType = [&bundle](const char *id, const QString &title, const QString &color) {
            auto *type = bundle.add_component_types();
            type->set_id(id);
            type->set_title(title.toStdString());
            type->set_category("pipeline");
            type->set_default_width(190.0);
            type->set_default_height(96.0);
            type->set_default_color(color.toStdString());
            type->set_allow_incoming(true);
            type->set_allow_outgoing(true);
        };
        addPipelineType(CustomizeComponentTypeProvider::TypePipelineIngest, QStringLiteral("Ingest Records"), QStringLiteral("#1976d2"));
        addPipelineType(CustomizeComponentTypeProvider::TypePipelineTransform, QStringLiteral("Transform Records"), QStringLiteral("#7b1fa2"));
        addPipelineType(CustomizeComponentTypeProvider::TypePipelineValidate, QStringLiteral("Validate Records"), QStringLiteral("#ef6c00"));
        addPipelineType(CustomizeComponentTypeProvider::TypePipelineExport, QStringLiteral("Export Records"), QStringLiteral("#388e3c"));
        const auto addOrderType = [&bundle](const char *id, const QString &title, const QString &color) {
            auto *type = bundle.add_component_types();
            type->set_id(id);
            type->set_title(title.toStdString());
            type->set_category("order");
            type->set_default_width(210.0);
            type->set_default_height(108.0);
            type->set_default_color(color.toStdString());
            type->set_allow_incoming(true);
            type->set_allow_outgoing(true);
        };
        addOrderType(CustomizeComponentTypeProvider::TypeOrderIntake, QStringLiteral("Order Intake"), QStringLiteral("#1565c0"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderInventoryCheck, QStringLiteral("Inventory Check"), QStringLiteral("#00897b"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderPacking, QStringLiteral("Order Packing"), QStringLiteral("#6d4c41"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderShipment, QStringLiteral("Order Shipment"), QStringLiteral("#5e35b1"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderDelivery, QStringLiteral("Order Delivery"), QStringLiteral("#2e7d32"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderInventoryRecovery, QStringLiteral("Inventory Recovery"), QStringLiteral("#f57c00"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderDeliveryRetry, QStringLiteral("Delivery Retry"), QStringLiteral("#ef6c00"));
        addOrderType(CustomizeComponentTypeProvider::TypeOrderExport, QStringLiteral("Order Export"), QStringLiteral("#388e3c"));
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypePipelineIngest),
            QVariantMap{{QStringLiteral("datasetId"), QStringLiteral("included-records-v1")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypePipelineTransform),
            QVariantMap{{QStringLiteral("normalizeName"), true}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypePipelineValidate),
            QVariantMap{{QStringLiteral("rejectNegativeAmounts"), true},
                        {QStringLiteral("rejectInactiveRecords"), true}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypePipelineExport), {});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderIntake), QVariantMap{{QStringLiteral("datasetId"), QStringLiteral("order-fulfillment-v1")} });
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderInventoryRecovery), QVariantMap{{QStringLiteral("stockCorrection"), true}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderDeliveryRetry), QVariantMap{{QStringLiteral("correctedInstruction"), QStringLiteral("Call on arrival")}});

        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     QString::fromLatin1(CustomizeComponentTypeProvider::TypeStart),
        QVariantMap{{QStringLiteral("inputNumber"), 0}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     QString::fromLatin1(CustomizeComponentTypeProvider::TypeLoop),
        QVariantMap{{QStringLiteral("iterKey"), QStringLiteral("iter")},
            {QStringLiteral("maxIterKey"), QStringLiteral("maxIter")},
            {QStringLiteral("continueKey"), QStringLiteral("continueLoop")},
            {QStringLiteral("conditionKey"), QStringLiteral("condition")},
            {QStringLiteral("iter"), 0},
            {QStringLiteral("maxIter"), 10},
            {QStringLiteral("condition"), true}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     QString::fromLatin1(CustomizeComponentTypeProvider::TypeIfElse),
        QVariantMap{{QStringLiteral("conditionKey"), QStringLiteral("condition")},
            {QStringLiteral("trueRouteKey"), QStringLiteral("routeTrue")},
            {QStringLiteral("falseRouteKey"), QStringLiteral("routeFalse")},
            {QStringLiteral("condition"), false}});

        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeAdd,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("sum")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeSubtract,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("difference")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeMultiply,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("product")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeDivide,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("quotient")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeSqrt,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("sqrtS")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeMod,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("result")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeLessThan,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("result")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeLessOrEqual,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("result")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeEqual,
        QVariantMap{{QStringLiteral("outputKey"), QStringLiteral("result")},
            {QStringLiteral("errorKey"), QStringLiteral("error")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeErrorHandler,
        QVariantMap{{QStringLiteral("errorKey"), QStringLiteral("error")},
            {QStringLiteral("message"), QStringLiteral("Unhandled workflow error.")}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeSqrtGraph,
        QVariantMap{{QStringLiteral("S"), 0.0}});
        *bundle.add_defaults() = cme::runtime::templates::makeComponentTypeDefaultsTemplate(
                                     CustomizeComponentTypeProvider::TypeRightTriangleLongestEdge,
        QVariantMap{{QStringLiteral("a"), 0.0},
            {QStringLiteral("b"), 0.0}});
        return bundle;
    }

    const cme::templates::v1::ComponentTypeTemplateBundle &templateBundle()
    {
        static const cme::templates::v1::ComponentTypeTemplateBundle kBundle = buildTemplateBundle();
        return kBundle;
    }

} // namespace

QString CustomizeComponentTypeProvider::providerId() const
{
    return cme::runtime::templates::ComponentTypeTemplateAdapter::providerId(templateBundle());
}

QStringList CustomizeComponentTypeProvider::componentTypeIds() const
{
    QStringList ids = cme::runtime::templates::ComponentTypeTemplateAdapter::componentTypeIds(templateBundle());
    ids.append({QString::fromLatin1(TypePipelineIngest), QString::fromLatin1(TypePipelineTransform),
                QString::fromLatin1(TypePipelineValidate), QString::fromLatin1(TypePipelineExport),
                QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderIntake), QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderInventoryCheck),
                QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderPacking), QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderShipment),
                QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderDelivery), QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderInventoryRecovery),
                QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderDeliveryRetry), QString::fromLatin1(CustomizeComponentTypeProvider::TypeOrderExport)});
    return ids;
}

QVariantMap CustomizeComponentTypeProvider::componentTypeDescriptor(const QString &componentTypeId) const
{
    QVariantMap descriptor = cme::runtime::templates::ComponentTypeTemplateAdapter::componentTypeDescriptor(
               templateBundle(), componentTypeId);
    if (componentTypeId.startsWith(QStringLiteral("order/"))) {
        const QString payloadType = QStringLiteral("cme.order.v1.OrderBatch");
        const QString inputId = QStringLiteral("orders-in");
        descriptor.insert(QStringLiteral("identity"), componentTypeId);
        descriptor.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
        descriptor.insert(QStringLiteral("contractVersion"), QStringLiteral("1.0.0"));
        QVariantList ports;
        if (componentTypeId != QStringLiteral("order/intake"))
            ports.append(QVariantMap{{QStringLiteral("id"), inputId}, {QStringLiteral("direction"), QStringLiteral("input")},
                                     {QStringLiteral("messageType"), payloadType}, {QStringLiteral("required"), true}});
        const QStringList outputKeys = (componentTypeId == QStringLiteral("order/inventory-check")
                                        || componentTypeId == QStringLiteral("order/delivery"))
            ? QStringList{QStringLiteral("orders"), QStringLiteral("exceptions")}
            : (componentTypeId == QStringLiteral("order/export")
               ? QStringList{QStringLiteral("delivered"), QStringLiteral("exceptions")}
               : QStringList{QStringLiteral("orders")});
        for (const auto &key : outputKeys)
            ports.append(QVariantMap{{QStringLiteral("id"), key}, {QStringLiteral("direction"), QStringLiteral("output")},
                                     {QStringLiteral("messageType"), payloadType}, {QStringLiteral("required"), false}});
        descriptor.insert(QStringLiteral("ports"), ports);
        QVariantList outputProperties;
        for (const auto &key : outputKeys)
            outputProperties.append(QVariantMap{{QStringLiteral("id"), key}});
        descriptor.insert(QStringLiteral("outputProperties"), outputProperties);
        return descriptor;
    }
    if (componentTypeId.startsWith(QStringLiteral("pipeline/"))) {
        const QString payloadType = QStringLiteral("cme.pipeline.v1.RecordBatch");
        const QString inputId = QStringLiteral("records-in");
        const QString outputId = QStringLiteral("records-out");
        descriptor.insert(QStringLiteral("identity"), componentTypeId);
        descriptor.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
        descriptor.insert(QStringLiteral("contractVersion"), QStringLiteral("1.0.0"));
        QVariantList ports;
        if (componentTypeId != QStringLiteral("pipeline/ingest"))
            ports.append(QVariantMap{{QStringLiteral("id"), inputId}, {QStringLiteral("direction"), QStringLiteral("input")},
                                     {QStringLiteral("messageType"), payloadType}, {QStringLiteral("required"), true}});
        if (componentTypeId != QStringLiteral("pipeline/export"))
            ports.append(QVariantMap{{QStringLiteral("id"), outputId}, {QStringLiteral("direction"), QStringLiteral("output")},
                                     {QStringLiteral("messageType"), payloadType}, {QStringLiteral("required"), false}});
        descriptor.insert(QStringLiteral("ports"), ports);
        QVariantList outputProperties;
        if (componentTypeId == QStringLiteral("pipeline/validate")) {
            outputProperties.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("records")}});
            outputProperties.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("rejects")}});
        } else if (componentTypeId != QStringLiteral("pipeline/export")) {
            outputProperties.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("records")}});
        }
        descriptor.insert(QStringLiteral("outputProperties"), outputProperties);
    }
    return descriptor;
}

QVariantMap CustomizeComponentTypeProvider::defaultComponentProperties(const QString &componentTypeId) const
{
    return cme::runtime::templates::ComponentTypeTemplateAdapter::defaultComponentProperties(
               templateBundle(), componentTypeId);
}
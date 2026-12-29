#ifndef CUSTOMIZECOMPONENTTYPEPROVIDER_H
#define CUSTOMIZECOMPONENTTYPEPROVIDER_H

#include "extensions/contracts/IComponentTypeProvider.h"

// Sample implementation of IComponentTypeProvider for a simple workflow domain.
// Declares three component types: start, process, stop.
// Used as a reference implementation and contract test fixture.
class CustomizeComponentTypeProvider : public IComponentTypeProvider
{
public:
    static constexpr const char *TypeStart    = "start";
    static constexpr const char *TypeStop     = "stop";
    static constexpr const char *TypeLoop = "control/loop";
    static constexpr const char *TypeIfElse = "control/ifelse";
    static constexpr const char *TypeAdd = "math/add";
    static constexpr const char *TypeSubtract = "math/subtract";
    static constexpr const char *TypeMultiply = "math/multiply";
    static constexpr const char *TypeDivide = "math/divide";
    static constexpr const char *TypeSqrt = "math/sqrt";
    static constexpr const char *TypeErrorHandler = "system/error_handler";
    static constexpr const char *TypeMod = "math/mod";
    static constexpr const char *TypeLessThan = "math/less_than";
    static constexpr const char *TypeLessOrEqual = "math/less_or_equal";
    static constexpr const char *TypeEqual = "math/equal";
    static constexpr const char *TypeLogicAnd = "logic/and";
    static constexpr const char *TypeSqrtGraph = "workflow/sqrt_graph";
    static constexpr const char *TypeRightTriangleLongestEdge = "workflow/right_triangle_longest_edge";
    static constexpr const char *TypePipelineIngest = "pipeline/ingest";
    static constexpr const char *TypePipelineTransform = "pipeline/transform";
    static constexpr const char *TypePipelineValidate = "pipeline/validate";
    static constexpr const char *TypePipelineExport = "pipeline/export";
    static constexpr const char *TypeOrderIntake = "order/intake";
    static constexpr const char *TypeOrderInventoryCheck = "order/inventory-check";
    static constexpr const char *TypeOrderPacking = "order/packing";
    static constexpr const char *TypeOrderShipment = "order/shipment";
    static constexpr const char *TypeOrderDelivery = "order/delivery";
    static constexpr const char *TypeOrderInventoryRecovery = "order/inventory-recovery";
    static constexpr const char *TypeOrderDeliveryRetry = "order/delivery-retry";
    static constexpr const char *TypeOrderExport = "order/export";

    QString      providerId() const override;
    QStringList  componentTypeIds() const override;

    // Descriptor keys: id, title, category, defaultWidth, defaultHeight,
    //                  defaultColor, allowIncoming, allowOutgoing.
    QVariantMap  componentTypeDescriptor(const QString &componentTypeId) const override;

    QVariantMap  defaultComponentProperties(const QString &componentTypeId) const override;
};

#endif // CUSTOMIZECOMPONENTTYPEPROVIDER_H

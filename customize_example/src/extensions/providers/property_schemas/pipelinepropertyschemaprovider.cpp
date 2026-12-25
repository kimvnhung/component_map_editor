#include "pipelinepropertyschemaprovider.h"

#include <utils/PropertySchemaHelper.h>
#include <extensions/runtime/templates/PropertySchemaTemplateAdapter.h>

namespace {
using cme::runtime::SchemaFieldSection;
using cme::runtime::SchemaFieldType;
}

QString PipelinePropertySchemaProvider::providerId() const
{
    return QStringLiteral("customize.pipeline.propertySchema");
}

QStringList PipelinePropertySchemaProvider::schemaTargets() const
{
    return {QStringLiteral("component/pipeline/ingest"),
            QStringLiteral("component/pipeline/transform"),
            QStringLiteral("component/pipeline/validate"),
            QStringLiteral("component/pipeline/export")};
}

QVariantList PipelinePropertySchemaProvider::propertySchema(const QString &targetId) const
{
    using cme::helper::property_schemas::Field;
    if (!schemaTargets().contains(targetId))
        return {};

    cme::templates::v1::PropertySchemaTemplateBundle bundle;
    bundle.set_provider_id("customize.pipeline.propertySchema");
    bundle.set_schema_version("1.0.0");
    cme::templates::v1::PropertySchemaTargetTemplate *target = bundle.add_targets();
    target->set_target_id(targetId.toStdString());
    if (targetId == QStringLiteral("component/pipeline/ingest")) {
        *target->add_entries() = Field(QStringLiteral("datasetId"))
                        .type(SchemaFieldType::String).title(QStringLiteral("Included dataset"))
                        .required().defaultValue(QStringLiteral("included-records-v1"))
                        .textField().section(SchemaFieldSection::General).order(1)
                        .hint(QStringLiteral("Deterministic dataset bundled with the example.")).build();
    } else if (targetId == QStringLiteral("component/pipeline/transform")) {
        *target->add_entries() = Field(QStringLiteral("normalizeName"))
                        .type(SchemaFieldType::Boolean).title(QStringLiteral("Normalize names"))
                        .defaultValue(true).checkbox().section(SchemaFieldSection::General).order(1).build();
    } else if (targetId == QStringLiteral("component/pipeline/validate")) {
        *target->add_entries() = Field(QStringLiteral("rejectNegativeAmounts"))
                        .type(SchemaFieldType::Boolean).title(QStringLiteral("Reject negative amounts"))
                        .defaultValue(true).checkbox().section(SchemaFieldSection::General).order(1).build();
        *target->add_entries() = Field(QStringLiteral("rejectInactiveRecords"))
                        .type(SchemaFieldType::Boolean).title(QStringLiteral("Reject inactive records"))
                        .defaultValue(true).checkbox().section(SchemaFieldSection::General).order(2).build();
    }
    return cme::runtime::templates::PropertySchemaTemplateAdapter::schemaForTarget(bundle, targetId);
}

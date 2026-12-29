#include "component_map_runtime/RecordPipelineExtension.h"

#include "pipeline_record.pb.h"

#include <tuple>

namespace cme::runtime
{
namespace
{
constexpr auto kBatchType = "cme.pipeline.v1.RecordBatch";
constexpr auto kInputKey = "records";
constexpr auto kOutputKey = "records";
constexpr auto kRejectKey = "rejects";

bool decodeBatch(const RuntimeEvent &event, cme::pipeline::v1::RecordBatch *batch)
{
    return event.messageType == QString::fromLatin1(kBatchType)
        && batch->ParseFromArray(event.payload.constData(), event.payload.size())
        && batch->schema_version() == 1;
}

RuntimeEvent outputFor(const RuntimeEvent &input, const QString &key,
                       const cme::pipeline::v1::RecordBatch &batch)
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

class PipelineHandler final : public RuntimeHandler
{
public:
    explicit PipelineHandler(QString type) : m_type(std::move(type)) {}
    QString componentType() const override { return m_type; }
    QStringList providedOutputKeys() const override
    {
        return m_type == QStringLiteral("pipeline/validate")
            ? QStringList{QString::fromLatin1(kOutputKey), QString::fromLatin1(kRejectKey)}
            : QStringList{QString::fromLatin1(kOutputKey)};
    }
    bool process(const RuntimeEvent &, QByteArray &, RuntimeEvent *, RuntimeFailure *) override
    {
        return false;
    }
    void onEvent(const RuntimeEvent &event, RuntimeContext &context,
                 RuntimeEmitter &emitter) override
    {
        cme::pipeline::v1::RecordBatch batch;
        if (!decodeBatch(event, &batch))
        {
            context.setFailure({QStringLiteral("PIPELINE_PAYLOAD_INVALID"),
                                QStringLiteral("Expected cme.pipeline.v1.RecordBatch schema version 1."),
                                event.eventId, context.componentId()});
            return;
        }
        cme::pipeline::v1::RecordBatch valid;
        valid.set_schema_version(1);
        cme::pipeline::v1::RecordBatch rejected;
        rejected.set_schema_version(1);
        if (m_type == QStringLiteral("pipeline/ingest")) {
            const QString requestedDataset = context.property(QStringLiteral("datasetId"), QStringLiteral("included-records-v1"));
            if (requestedDataset != QStringLiteral("included-records-v1")) {
                context.setFailure({QStringLiteral("PIPELINE_DATASET_UNAVAILABLE"),
                                    QStringLiteral("Included dataset is unavailable: %1").arg(requestedDataset),
                                    event.eventId, context.componentId()});
                return;
            }
            valid = std::move(batch);
        }
        else if (m_type == QStringLiteral("pipeline/transform"))
        {
            if (context.property(QStringLiteral("normalizeName"), QStringLiteral("true")) == QStringLiteral("true")) {
                for (auto &record : *batch.mutable_records()) {
                    const QString name = QString::fromStdString(record.name()).trimmed().toUpper();
                    record.set_name(name.toStdString());
                }
            }
            valid = std::move(batch);
        }
        else if (m_type == QStringLiteral("pipeline/validate"))
        {
            const bool rejectNegative = context.property(QStringLiteral("rejectNegativeAmounts"), QStringLiteral("true")) == QStringLiteral("true");
            const bool rejectInactive = context.property(QStringLiteral("rejectInactiveRecords"), QStringLiteral("true")) == QStringLiteral("true");
            for (const auto &record : batch.records())
            {
                const bool invalid = record.record_id().empty() || record.name().empty()
                    || (rejectNegative && record.amount() < 0.0) || (rejectInactive && !record.active());
                if (invalid)
                {
                    auto *out = rejected.add_records();
                    *out = record;
                    out->set_rejected(true);
                    out->set_rejection_reason((rejectNegative && record.amount() < 0.0)
                        ? "amount must be non-negative" : "record is inactive or incomplete");
                }
                else
                    *valid.add_records() = record;
            }
        }
        else
        {
            valid = std::move(batch);
        }
        const auto remember = [&context](const cme::pipeline::v1::RecordBatch &result) {
            std::string bytes;
            result.SerializeToString(&bytes);
            context.setState(QByteArray(bytes.data(), static_cast<int>(bytes.size())));
        };
        if (m_type == QStringLiteral("pipeline/validate"))
        {
            remember(valid);
            if (valid.records_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kOutputKey), valid));
            if (rejected.records_size() > 0) emitter.emitEvent(outputFor(event, QString::fromLatin1(kRejectKey), rejected));
        }
        else
        {
            remember(valid);
            emitter.emitEvent(outputFor(event, QString::fromLatin1(kOutputKey), valid));
        }
    }
private:
    QString m_type;
};

RuntimeComponentDefinition definition(const QString &type, const QString &inputPort,
                                      const QString &outputPort, bool validator = false)
{
    RuntimeComponentDefinition result;
    result.componentType = type;
    result.handlerId = type;
    result.inputMessageTypes = {QString::fromLatin1(kBatchType)};
    result.outputMessageTypes = {QString::fromLatin1(kBatchType)};
    result.outputKeys = validator
        ? QStringList{QString::fromLatin1(kOutputKey), QString::fromLatin1(kRejectKey)}
        : QStringList{QString::fromLatin1(kOutputKey)};
    auto &descriptor = result.descriptor;
    descriptor.identity = type;
    descriptor.version = QStringLiteral("1.0.0");
    descriptor.contractVersion = QStringLiteral("1.0.0");
    descriptor.sourceId = QStringLiteral("component-map.record-pipeline");
    descriptor.status = ComponentStatus::Available;
    descriptor.trustState = TrustState::Trusted;
    descriptor.title = type;
    descriptor.category = QStringLiteral("pipeline");
    descriptor.execution.mode = ExecutionMode::Builtin;
    descriptor.execution.inputRequirements = result.inputMessageTypes;
    descriptor.execution.outputGuarantees = result.outputMessageTypes;
    descriptor.execution.errorBehavior = QStringLiteral("structured");
    descriptor.ports.append({QStringLiteral("input"), QStringLiteral("input"), QString::fromLatin1(kBatchType), QStringLiteral("single"), true, inputPort, {}});
    descriptor.ports.append({QStringLiteral("output"), QStringLiteral("output"), QString::fromLatin1(kBatchType), QStringLiteral("single"), false, outputPort, {}});
    result.hasDescriptor = true;
    return result;
}
}

RuntimeExtensionPack makeRecordPipelineExtension()
{
    RuntimeExtensionPack pack;
    pack.extensionId = QStringLiteral("component-map.record-pipeline");
    pack.version = QStringLiteral("1.0.0");
    const QList<std::tuple<QString, QString, QString, bool>> entries = {
        std::make_tuple(QStringLiteral("pipeline/ingest"), QStringLiteral("input"), QStringLiteral("records-out"), false),
        std::make_tuple(QStringLiteral("pipeline/transform"), QStringLiteral("records-in"), QStringLiteral("records-out"), false),
        std::make_tuple(QStringLiteral("pipeline/validate"), QStringLiteral("records-in"), QStringLiteral("records-out"), true),
        std::make_tuple(QStringLiteral("pipeline/export"), QStringLiteral("records-in"), QStringLiteral("output"), false)};
    for (const auto &entry : entries)
    {
        const QString type = std::get<0>(entry);
        pack.components.append(definition(type, std::get<1>(entry), std::get<2>(entry), std::get<3>(entry)));
        pack.factories.insert(type, [type] { return std::make_unique<PipelineHandler>(type); });
    }
    return pack;
}
}

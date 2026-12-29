#include "WorkflowPipelineBridge.h"
#include <pipeline_record.pb.h>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include "componentmapeditormanager.h"

WorkflowPipelineBridge::WorkflowPipelineBridge(ComponentMapEditorManager *manager, QObject *parent)
    : QObject(parent), m_manager(manager) {}

bool WorkflowPipelineBridge::publishRecords(const QString &componentId, const QString &recordsJson)
{
    const auto document = QJsonDocument::fromJson(recordsJson.toUtf8());
    if (!document.isArray() || !m_manager) return false;
    cme::pipeline::v1::RecordBatch batch;
    batch.set_schema_version(1);
    for (const auto &value : document.array()) {
        if (!value.isObject()) return false;
        const auto record = value.toObject();
        auto *item = batch.add_records();
        item->set_record_id(record.value("recordId").toString().toStdString());
        item->set_name(record.value("name").toString().toStdString());
        item->set_amount(record.value("amount").toDouble());
        item->set_active(record.value("active").toBool());
    }
    std::string bytes;
    batch.SerializeToString(&bytes);
    return m_manager->publishRuntimeEvent(
        QStringLiteral("included-records-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)),
        componentId, QStringLiteral("cme.pipeline.v1.RecordBatch"),
        QByteArray(bytes.data(), static_cast<int>(bytes.size())));
}

QVariantMap WorkflowPipelineBridge::recordSummary(const QString &validComponentId,
                                                   const QString &rejectedComponentId)
{
    QVariantMap result;
    if (!m_manager) return result;
    for (const auto &pair : {qMakePair(QStringLiteral("valid"), validComponentId),
                             qMakePair(QStringLiteral("rejected"), rejectedComponentId)}) {
        const auto status = m_manager->runtimeComponentStatus(pair.second);
        if (!status.value(QStringLiteral("found")).toBool()) return {};
        cme::pipeline::v1::RecordBatch batch;
        const auto state = status.value(QStringLiteral("state")).toByteArray();
        if (!batch.ParseFromArray(state.constData(), state.size()) || batch.schema_version() != 1) return {};
        QVariantList records;
        for (const auto &record : batch.records())
            records.append(QVariantMap{{"recordId", QString::fromStdString(record.record_id())},
                                       {"name", QString::fromStdString(record.name())},
                                       {"amount", record.amount()}, {"active", record.active()},
                                       {"rejected", record.rejected()},
                                       {"reason", QString::fromStdString(record.rejection_reason())}});
        result.insert(pair.first, records);
    }
    return result;
}

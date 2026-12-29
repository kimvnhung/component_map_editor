#pragma once
#include <QObject>
#include <QVariantMap>
#include <QString>
class ComponentMapEditorManager;

class WorkflowPipelineBridge final : public QObject {
    Q_OBJECT
public:
    explicit WorkflowPipelineBridge(ComponentMapEditorManager *manager, QObject *parent = nullptr);
    Q_INVOKABLE bool publishRecords(const QString &componentId, const QString &recordsJson);
    Q_INVOKABLE QVariantMap recordSummary(const QString &validComponentId, const QString &rejectedComponentId);
private:
    ComponentMapEditorManager *m_manager;
};

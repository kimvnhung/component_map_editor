#ifndef COMPONENTMAPEDITORMANAGER_H
#define COMPONENTMAPEDITORMANAGER_H

#include "extensions/runtime/ExtensionStartupLoader.h"
#include "extensions/runtime/DynamicOptionsRegistry.h"
#include "extensions/runtime/PropertySchemaRegistry.h"
#include "extensions/runtime/TypeRegistry.h"
#include "extensions/runtime/rules/RuleBackedProviders.h"
#include "extensions/runtime/rules/RuleHotReloadService.h"
#include "extensions/runtime/rules/RuleRuntimeRegistry.h"
#include "services/ValidationService.h"
#include "services/RuntimeClient.h"
#include "component_map_runtime/GraphComponentPackageStore.h"
#include "component_map_runtime/GraphComponentPackageResolver.h"

#include <QObject>
#include <QString>

#include <QVariantList>

#include <QVariantMap>
#include <QMutex>
#include "models/LogSessionStore.h"

#include <memory>

#include <vector>
#include <QHash>
#include <QSet>

class ExtensionContractRegistry;

class IComponentTypeProvider;

class ExtensionPackBuilder;

class ComponentMapEditorManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(TypeRegistry* componentTypeRegistry READ componentTypeRegistry CONSTANT)
    Q_PROPERTY(PropertySchemaRegistry* propertySchemaRegistry READ propertySchemaRegistry CONSTANT)
    Q_PROPERTY(DynamicOptionsRegistry* dynamicOptionsRegistry READ dynamicOptionsRegistry CONSTANT)
    Q_PROPERTY(QString runtimeAddress READ runtimeAddress WRITE setRuntimeAddress NOTIFY runtimeAddressChanged)
    Q_PROPERTY(QString runtimeStatus READ runtimeStatus NOTIFY runtimeStatusChanged)
    Q_PROPERTY(QString runtimeActiveGraphVersion READ runtimeActiveGraphVersion NOTIFY runtimeStatusChanged)
    Q_PROPERTY(QString runtimeLastError READ runtimeLastError NOTIFY runtimeStatusChanged)
    Q_PROPERTY(QString runtimeChannelState READ runtimeChannelState NOTIFY runtimeStatusChanged)
    Q_PROPERTY(bool runtimeConnected READ runtimeConnected NOTIFY runtimeStatusChanged)
    Q_PROPERTY(bool deploymentInProgress READ deploymentInProgress NOTIFY deploymentInProgressChanged)
    Q_PROPERTY(QVariantList logRecords READ logRecords NOTIFY logRecordsChanged)
    Q_PROPERTY(QVariantList runtimeEventHistoryRecords READ runtimeEventHistoryRecords NOTIFY runtimeEventHistoryRecordsChanged)
    Q_PROPERTY(QVariantList runtimeRejectionRecords READ runtimeRejectionRecords NOTIFY runtimeRejectionRecordsChanged)
    Q_PROPERTY(QVariantMap runtimeComponentStatuses READ runtimeComponentStatuses NOTIFY runtimeComponentStatusesChanged)
    // Values: disconnected, connecting, synchronizing, live, degraded, stopping.
    Q_PROPERTY(QString runtimeStreamState READ runtimeStreamState NOTIFY runtimeStreamStateChanged)
public:
    ComponentMapEditorManager(QObject *parent = nullptr);
    explicit ComponentMapEditorManager(const QString &packageStorePath, QObject *parent = nullptr);

    ~ComponentMapEditorManager();

    TypeRegistry *componentTypeRegistry() const { return m_componentTypeRegistry; }
    PropertySchemaRegistry *propertySchemaRegistry() const { return m_propertySchemaRegistry; }
    DynamicOptionsRegistry *dynamicOptionsRegistry() const { return m_dynamicOptionsRegistry; }

    QString runtimeAddress() const;
    void setRuntimeAddress(const QString &address);
    cme::editor::RuntimeClient *runtimeClient() const { return m_runtimeClient.get(); }

    QString runtimeStatus() const { return m_runtimeStatus; }
    QString runtimeActiveGraphVersion() const { return m_runtimeActiveGraphVersion; }
    QString runtimeLastError() const { return m_runtimeLastError; }
    QString runtimeChannelState() const;
    bool runtimeConnected() const;
    QString runtimeStreamState() const { return m_runtimeStreamState; }
    bool deploymentInProgress() const { return m_deploymentInProgress; }

    Q_INVOKABLE bool reconnectRuntime();
public:
    Q_INVOKABLE void reloadComponentTypes();
    Q_INVOKABLE bool refreshRuntimeCatalog();

    // Explicit refresh preserves the request/response compatibility API; runtime panels
    // consume the shared streamed model and must not create their own observation loops.
    Q_INVOKABLE bool refreshRuntimeStatus();
    QVariantList runtimeCatalog() const { return m_runtimeCatalog; }
    QVariantList runtimeEventHistoryRecords() const { return m_runtimeEventHistoryRecords; }
    QVariantList runtimeRejectionRecords() const { return m_runtimeRejectionRecords; }
    QVariantMap runtimeComponentStatuses() const { return m_runtimeComponentStatuses; }
    Q_INVOKABLE bool deployAndActivate(GraphModel *graph, const QString &graphVersion);
    Q_INVOKABLE bool startRuntime();
    Q_INVOKABLE bool stopRuntime();
    Q_INVOKABLE void clearPackageDeploymentPins();
    Q_INVOKABLE bool publishRuntimeEvent(const QString &eventId, const QString &componentId,
                                         const QString &messageType, const QByteArray &payload);
    Q_INVOKABLE QVariantMap runtimeComponentStatus(const QString &componentId);
    Q_INVOKABLE QVariantList runtimeEventHistory(int limit = 50);
    Q_INVOKABLE QVariantList runtimeLogs(int limit = 50);
    QVariantList logRecords() const { return m_logStore.records(); }
    Q_INVOKABLE QVariantList filteredLogRecords(const QStringList &levels = {}, const QString &keyword = {}) const;
    Q_INVOKABLE void clearLogRecords();
    Q_INVOKABLE QVariantList runtimeRejections(int limit = 50);
    Q_INVOKABLE bool configureGraphComponentPackageStore(const QString &filePath);
    Q_INVOKABLE bool publishGraphComponentPackage(const QByteArray &packageBytes);
    Q_INVOKABLE bool publishGraphComponentCatalog(const QString &catalogId, const QVariantList &packageBytes);
    Q_INVOKABLE QVariantList graphComponentCatalog(const QString &catalogId) const;
    Q_INVOKABLE QByteArray exportGraphComponentPackage(const QString &identity, const QString &version);
    Q_INVOKABLE bool importGraphComponentPackage(const QByteArray &packageBytes);
    Q_INVOKABLE QByteArray exportGraphComponentPackageForVersion(const QString &identity,
                                                                 const QString &version);
    Q_INVOKABLE QVariantList resolveGraphComponentPackages(const QString &identity, const QString &versionOrLatest);
    Q_INVOKABLE QStringList packageLatestChanges() const { return m_packageStore.latestChanges(); }
    Q_INVOKABLE QStringList takePackageLatestChanges();

    void setExtensionContractRegistry(std::unique_ptr<ExtensionContractRegistry> registry);
    void setRuleFilePath(const QString &filePath);
    void setManifestDirectory(const QString &dirPath);
    void registerPackFactoryEntry(PackFactoryEntry entry);

signals:
    void runtimeAddressChanged();
    void runtimeStatusChanged();
    void runtimeEventReceived();
    void runtimeEventHistoryRecordsChanged();
    void runtimeRejectionRecordsChanged();
    void runtimeComponentStatusesChanged();
    void runtimeStreamStateChanged();
    void deploymentInProgressChanged();
    void logRecordsChanged();

private:
    void applyRuntimeEvent(const cme::runtime::v1::RuntimeEventEnvelope &event);
    void applyRuntimeSnapshot(const cme::runtime::v1::RuntimeEventSnapshot &snapshot);
    std::unique_ptr<ExtensionContractRegistry> m_extensionContracts{nullptr};

    ExtensionStartupLoader *m_extensionStartupLoader = nullptr;

    TypeRegistry *m_componentTypeRegistry = nullptr;
    PropertySchemaRegistry *m_propertySchemaRegistry = nullptr;
    DynamicOptionsRegistry *m_dynamicOptionsRegistry = nullptr;
    std::unique_ptr<cme::editor::RuntimeClient> m_runtimeClient{};

    QString m_runtimeStatus{QStringLiteral("unknown")};
    QString m_runtimeActiveGraphVersion{};
    QString m_runtimeLastError{};
    QString m_runtimeStreamState{QStringLiteral("connecting")};
    QVariantList m_runtimeCatalog;
    QVariantList m_runtimeEventHistoryRecords;
    QVariantList m_runtimeRejectionRecords;
    QVariantMap m_runtimeComponentStatuses;
    bool m_deploymentInProgress = false;
    LogSessionStore m_logStore;
    LogSinkId m_logSinkId = 0;
    uint64_t m_lastRuntimeStreamSequence = 0;
    QSet<QString> m_runtimeEventIds;

    cme::runtime::GraphComponentPackageStore m_packageStore;
    QHash<QString, QString> m_packageDeploymentPins;
    QHash<QString, QString> m_pendingPackageVersions;
    QString m_manifestDir;
    QString m_ruleFilePath;
    RuleHotReloadService *m_ruleHotReloadService = nullptr;
    RuleRuntimeRegistry ruleRegistry;
    RuleBackedConnectionPolicyProvider compiledConnectionPolicy{&ruleRegistry};
    RuleBackedValidationProvider compiledValidation{&ruleRegistry};
};


class ComponentMapEditorManagerBuilder
{
public:
    ComponentMapEditorManagerBuilder();
    ~ComponentMapEditorManagerBuilder();

    ComponentMapEditorManagerBuilder &withExtensionContractRegistry(std::unique_ptr<ExtensionContractRegistry> registry);
    ComponentMapEditorManagerBuilder &withRuleFilePath(const QString &filePath);
    ComponentMapEditorManagerBuilder &withManifestDirectory(const QString &dirPath);
    ComponentMapEditorManagerBuilder &withPackFactoryEntry(std::unique_ptr<PackFactoryEntry> entry);

    std::unique_ptr<ComponentMapEditorManager> build();
private:
    std::unique_ptr<ExtensionContractRegistry> m_extensionContracts{nullptr};
    QString m_ruleFilePath{""};
    QString m_manifestDir{""};
    std::vector<std::unique_ptr<PackFactoryEntry>> m_packFactoryEntries;
    std::unique_ptr<ComponentMapEditorManager> m_manager{nullptr};
};


#endif // COMPONENTMAPEDITORMANAGER_H

#ifndef RUNTIMECLIENT_H
#define RUNTIMECLIENT_H

#include <QByteArray>
#include <QString>

#include <component.pb.h>
#include <deployment.pb.h>
#include <validation.pb.h>
#include <QVariantList>
#include <QVariantMap>
#include <control.grpc.pb.h>
#include <event.grpc.pb.h>
#include <query.grpc.pb.h>
#include <grpcpp/grpcpp.h>

#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <base_log.h>
#include <memory>

namespace cme::editor
{

enum class RuntimeChannelState
{
    Idle,
    Connecting,
    Ready,
    TransientFailure,
    Shutdown,
    Unknown
};

QString runtimeChannelStateName(RuntimeChannelState state);

class RuntimeCancellation
{
public:
    void cancel() { m_cancelled = true; }
    bool isCancelled() const { return m_cancelled; }
private:
    bool m_cancelled = false;
};

class RuntimeClient
{
public:
    explicit RuntimeClient(const QString &address = QStringLiteral("127.0.0.1:50051"));
    ~RuntimeClient();

    QString address() const;
    void setAddress(const QString &address);
    int timeoutMs() const { return m_timeoutMs; }
    void setTimeoutMs(int timeoutMs);
    QString expectedProtocolVersion() const { return m_expectedProtocolVersion; }
    void setExpectedProtocolVersion(const QString &version);
    RuntimeChannelState channelState() const;
    bool reconnect(QString *error = nullptr) const;
    void cancelPendingCalls() const;
    QString lastError() const { return m_lastError; }

    bool deployGraph(const cme::runtime::v1::DeploymentGraph &graph,
                     cme::runtime::v1::ControlResponse *response = nullptr,
                     QString *error = nullptr) const;
    static QVariantMap deploymentValidationIssueMap(
        const cme::runtime::v1::DeploymentValidationIssue &issue);
    static QVariantList deploymentValidationIssues(
        const cme::runtime::v1::DeploymentValidationResult &result);
    static QString stableDiagnosticCode(const QString &code);

    static QVariantMap validationIssueMap(const cme::ValidationIssue &issue);
    static QVariantList validationIssues(const cme::GraphValidationResult &result);
    static QString componentPathFromFieldPath(const QString &fieldPath);
    static QString propertyPathFromFieldPath(const QString &fieldPath);
    static QString portPathFromFieldPath(const QString &fieldPath);
    static QVariantMap enrichValidationIssue(const QVariantMap &issue);
    bool activateGraph(const QString &graphVersion,
                       cme::runtime::v1::ControlResponse *response = nullptr,
                       QString *error = nullptr) const;
    bool startRuntime(cme::runtime::v1::ControlResponse *response = nullptr,
                      QString *error = nullptr) const;
    bool stopRuntime(cme::runtime::v1::ControlResponse *response = nullptr,
                     QString *error = nullptr) const;
    bool runtimeStatus(cme::runtime::v1::RuntimeStatusResponse *response,
                       QString *error = nullptr) const;
    bool publishEvent(const cme::runtime::v1::PublishEventRequest &request,
                      cme::runtime::v1::PublishEventResponse *response = nullptr,
                      QString *error = nullptr) const;
    bool componentStatus(const QString &componentId,
                         cme::runtime::v1::ComponentStatusResponse *response,
                         QString *error = nullptr) const;
    bool componentCatalog(const QString &identityFilter,
                          const QString &sourceFilter,
                          const QString &statusFilter,
                          cme::runtime::v1::ComponentCatalogResponse *response,
                          QString *error = nullptr) const;
    static QVariantMap componentDescriptorMap(const cme::ComponentDescriptor &descriptor);
    static QVariantList componentDescriptorMaps(const cme::runtime::v1::ComponentCatalogResponse &response);
    bool componentCatalog(const QString &identityFilter,
                          const QString &sourceFilter,
                          const QString &statusFilter,
                          QVariantList *descriptors,
                          QString *error = nullptr) const;
    bool componentCatalog(const cme::runtime::v1::ComponentCatalogRequest &request,
                          cme::runtime::v1::ComponentCatalogResponse *response,
                          QString *error = nullptr) const;
    bool eventHistory(int limit,
                      cme::runtime::v1::EventHistoryResponse *response,
                      QString *error = nullptr) const;
    bool discoveryLifecycle(
        const cme::runtime::v1::ComponentDiscoveryLifecycleQuery &query,
        cme::runtime::v1::ComponentDiscoveryLifecycleResponse *response,
        QString *error = nullptr) const;
    static QVariantMap discoveryLifecycleEventMap(
        const cme::runtime::v1::ComponentDiscoveryLifecycleEvent &event);
    static QVariantList discoveryLifecycleEventMaps(
        const cme::runtime::v1::ComponentDiscoveryLifecycleResponse &response);
    bool runtimeLogs(int limit,
                     cme::runtime::v1::RuntimeLogsResponse *response,
                     QString *error = nullptr) const;
    using RuntimeLogCallback = std::function<void(const LogRecord &)>;
    bool subscribeRuntimeLogs(RuntimeLogCallback callback, QString *error = nullptr) const;
    void stopRuntimeLogSubscription() const;

    using RuntimeEventCallback = std::function<void(const cme::runtime::v1::RuntimeEventEnvelope &)>;
    // Owns one reader; reconnects with bounded exponential delay until cancelled,
    // requesting a fresh snapshot on each subscription. stopRuntimeEventSubscription joins it.
    bool subscribeRuntimeEvents(RuntimeEventCallback callback, QString *error = nullptr) const;
    bool requestRuntimeSnapshot(QString *error = nullptr) const;
    void stopRuntimeEventSubscription() const;
    bool rejections(int limit,
                    cme::runtime::v1::RejectionsResponse *response,
                    QString *error = nullptr) const;

private:
    void rebuildStubs() const;
    void configureContext(grpc::ClientContext *context) const;
    bool checkAddress(QString *error) const;
    // Reports each non-cancelled transport failure through the existing centralized
    // log sink while preserving the caller-facing error text.
    bool checkRpc(const grpc::Status &status, const QString &operation, QString *error) const;
    // Deliberate subscription cancellation is normal lifecycle control, not a
    // user-visible gRPC error.
    static void reportGrpcFailure(const grpc::Status &status, const QString &operation);
    static bool checkApplication(bool success, const QString &code,
                                 const QString &message, QString *error);
    bool checkProtocol(const QString &actual, QString *error) const;

    QString m_address;
    int m_timeoutMs = 5000;
    QString m_expectedProtocolVersion = QStringLiteral("1.0");
    mutable QString m_lastError;
    mutable std::shared_ptr<grpc::Channel> m_channel;
    mutable std::unique_ptr<cme::runtime::v1::RuntimeControl::Stub> m_control;
    mutable std::unique_ptr<cme::runtime::v1::RuntimeEvents::Stub> m_events;
    mutable std::unique_ptr<cme::runtime::v1::RuntimeQuery::Stub> m_query;
    mutable std::shared_ptr<std::atomic_bool> m_logSubscriptionCancelled;
    mutable std::shared_ptr<grpc::ClientContext> m_logSubscriptionContext;
    mutable std::thread m_logSubscriptionThread;
    mutable std::mutex m_logSubscriptionMutex;
    mutable std::shared_ptr<std::atomic_bool> m_runtimeEventSubscriptionCancelled;
    mutable std::shared_ptr<grpc::ClientContext> m_runtimeEventSubscriptionContext;
    mutable std::thread m_runtimeEventSubscriptionThread;
    mutable std::mutex m_runtimeEventSubscriptionMutex;
    mutable RuntimeEventCallback m_runtimeEventCallback;
};

} // namespace cme::editor

#endif // RUNTIMECLIENT_H

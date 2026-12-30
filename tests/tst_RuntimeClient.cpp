#include <QtTest>
#include <QMutex>
#include <QWaitCondition>

#include <control.grpc.pb.h>
#include <event.grpc.pb.h>
#include <query.grpc.pb.h>
#include <grpcpp/grpcpp.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "RuntimeClient.h"

namespace
{

class FakeControl final : public cme::runtime::v1::RuntimeControl::Service
{
public:
    grpc::Status DeployGraph(grpc::ServerContext *, const cme::runtime::v1::DeployGraphRequest *request,
                             cme::runtime::v1::ControlResponse *response) override
    {
        deployedVersion = QString::fromStdString(request->graph().graph_version());
        response->set_success(true);
        return grpc::Status::OK;
    }

    grpc::Status ActivateGraph(grpc::ServerContext *, const cme::runtime::v1::ActivateGraphRequest *request,
                               cme::runtime::v1::ControlResponse *response) override
    {
        activatedVersion = QString::fromStdString(request->graph_version());
        response->set_success(true);
        return grpc::Status::OK;
    }

    grpc::Status StartRuntime(grpc::ServerContext *, const cme::runtime::v1::EmptyRequest *,
                              cme::runtime::v1::ControlResponse *response) override
    {
        response->set_success(true);
        response->set_status(cme::runtime::v1::RUNTIME_STATUS_RUNNING);
        return grpc::Status::OK;
    }

    grpc::Status StopRuntime(grpc::ServerContext *, const cme::runtime::v1::EmptyRequest *,
                             cme::runtime::v1::ControlResponse *response) override
    {
        response->set_success(true);
        response->set_status(cme::runtime::v1::RUNTIME_STATUS_STOPPED);
        return grpc::Status::OK;
    }

    grpc::Status GetRuntimeStatus(grpc::ServerContext *, const cme::runtime::v1::RuntimeStatusRequest *,
                                  cme::runtime::v1::RuntimeStatusResponse *response) override
    {
        if (failRuntimeStatus)
            return grpc::Status(grpc::StatusCode::UNAVAILABLE, runtimeStatusError.toStdString());
        response->set_success(true);
        response->set_runtime_id("fake-runtime");
        response->set_graph_version("v1");
        response->set_status(cme::runtime::v1::RUNTIME_STATUS_RUNNING);
        return grpc::Status::OK;
    }

    QString deployedVersion;
    QString activatedVersion;
    bool failRuntimeStatus = false;
    QString runtimeStatusError = QStringLiteral("runtime unavailable");
};

class FakeEvents final : public cme::runtime::v1::RuntimeEvents::Service
{
public:
    grpc::Status PublishEvent(grpc::ServerContext *, const cme::runtime::v1::PublishEventRequest *request,
                              cme::runtime::v1::PublishEventResponse *response) override
    {
        eventId = QString::fromStdString(request->event_id());
        response->set_accepted(true);
        return grpc::Status::OK;
    }

    grpc::Status SubscribeRuntimeLogs(
        grpc::ServerContext *,
        const cme::runtime::v1::LogSubscriptionRequest *,
        grpc::ServerWriter<cme::runtime::v1::RuntimeLogRecord> *) override
    {
        if (failLogSubscription)
            return grpc::Status(grpc::StatusCode::UNAVAILABLE, "log stream unavailable");
        return grpc::Status::OK;
    }

    grpc::Status SubscribeRuntimeEvents(
        grpc::ServerContext *context,
        const cme::runtime::v1::RuntimeEventSubscriptionRequest *request,
        grpc::ServerWriter<cme::runtime::v1::RuntimeEventEnvelope> *writer) override
    {
        const int subscription = ++subscriptionCount;
        if (request->force_fresh_snapshot())
            ++freshSnapshotCount;
        if (eventFailuresRemaining > 0) {
            --eventFailuresRemaining;
            return grpc::Status(grpc::StatusCode::UNAVAILABLE, "event stream unavailable");
        }
        if (!request->requested_snapshot())
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "snapshot required");
        cme::runtime::v1::RuntimeEventEnvelope snapshot;
        snapshot.set_contract_version("1.0");
        snapshot.set_stream_sequence(subscription);
        snapshot.set_event_id("snapshot-" + std::to_string(subscription));
        snapshot.set_event_type(cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT);
        snapshot.mutable_snapshot()->mutable_runtime_status()->set_runtime_id("fake-runtime");
        if (!writer->Write(snapshot))
            return grpc::Status::OK;
        while (!context->IsCancelled())
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return grpc::Status::OK;
    }

    QString eventId;
    std::atomic_int subscriptionCount{0};
    std::atomic_int freshSnapshotCount{0};
    std::atomic_int eventFailuresRemaining{0};
    bool failLogSubscription = false;
};

class FakeQuery final : public cme::runtime::v1::RuntimeQuery::Service
{
public:
    grpc::Status GetComponentStatus(grpc::ServerContext *, const cme::runtime::v1::ComponentStatusRequest *,
                                    cme::runtime::v1::ComponentStatusResponse *response) override
    {
        response->set_found(true);
        response->set_component_id("component-1");
        return grpc::Status::OK;
    }

    grpc::Status ListComponentDiscoveryLifecycle(
        grpc::ServerContext *,
        const cme::runtime::v1::ComponentDiscoveryLifecycleRequest *request,
        cme::runtime::v1::ComponentDiscoveryLifecycleResponse *response) override
    {
        receivedSource = QString::fromStdString(request->query().source_id());
        auto *event = response->mutable_history()->add_events();
        event->set_event_id("discovery-1");
        event->set_source_id("network.source");
        event->set_component_identity("runtime.transform");
        event->set_version("2.1.0");
        event->set_kind("unavailable");
        event->set_status("unavailable");
        event->set_occurred_at_unix_ms(1234);
        event->set_contract_version("1.0");
        auto *diagnostic = event->add_diagnostics();
        diagnostic->set_code("source-timeout");
        diagnostic->set_message("Source timed out.");
        diagnostic->set_retryable(true);
        response->mutable_history()->set_next_page_token("10");
        return grpc::Status::OK;
    }

    grpc::Status ListEventHistory(grpc::ServerContext *, const cme::runtime::v1::QueryRequest *,
                                  cme::runtime::v1::EventHistoryResponse *response) override
    {
        response->add_items()->set_event_id("event-1");
        return grpc::Status::OK;
    }

    QString receivedSource;

    grpc::Status ListRuntimeLogs(grpc::ServerContext *, const cme::runtime::v1::QueryRequest *,
                                 cme::runtime::v1::RuntimeLogsResponse *response) override
    {
        response->add_items()->set_code("RUNTIME_OK");
        return grpc::Status::OK;
    }

    grpc::Status ListRejections(grpc::ServerContext *, const cme::runtime::v1::QueryRequest *,
                                cme::runtime::v1::RejectionsResponse *response) override
    {
        response->add_items()->set_reason_code("NONE");
        return grpc::Status::OK;
    }
};

class FakeServer
{
public:
    FakeServer()
    {
        builder.AddListeningPort("127.0.0.1:0", grpc::InsecureServerCredentials(), &port);
        builder.RegisterService(&control);
        builder.RegisterService(&events);
        builder.RegisterService(&query);
        server = builder.BuildAndStart();
    }

    ~FakeServer()
    {
        if (server)
            server->Shutdown();
    }

    QString address() const { return QStringLiteral("127.0.0.1:%1").arg(port); }

    grpc::ServerBuilder builder;
    int port = 0;
    std::unique_ptr<grpc::Server> server;
    FakeControl control;
    FakeEvents events;
    FakeQuery query;
};

} // namespace

class RuntimeClientTests : public QObject
{
    Q_OBJECT

private slots:
    void callsControlEventAndQueryServices();
    void reportsInvalidConfiguration();
    void mapsDeploymentDiagnosticsWithStablePaths();
    void normalizesDiagnosticCodes();
    void mapsDiscoveryLifecycleEvents();
    void unifiedStreamDeliversSnapshotAndCancels();
    void logsUnaryGrpcFailureThroughCentralSink();
    void logsFallbackForEmptyGrpcStatusMessage();
    void logsRuntimeLogStreamFailure();
    void logsRuntimeEventStreamFailureAndReconnects();
    void excludesIntentionalStreamCancellation();
};

void RuntimeClientTests::unifiedStreamDeliversSnapshotAndCancels()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    cme::editor::RuntimeClient client(server.address());
    QMutex mutex;
    QWaitCondition received;
    bool sawSnapshot = false;
    QString runtimeId;
    QString error;
    QVERIFY(client.subscribeRuntimeEvents([&](const cme::runtime::v1::RuntimeEventEnvelope &event) {
        QMutexLocker lock(&mutex);
        if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT) {
            sawSnapshot = true;
            runtimeId = QString::fromStdString(event.snapshot().runtime_status().runtime_id());
            received.wakeAll();
        }
    }, &error));
    {
        QMutexLocker lock(&mutex);
        QVERIFY(received.wait(&mutex, 2000) && sawSnapshot);
    }
    QCOMPARE(runtimeId, QStringLiteral("fake-runtime"));
    QVERIFY(client.requestRuntimeSnapshot(&error));
    QCOMPARE(server.events.freshSnapshotCount.load(), 1);
    QCOMPARE(server.events.subscriptionCount.load(), 2);
    client.stopRuntimeEventSubscription();
    QVERIFY(server.events.subscriptionCount.load() >= 1);
}

void RuntimeClientTests::logsUnaryGrpcFailureThroughCentralSink()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    server.control.failRuntimeStatus = true;
    server.control.runtimeStatusError = QStringLiteral("runtime unavailable");

    QList<LogRecord> records;
    const auto sink = log_add_sink([&records](const LogRecord &record) { records.append(record); });
    cme::editor::RuntimeClient client(server.address());
    cme::runtime::v1::RuntimeStatusResponse response;
    QString error;
    QVERIFY(!client.runtimeStatus(&response, &error));
    log_remove_sink(sink);

    QCOMPARE(records.size(), 1);
    QCOMPARE(QString::fromStdString(records.first().level), QStringLiteral("error"));
    QCOMPARE(QString::fromStdString(records.first().source), QStringLiteral("editor"));
    QCOMPARE(QString::fromStdString(records.first().code), QStringLiteral("GRPC_14"));
    QVERIFY(QString::fromStdString(records.first().context).contains(QStringLiteral("RuntimeControl.GetRuntimeStatus")));
    QCOMPARE(QString::fromStdString(records.first().message), QStringLiteral("runtime unavailable"));
    QVERIFY(error.contains(QStringLiteral("Runtime RPC failed (14)")));
}

void RuntimeClientTests::logsFallbackForEmptyGrpcStatusMessage()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    server.control.failRuntimeStatus = true;
    server.control.runtimeStatusError = QStringLiteral("   ");

    QList<LogRecord> records;
    const auto sink = log_add_sink([&records](const LogRecord &record) { records.append(record); });
    cme::editor::RuntimeClient client(server.address());
    cme::runtime::v1::RuntimeStatusResponse response;
    QString error;
    QVERIFY(!client.runtimeStatus(&response, &error));
    log_remove_sink(sink);

    QCOMPARE(records.size(), 1);
    QCOMPARE(QString::fromStdString(records.first().message), QStringLiteral("gRPC request failed"));
    QVERIFY(error.contains(QStringLiteral("gRPC request failed")));
}

void RuntimeClientTests::logsRuntimeLogStreamFailure()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    server.events.failLogSubscription = true;

    QList<LogRecord> records;
    const auto sink = log_add_sink([&records](const LogRecord &record) { records.append(record); });
    cme::editor::RuntimeClient client(server.address());
    QString error;
    QVERIFY(client.subscribeRuntimeLogs([](const LogRecord &) {}, &error));
    QTRY_COMPARE_WITH_TIMEOUT(records.size(), 1, 2000);
    client.stopRuntimeLogSubscription();
    log_remove_sink(sink);

    QCOMPARE(QString::fromStdString(records.first().code), QStringLiteral("GRPC_14"));
    QVERIFY(QString::fromStdString(records.first().context).contains(
        QStringLiteral("RuntimeEvents.SubscribeRuntimeLogs")));
    QCOMPARE(QString::fromStdString(records.first().message), QStringLiteral("log stream unavailable"));
}

void RuntimeClientTests::logsRuntimeEventStreamFailureAndReconnects()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    server.events.eventFailuresRemaining = 2;

    QList<LogRecord> records;
    const auto sink = log_add_sink([&records](const LogRecord &record) { records.append(record); });
    cme::editor::RuntimeClient client(server.address());
    QMutex mutex;
    QWaitCondition received;
    int snapshots = 0;
    QString error;
    QVERIFY(client.subscribeRuntimeEvents([&](const cme::runtime::v1::RuntimeEventEnvelope &event) {
        if (event.event_type() == cme::runtime::v1::RUNTIME_EVENT_TYPE_SNAPSHOT) {
            QMutexLocker lock(&mutex);
            ++snapshots;
            received.wakeAll();
        }
    }, &error));
    QTRY_COMPARE_WITH_TIMEOUT(records.size(), 2, 4000);
    {
        QMutexLocker lock(&mutex);
        QVERIFY(received.wait(&mutex, 4000) && snapshots >= 1);
    }
    client.stopRuntimeEventSubscription();
    log_remove_sink(sink);

    QCOMPARE(QString::fromStdString(records.at(0).code), QStringLiteral("GRPC_14"));
    QCOMPARE(QString::fromStdString(records.at(1).code), QStringLiteral("GRPC_14"));
    QVERIFY(QString::fromStdString(records.first().context).contains(
        QStringLiteral("RuntimeEvents.SubscribeRuntimeEvents")));
    QCOMPARE(QString::fromStdString(records.first().message), QStringLiteral("event stream unavailable"));
    QVERIFY(server.events.subscriptionCount.load() >= 2);
    QTRY_COMPARE_WITH_TIMEOUT(records.size(), 2, 4000);
}

void RuntimeClientTests::excludesIntentionalStreamCancellation()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);

    QList<LogRecord> records;
    const auto sink = log_add_sink([&records](const LogRecord &record) { records.append(record); });
    {
        cme::editor::RuntimeClient client(server.address());
        QString error;
        QVERIFY(client.subscribeRuntimeEvents([](const cme::runtime::v1::RuntimeEventEnvelope &) {}, &error));
        QTest::qWait(100);
        client.stopRuntimeEventSubscription();
    }
    log_remove_sink(sink);

    QCOMPARE(records.size(), 0);
}

void RuntimeClientTests::mapsDiscoveryLifecycleEvents()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);
    cme::editor::RuntimeClient client(server.address());
    cme::runtime::v1::ComponentDiscoveryLifecycleQuery query;
    query.set_source_id("network.source");
    query.set_component_identity("runtime.transform");
    query.set_limit(10);
    cme::runtime::v1::ComponentDiscoveryLifecycleResponse response;
    QString error;
    QVERIFY2(client.discoveryLifecycle(query, &response, &error), qPrintable(error));
    QCOMPARE(server.query.receivedSource, QStringLiteral("network.source"));
    const auto mapped = cme::editor::RuntimeClient::discoveryLifecycleEventMaps(response);
    QCOMPARE(mapped.size(), 1);
    const auto item = mapped.first().toMap();
    QCOMPARE(item.value(QStringLiteral("componentIdentity")).toString(),
             QStringLiteral("runtime.transform"));
    QCOMPARE(item.value(QStringLiteral("componentVersion")).toString(), QStringLiteral("2.1.0"));
    QCOMPARE(item.value(QStringLiteral("kind")).toString(), QStringLiteral("unavailable"));
    QCOMPARE(item.value(QStringLiteral("diagnostics")).toList().size(), 1);
}

void RuntimeClientTests::mapsDeploymentDiagnosticsWithStablePaths()
{
    cme::runtime::v1::DeploymentValidationResult result;
    auto *issue = result.add_issues();
    issue->set_code("required_property_missing");
    issue->set_severity(cme::runtime::v1::DEPLOYMENT_VALIDATION_SEVERITY_ERROR);
    issue->set_field_path("components[2].properties.mode");
    issue->set_message("Mode is required.");
    issue->set_component_identity("runtime.transform");
    issue->set_component_version("2.1.0");

    const QVariantList mapped = cme::editor::RuntimeClient::deploymentValidationIssues(result);
    QCOMPARE(mapped.size(), 1);
    const QVariantMap issueMap = mapped.first().toMap();
    QCOMPARE(issueMap.value(QStringLiteral("code")).toString(),
             QStringLiteral("REQUIRED_PROPERTY_MISSING"));
    QCOMPARE(issueMap.value(QStringLiteral("fieldPath")).toString(),
             QStringLiteral("components[2].properties.mode"));
    QCOMPARE(issueMap.value(QStringLiteral("propertyPath")).toString(), QStringLiteral("mode"));
    QCOMPARE(issueMap.value(QStringLiteral("componentIdentity")).toString(),
             QStringLiteral("runtime.transform"));
    QCOMPARE(issueMap.value(QStringLiteral("componentVersion")).toString(),
             QStringLiteral("2.1.0"));
}

void RuntimeClientTests::normalizesDiagnosticCodes()
{
    QCOMPARE(cme::editor::RuntimeClient::stableDiagnosticCode(
                 QStringLiteral("component-port/type mismatch")),
             QStringLiteral("COMPONENT_PORT_TYPE_MISMATCH"));
    QCOMPARE(cme::editor::RuntimeClient::componentPathFromFieldPath(
                 QStringLiteral("components[4].ports.input")),
             QStringLiteral("components[4]"));
    QCOMPARE(cme::editor::RuntimeClient::portPathFromFieldPath(
                 QStringLiteral("components[4].ports.input")),
             QStringLiteral("input"));
}



void RuntimeClientTests::callsControlEventAndQueryServices()
{
    FakeServer server;
    QVERIFY(server.server != nullptr);

    cme::editor::RuntimeClient client(server.address());
    cme::runtime::v1::DeploymentGraph graph;
    graph.set_graph_version("v1");
    cme::runtime::v1::ControlResponse controlResponse;
    QString error;
    QVERIFY2(client.deployGraph(graph, &controlResponse, &error), qPrintable(error));
    QCOMPARE(server.control.deployedVersion, QStringLiteral("v1"));

    QVERIFY2(client.activateGraph(QStringLiteral("v1"), &controlResponse, &error), qPrintable(error));
    QCOMPARE(server.control.activatedVersion, QStringLiteral("v1"));
    QVERIFY2(client.startRuntime(&controlResponse, &error), qPrintable(error));
    QVERIFY2(client.stopRuntime(&controlResponse, &error), qPrintable(error));

    cme::runtime::v1::RuntimeStatusResponse status;
    QVERIFY2(client.runtimeStatus(&status, &error), qPrintable(error));
    QCOMPARE(QString::fromStdString(status.runtime_id()), QStringLiteral("fake-runtime"));

    cme::runtime::v1::PublishEventRequest event;
    event.set_event_id("event-1");
    cme::runtime::v1::PublishEventResponse eventResponse;
    QVERIFY2(client.publishEvent(event, &eventResponse, &error), qPrintable(error));
    QCOMPARE(server.events.eventId, QStringLiteral("event-1"));

    cme::runtime::v1::ComponentStatusResponse component;
    QVERIFY2(client.componentStatus(QStringLiteral("component-1"), &component, &error), qPrintable(error));
    QVERIFY(component.found());

    cme::runtime::v1::EventHistoryResponse history;
    QVERIFY2(client.eventHistory(10, &history, &error), qPrintable(error));
    QCOMPARE(history.items_size(), 1);

    cme::runtime::v1::RuntimeLogsResponse logs;
    QVERIFY2(client.runtimeLogs(10, &logs, &error), qPrintable(error));
    QCOMPARE(logs.items_size(), 1);

    cme::runtime::v1::RejectionsResponse rejections;
    QVERIFY2(client.rejections(10, &rejections, &error), qPrintable(error));
    QCOMPARE(rejections.items_size(), 1);
}

void RuntimeClientTests::reportsInvalidConfiguration()
{
    cme::editor::RuntimeClient client{QString()};
    QString error;
    QVERIFY(!client.runtimeStatus(nullptr, &error));
    QVERIFY(error.contains(QStringLiteral("response")));

    cme::runtime::v1::RuntimeStatusResponse response;
    QVERIFY(!client.runtimeStatus(&response, &error));
    QVERIFY(error.contains(QStringLiteral("address")));
}

QTEST_MAIN(RuntimeClientTests)
#include "tst_RuntimeClient.moc"

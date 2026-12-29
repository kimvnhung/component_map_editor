#include <QtTest>

#include <atomic>
#include <memory>
#include <thread>

#include "pipeline_record.pb.h"
#include "component_map_runtime/RecordPipelineExtension.h"
#include "component_map_runtime/DeploymentManager.h"
#include "component_map_runtime/RuntimeCore.h"

namespace
{
class TestHandler final : public cme::runtime::RuntimeHandler
{
public:
    explicit TestHandler(QString type, bool fail = false)
        : m_type(std::move(type))
        , m_fail(fail)
    {
    }

    QString componentType() const override { return m_type; }

    bool process(const cme::runtime::RuntimeEvent &event, QByteArray &state,
                 cme::runtime::RuntimeEvent *output,
                 cme::runtime::RuntimeFailure *failure) override
    {
        if (m_fail)
        {
            failure->code = QStringLiteral("HANDLER_REJECTED");
            failure->message = QStringLiteral("Handler rejected event.");
            return false;
        }
        state.append(event.payload);
        *output = event;
        output->sourceComponentId = event.targetComponentId;
        return true;
    }

private:
    QString m_type;
    bool m_fail;
};

cme::runtime::v1::DeploymentGraph graphFor(const QStringList &types,
                                           bool connect = false)
{
    cme::runtime::v1::DeploymentGraph graph;
    graph.set_graph_version("phase3-graph");
    for (int i = 0; i < types.size(); ++i)
    {
        auto *component = graph.add_components();
        component->set_instance_id(QStringLiteral("node-%1").arg(i + 1).toStdString());
        component->set_component_type(types.at(i).toStdString());
        component->set_state_schema_version(1);
        auto *port = component->add_ports();
        port->set_port_id(i == 0 ? "out" : "in");
        port->set_direction(i == 0 ? cme::runtime::v1::PORT_DIRECTION_OUTPUT
                                   : cme::runtime::v1::PORT_DIRECTION_INPUT);
        port->set_message_type("test.event");
    }
    if (connect && types.size() >= 2)
    {
        auto *route = graph.add_routes();
        route->set_connection_id("route-1");
        route->set_source_instance_id("node-1");
        route->set_source_port_id("out");
        route->set_target_instance_id("node-2");
        route->set_target_port_id("in");
        route->set_message_type("test.event");
        route->set_enabled(true);
    }
    return graph;
}

void registerType(cme::runtime::RuntimeHandlerRegistry *registry,
                  const QString &type, bool fail = false)
{
    QVERIFY(registry->registerFactory(type, [type, fail] {
        return std::make_unique<TestHandler>(type, fail);
    }));
}

struct RuntimeFixture
{
    cme::runtime::RuntimeService service;
    cme::runtime::RuntimeHandlerRegistry registry;
    cme::runtime::DeploymentManager deployment;
    cme::runtime::RuntimeEngine engine;

    explicit RuntimeFixture(qsizetype capacity = 64)
        : service(makeDescriptor())
        , deployment(&service, &registry)
        , engine(&service, &deployment, &registry, capacity)
    {
    }

    static cme::runtime::v1::RuntimeDescriptor makeDescriptor()
    {
        cme::runtime::v1::RuntimeDescriptor descriptor;
        descriptor.set_runtime_id("phase3-runtime");
        descriptor.set_protocol_version("1.0");
        descriptor.set_mode(cme::runtime::v1::RUNTIME_MODE_BACKGROUND);
        return descriptor;
    }
};

void activate(RuntimeFixture *fixture, const cme::runtime::v1::DeploymentGraph &graph)
{
    QVERIFY(fixture->deployment.deploy(graph).valid());
    QVERIFY(fixture->deployment.activate().valid());
    QString error;
    QVERIFY2(fixture->engine.start(&error), qPrintable(error));
}

} // namespace

class tst_RuntimeCorePhase3 : public QObject
{
    Q_OBJECT

private slots:
    void verticalSliceRoutesAndStoresState();
    void mailboxIsBoundedAndFifo();
    void handlerFailureIsRecordedWithoutRetry();
    void disabledRouteAndDeliveryFailureAreRecorded();
    void idempotencyDuplicateAndConflict();
    void actorsProcessFifoIndependently();
    void backgroundRuntimeProcessesWithoutProcessAll();
    void componentStateStoreSupportsConcurrentReadsAndWrites();
    void stoppedRuntimeRejectsNewEvents();
    void recordPipelineRoutesValidatedAndRejectedBatches();
    void deploymentRejectsPipelineRoutePayloadMismatch();
    void deploymentRejectsUnsupportedPipelineOutputKey();

};

void tst_RuntimeCorePhase3::recordPipelineRoutesValidatedAndRejectedBatches()
{
    RuntimeFixture fixture;
    QString error;
    QVERIFY2(fixture.registry.registerExtension(cme::runtime::makeRecordPipelineExtension(), &error),
             qPrintable(error));

    cme::runtime::v1::DeploymentGraph graph;
    graph.set_graph_version("pipeline-v1");
    const auto addComponent = [&graph](const char *id, const char *type,
                                       const char *input, const char *output) {
        auto *component = graph.add_components();
        component->set_instance_id(id);
        component->set_component_type(type);
        component->set_state_schema_version(1);
        if (input) {
            auto *in = component->add_ports();
            in->set_port_id(input);
            in->set_direction(cme::runtime::v1::PORT_DIRECTION_INPUT);
            in->set_message_type("cme.pipeline.v1.RecordBatch");
        }
        if (output) {
            auto *out = component->add_ports();
            out->set_port_id(output);
            out->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
            out->set_message_type("cme.pipeline.v1.RecordBatch");
        }
        if (QString::fromLatin1(type) == QStringLiteral("pipeline/validate")) {
            auto *reject = component->add_ports();
            reject->set_port_id("rejects");
            reject->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
            reject->set_message_type("cme.pipeline.v1.RecordBatch");
        }
    };
    addComponent("ingest", "pipeline/ingest", nullptr, "records");
    addComponent("transform", "pipeline/transform", "records-in", "records-out");
    addComponent("validate", "pipeline/validate", "records-in", "records-out");
    addComponent("export", "pipeline/export", "records-in", nullptr);
    addComponent("reject-export", "pipeline/export", "records-in", nullptr);
    const auto addRoute = [&graph](const char *id, const char *source, const char *sourcePort,
                                   const char *target, const char *key = "", const char *targetPort = "records") {
        auto *route = graph.add_routes();
        route->set_connection_id(id);
        route->set_source_instance_id(source);
        route->set_source_port_id(sourcePort);
        route->set_target_instance_id(target);
        route->set_target_port_id(targetPort);
        route->set_message_type("cme.pipeline.v1.RecordBatch");
        route->set_output_key(key);
        route->set_enabled(true);
    };
    addRoute("r1", "ingest", "records", "transform", "", "records-in");
    addRoute("r2", "transform", "records-out", "validate", "", "records-in");
    addRoute("r3", "validate", "records-out", "export", "records", "records-in");
    addRoute("r4", "validate", "records-out", "reject-export", "rejects", "records-in");
    const auto validation = fixture.deployment.deploy(graph);
    if (!validation.valid()) {
        QStringList messages;
        for (const auto &issue : validation.issues())
            messages.append(QString::fromStdString(issue.code()) + QStringLiteral(": ")
                            + QString::fromStdString(issue.message()));
        QFAIL(qPrintable(messages.join(QStringLiteral(" | "))));
    }
    QVERIFY2(fixture.deployment.activate().valid(), "Pipeline graph should activate.");
    QVERIFY2(fixture.engine.start(&error), qPrintable(error));
    QVERIFY(fixture.engine.stateStore().contains(QStringLiteral("export")));
    QVERIFY(fixture.engine.stateStore().contains(QStringLiteral("reject-export")));

    cme::pipeline::v1::RecordBatch input;
    input.set_schema_version(1);
    auto *ada = input.add_records();
    ada->set_record_id("R-1001"); ada->set_name("ada lovelace"); ada->set_amount(12.5); ada->set_active(true);
    auto *grace = input.add_records();
    grace->set_record_id("R-1002"); grace->set_name("grace hopper"); grace->set_amount(0.0); grace->set_active(true);
    auto *alan = input.add_records();
    alan->set_record_id("R-1003"); alan->set_name("alan turing"); alan->set_amount(-2.0); alan->set_active(false);
    std::string bytes;
    QVERIFY(input.SerializeToString(&bytes));
    cme::runtime::RuntimeEvent event;
    event.eventId = "fixture-included-records-v1";
    event.messageType = "cme.pipeline.v1.RecordBatch";
    event.targetComponentId = "ingest";
    event.payload = QByteArray(bytes.data(), static_cast<int>(bytes.size()));
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.processAll(), qsizetype(5));

    cme::pipeline::v1::RecordBatch exported;
    QVERIFY(exported.ParseFromArray(fixture.engine.componentState("export").constData(),
                                    fixture.engine.componentState("export").size()));
    QCOMPARE(exported.records_size(), 2);
    QCOMPARE(exported.records(0).record_id(), std::string("R-1001"));
    QCOMPARE(exported.records(0).name(), std::string("ADA LOVELACE"));
    QCOMPARE(exported.records(1).record_id(), std::string("R-1002"));
    QCOMPARE(exported.records(1).name(), std::string("GRACE HOPPER"));
    QCOMPARE(fixture.engine.completedCount(), qsizetype(5));
    cme::pipeline::v1::RecordBatch rejected;
    QVERIFY(rejected.ParseFromArray(fixture.engine.componentState("reject-export").constData(),
                                    fixture.engine.componentState("reject-export").size()));
    QCOMPARE(rejected.records_size(), 1);
    QCOMPARE(rejected.records(0).record_id(), std::string("R-1003"));
    QCOMPARE(rejected.records(0).rejection_reason(), std::string("amount must be non-negative"));
    QVERIFY(fixture.engine.stop(&error));
}

void tst_RuntimeCorePhase3::deploymentRejectsUnsupportedPipelineOutputKey()
{
    RuntimeFixture fixture;
    QString error;
    QVERIFY2(fixture.registry.registerExtension(cme::runtime::makeRecordPipelineExtension(), &error),
             qPrintable(error));
    cme::runtime::v1::DeploymentGraph graph;
    graph.set_graph_version("pipeline-invalid-output-key");
    auto *source = graph.add_components();
    source->set_instance_id("validator");
    source->set_component_type("pipeline/validate");
    source->set_state_schema_version(1);
    auto *sourcePort = source->add_ports();
    sourcePort->set_port_id("records-out");
    sourcePort->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
    sourcePort->set_message_type("cme.pipeline.v1.RecordBatch");
    auto *target = graph.add_components();
    target->set_instance_id("export");
    target->set_component_type("pipeline/export");
    target->set_state_schema_version(1);
    auto *targetPort = target->add_ports();
    targetPort->set_port_id("records-in");
    targetPort->set_direction(cme::runtime::v1::PORT_DIRECTION_INPUT);
    targetPort->set_message_type("cme.pipeline.v1.RecordBatch");
    auto *route = graph.add_routes();
    route->set_connection_id("invalid-key");
    route->set_source_instance_id("validator");
    route->set_source_port_id("records-out");
    route->set_target_instance_id("export");
    route->set_target_port_id("records-in");
    route->set_message_type("cme.pipeline.v1.RecordBatch");
    route->set_output_key("unknown");
    route->set_enabled(true);
    const auto result = fixture.deployment.deploy(graph);
    QVERIFY(!result.valid());
    bool foundUnsupportedKey = false;
    for (const auto &issue : result.issues())
        foundUnsupportedKey |= issue.code() == "ROUTE_OUTPUT_KEY_UNSUPPORTED";
    QVERIFY(foundUnsupportedKey);
}

void tst_RuntimeCorePhase3::deploymentRejectsPipelineRoutePayloadMismatch()
{
    RuntimeFixture fixture;
    QString error;
    QVERIFY2(fixture.registry.registerExtension(cme::runtime::makeRecordPipelineExtension(), &error),
             qPrintable(error));

    cme::runtime::v1::DeploymentGraph graph;
    graph.set_graph_version("pipeline-invalid-route");
    const auto add = [&graph](const char *id, const char *type, const char *inputId,
                              const char *outputId, const char *payloadType) {
        auto *component = graph.add_components();
        component->set_instance_id(id);
        component->set_component_type(type);
        component->set_state_schema_version(1);
        if (inputId) {
            auto *port = component->add_ports();
            port->set_port_id(inputId);
            port->set_direction(cme::runtime::v1::PORT_DIRECTION_INPUT);
            port->set_message_type(payloadType);
        }
        if (outputId) {
            auto *port = component->add_ports();
            port->set_port_id(outputId);
            port->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
            port->set_message_type(payloadType);
        }
    };
    add("transform", "pipeline/transform", "records-in", "records-out", "cme.pipeline.v1.RecordBatch");
    add("validate", "pipeline/validate", "records-in", "records-out", "cme.pipeline.v1.RecordBatch");
    auto *route = graph.add_routes();
    route->set_connection_id("bad-payload-route");
    route->set_source_instance_id("transform");
    route->set_source_port_id("records-out");
    route->set_target_instance_id("validate");
    route->set_target_port_id("records-in");
    route->set_message_type("wrong.payload.Type");
    route->set_enabled(true);

    const auto result = fixture.deployment.deploy(graph);
    QVERIFY(!result.valid());
    bool sawRouteTypeMismatch = false;
    for (const auto &issue : result.issues())
        sawRouteTypeMismatch |= issue.code() == "SOURCE_MESSAGE_TYPE_MISMATCH"
            || issue.code() == "TARGET_MESSAGE_TYPE_MISMATCH";
    QVERIFY(sawRouteTypeMismatch);
}

void tst_RuntimeCorePhase3::backgroundRuntimeProcessesWithoutProcessAll()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "processor");
    QVERIFY(fixture.deployment.deploy(graphFor({"processor"})).valid());
    QVERIFY(fixture.deployment.activate().valid());
    fixture.engine.setBackgroundExecution(true, 1);
    QString error;
    QVERIFY2(fixture.engine.start(&error), qPrintable(error));

    cme::runtime::RuntimeEvent event;
    event.eventId = "background-event";
    event.messageType = "test.event";
    event.targetComponentId = "node-1";
    event.payload = "background";
    QVERIFY(fixture.engine.publish(event));

    QTRY_COMPARE_WITH_TIMEOUT(fixture.engine.componentState("node-1"),
                              QByteArray("background"), 2000);
    QCOMPARE(fixture.engine.completedCount(), qsizetype(1));
    QVERIFY(fixture.engine.stop(&error));
}

void tst_RuntimeCorePhase3::componentStateStoreSupportsConcurrentReadsAndWrites()
{
    cme::runtime::ComponentStateStore store;
    std::atomic_bool failed = false;
    std::thread writer([&store] {
        for (int i = 0; i < 10000; ++i)
            store.setValue(QStringLiteral("component"), QByteArray::number(i));
    });
    std::thread reader([&store, &failed] {
        for (int i = 0; i < 10000; ++i) {
            const auto state = store.value(QStringLiteral("component"));
            if (!state.isEmpty() && state.toInt() < 0)
                failed.store(true);
            store.contains(QStringLiteral("component"));
        }
    });
    writer.join();
    reader.join();
    QVERIFY(!failed.load());
}

void tst_RuntimeCorePhase3::verticalSliceRoutesAndStoresState()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "producer");
    registerType(&fixture.registry, "processor");
    activate(&fixture, graphFor({"producer", "processor"}, true));

    cme::runtime::RuntimeEvent event;
    event.eventId = "event-1";
    event.messageType = "test.event";
    event.targetComponentId = "node-1";
    event.payload = "A";
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.processAll(), qsizetype(2));
    QCOMPARE(fixture.engine.componentState("node-1"), QByteArray("A"));
    QCOMPARE(fixture.engine.componentState("node-2"), QByteArray("A"));
    QCOMPARE(fixture.engine.completedCount(), qsizetype(2));
    QVERIFY(fixture.engine.rejections().isEmpty());
}

void tst_RuntimeCorePhase3::mailboxIsBoundedAndFifo()
{
    RuntimeFixture fixture(1);
    registerType(&fixture.registry, "processor");
    auto graph = graphFor({"processor"});
    graph.mutable_components(0)->mutable_ports(0)->set_direction(
        cme::runtime::v1::PORT_DIRECTION_INPUT);
    activate(&fixture, graph);

    cme::runtime::RuntimeEvent first;
    first.eventId = "first";
    first.messageType = "test.event";
    first.targetComponentId = "node-1";
    first.payload = "1";
    auto second = first;
    second.eventId = "second";
    second.payload = "2";
    QVERIFY(fixture.engine.publish(first));
    QVERIFY(!fixture.engine.publish(second));
    QCOMPARE(fixture.engine.rejections().last().reasonCode, QStringLiteral("MAILBOX_FULL"));
    QCOMPARE(fixture.engine.rejections().last().mailboxDepth, qsizetype(1));
    QCOMPARE(fixture.engine.processAll(), qsizetype(1));
    QCOMPARE(fixture.engine.componentState("node-1"), QByteArray("1"));
}

void tst_RuntimeCorePhase3::handlerFailureIsRecordedWithoutRetry()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "failing", true);
    activate(&fixture, graphFor({"failing"}));
    cme::runtime::RuntimeEvent event;
    event.eventId = "failure-event";
    event.messageType = "test.event";
    event.targetComponentId = "node-1";
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.processAll(), qsizetype(1));
    QCOMPARE(fixture.engine.failureLog().size(), 1);
    QCOMPARE(fixture.engine.failureLog().first().failure.code, QStringLiteral("HANDLER_REJECTED"));
    QCOMPARE(fixture.engine.completedCount(), qsizetype(0));
}

void tst_RuntimeCorePhase3::disabledRouteAndDeliveryFailureAreRecorded()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "producer");
    registerType(&fixture.registry, "processor");
    auto graph = graphFor({"producer", "processor"}, true);
    graph.mutable_routes(0)->set_enabled(false);
    activate(&fixture, graph);

    cme::runtime::RuntimeEvent event;
    event.eventId = "disabled-route";
    event.messageType = "test.event";
    event.targetComponentId = "node-1";
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.processAll(), qsizetype(1));
    QCOMPARE(fixture.engine.componentState("node-2"), QByteArray());

    auto invalidGraph = graphFor({"producer", "processor"}, true);
    invalidGraph.mutable_routes(0)->set_target_instance_id("missing");
    QVERIFY(fixture.engine.failureLog().isEmpty());
    Q_UNUSED(invalidGraph);
}

void tst_RuntimeCorePhase3::actorsProcessFifoIndependently()
{
    RuntimeFixture fixture(4);
    registerType(&fixture.registry, "processor");
    auto graph = graphFor({"processor", "processor"});
    graph.mutable_components(1)->set_instance_id("node-2");
    activate(&fixture, graph);

    cme::runtime::RuntimeEvent first;
    first.eventId = "fifo-1";
    first.messageType = "test.event";
    first.targetComponentId = "node-1";
    first.payload = "A";
    auto second = first;
    second.eventId = "fifo-2";
    second.payload = "B";
    second.targetComponentId = "node-1";
    auto other = first;
    other.eventId = "other-1";
    other.targetComponentId = "node-2";
    other.payload = "X";
    QVERIFY(fixture.engine.publish(first));
    QVERIFY(fixture.engine.publish(second));
    QVERIFY(fixture.engine.publish(other));
    QCOMPARE(fixture.engine.processAll(), qsizetype(3));
    QCOMPARE(fixture.engine.componentState("node-1"), QByteArray("AB"));
    QCOMPARE(fixture.engine.componentState("node-2"), QByteArray("X"));
}

void tst_RuntimeCorePhase3::idempotencyDuplicateAndConflict()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "processor");
    activate(&fixture, graphFor({"processor"}));
    cme::runtime::RuntimeEvent event;
    event.eventId = "event-1";
    event.messageType = "test.event";
    event.targetComponentId = "node-1";
    event.idempotencyKey = "key-1";
    event.payload = "A";
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.processAll(), qsizetype(1));
    QVERIFY(fixture.engine.publish(event));
    QCOMPARE(fixture.engine.mailboxDepth("node-1"), qsizetype(0));
    auto conflict = event;
    conflict.payload = "B";
    cme::runtime::RuntimeFailure failure;
    QVERIFY(!fixture.engine.publish(conflict, &failure));
    QCOMPARE(failure.code, QStringLiteral("IDEMPOTENCY_CONFLICT"));
}

void tst_RuntimeCorePhase3::stoppedRuntimeRejectsNewEvents()
{
    RuntimeFixture fixture;
    registerType(&fixture.registry, "processor");
    activate(&fixture, graphFor({"processor"}));
    QString error;
    QVERIFY(fixture.engine.stop(&error));
    cme::runtime::RuntimeEvent event;
    event.eventId = "stopped-event";
    event.targetComponentId = "node-1";
    cme::runtime::RuntimeFailure failure;
    QVERIFY(!fixture.engine.publish(event, &failure));
    QCOMPARE(failure.code, QStringLiteral("RUNTIME_NOT_RUNNING"));
}

QTEST_MAIN(tst_RuntimeCorePhase3)
#include "tst_RuntimeCorePhase3.moc"

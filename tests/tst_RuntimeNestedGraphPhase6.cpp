#include <QtTest>

#include <algorithm>
#include <memory>
#include <utility>

#include "component_map_runtime/DeploymentManager.h"
#include "component_map_runtime/DeploymentValidator.h"
#include "component_map_runtime/FlattenCompiler.h"
#include "component_map_runtime/GraphComponentPackageStore.h"
#include "component_map_runtime/RuntimeCore.h"
#include "component_map_runtime/RuntimeService.h"
#include "component_map_runtime/RuntimeHandlerRegistry.h"
#include "component_map_runtime/RuntimePersistence.h"
#include <QTemporaryDir>
#include <QCryptographicHash>

namespace
{
using namespace cme::runtime;
using namespace cme::runtime::v1;

class NoopHandler final : public RuntimeHandler
{
public:
    explicit NoopHandler(QString type) : m_type(std::move(type)) {}
    QString componentType() const override { return m_type; }
    bool process(const RuntimeEvent &event, QByteArray &state, RuntimeEvent *, RuntimeFailure *) override
    {
        state.append(event.payload);
        return true;
    }
private:
    QString m_type;
};

void addPort(ComponentInstance *component, const char *id, PortDirection direction)
{
    auto *port = component->add_ports();
    port->set_port_id(id);
    port->set_direction(direction);
    port->set_message_type("fixture.event");
}

void addRoute(DeploymentGraph *graph, const char *id, const char *source, const char *sourcePort,
              const char *target, const char *targetPort)
{
    auto *route = graph->add_routes();
    route->set_connection_id(id);
    route->set_source_instance_id(source);
    route->set_source_port_id(sourcePort);
    route->set_target_instance_id(target);
    route->set_target_port_id(targetPort);
    route->set_message_type("fixture.event");
}

DeploymentGraph flatGraph()
{
    DeploymentGraph graph;
    graph.set_graph_id("root");
    graph.set_graph_version("root-v1");
    auto *source = graph.add_components();
    source->set_instance_id("source");
    source->set_component_type("source");
    source->set_state_schema_version(1);
    addPort(source, "out", PORT_DIRECTION_OUTPUT);
    auto *target = graph.add_components();
    target->set_instance_id("target");
    target->set_component_type("target");
    target->set_state_schema_version(1);
    addPort(target, "in", PORT_DIRECTION_INPUT);
    addRoute(&graph, "source-target", "source", "out", "target", "in");
    return graph;
}

DeploymentGraph compositeGraph()
{
    DeploymentGraph graph;
    graph.set_graph_id("root");
    graph.set_graph_version("root-v1");

    auto *definition = graph.add_graph_definitions();
    definition->set_graph_id("child");
    definition->set_graph_version("child-v1");
    auto *worker = definition->add_components();
    worker->set_instance_id("worker");
    worker->set_component_type("worker");
    worker->set_state_schema_version(1);
    addPort(worker, "in", PORT_DIRECTION_INPUT);
    auto *exposed = definition->add_exposed_ports();
    exposed->set_port_id("in");
    exposed->set_direction(PORT_DIRECTION_INPUT);
    exposed->set_message_type("fixture.event");
    exposed->set_internal_instance_id("worker");
    exposed->set_internal_port_id("in");

    auto *source = graph.add_components();
    source->set_instance_id("source");
    source->set_component_type("source");
    source->set_state_schema_version(1);
    addPort(source, "out", PORT_DIRECTION_OUTPUT);
    auto *instance = graph.add_components();
    instance->set_instance_id("child-instance");
    instance->set_composite_graph_id("child");
    instance->set_composite_graph_version("child-v1");
    instance->set_state_schema_version(1);
    addPort(instance, "in", PORT_DIRECTION_INPUT);
    addRoute(&graph, "source-child", "source", "out", "child-instance", "in");
    return graph;
}

void registerWorker(RuntimeHandlerRegistry *registry)
{
    QVERIFY(registry->registerFactory(QStringLiteral("worker"), [] {
        return std::make_unique<NoopHandler>(QStringLiteral("worker"));
    }));
    QVERIFY(registry->registerFactory(QStringLiteral("source"), [] {
        return std::make_unique<NoopHandler>(QStringLiteral("source"));
    }));
}

bool hasIssue(const FlattenResult &result, const QString &code)
{
    return std::any_of(result.issues.cbegin(), result.issues.cend(), [&](const auto &item) {
        return item.code == code;
    });
}
}

class tst_RuntimeNestedGraphPhase6 : public QObject
{
    Q_OBJECT
private slots:
    void validCompositeReferenceIsAccepted();
    void missingDefinitionIsRejected();
    void dependencyCycleIsRejected();
    void flatGraphCompilesDeterministically();
    void compositeBoundaryCompilesToLeafRoute();
    void snapshotAndQualifiedStateRemainIndependent();
    void deploymentResolvesPackageAndExecutesNestedLeaf();
    void deploymentPinsLatestUntilActivationAndKeepsActivePinOnFailure();
    void deploymentMaterializesRecursivePackageReferences();
};

void tst_RuntimeNestedGraphPhase6::snapshotAndQualifiedStateRemainIndependent()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    RuntimePersistence persistence;
    QString error;
    QVERIFY2(persistence.open(directory.filePath(QStringLiteral("nested.sqlite")),
                              QStringLiteral("nested-runtime"), &error), qPrintable(error));

    DeploymentSnapshot snapshot;
    snapshot.deploymentId = QStringLiteral("deployment-1");
    snapshot.rootGraphId = QStringLiteral("root");
    snapshot.rootGraphVersion = QStringLiteral("root-v1");
    snapshot.dependencyManifest = QStringLiteral("child@v1");
    snapshot.definitionHashes = QStringLiteral("child@v1=hash");
    snapshot.executionPlanHash = QStringLiteral("plan-hash");
    snapshot.serializedDefinitions = QByteArray("definitions");
    QVERIFY2(persistence.saveDeploymentSnapshot(snapshot, &error), qPrintable(error));

    QVERIFY(persistence.saveComponentState(QStringLiteral("deployment-1"),
                                           QStringLiteral("root/one/worker"),
                                           QStringLiteral("worker"), QByteArray("one"), 1, &error));
    QVERIFY(persistence.saveComponentState(QStringLiteral("deployment-1"),
                                           QStringLiteral("root/two/worker"),
                                           QStringLiteral("worker"), QByteArray("two"), 1, &error));
    const auto records = persistence.loadComponentStateRecords(&error);
    QCOMPARE(records.size(), 2);
    QCOMPARE(records.at(0).deploymentId, QStringLiteral("deployment-1"));
    QVERIFY(records.at(0).qualifiedPath != records.at(1).qualifiedPath);

    DeploymentSnapshot restored;
    QVERIFY2(persistence.loadDeploymentSnapshot(QStringLiteral("deployment-1"), &restored, &error),
             qPrintable(error));
    QCOMPARE(restored.executionPlanHash, QStringLiteral("plan-hash"));
    QCOMPARE(restored.serializedDefinitions, QByteArray("definitions"));
}



void tst_RuntimeNestedGraphPhase6::validCompositeReferenceIsAccepted()
{
    auto graph = compositeGraph();
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    const auto result = DeploymentValidator(&registry).validate(graph);
    QVERIFY2(result.valid(), qPrintable(QString::fromStdString(result.DebugString())));
}

void tst_RuntimeNestedGraphPhase6::missingDefinitionIsRejected()
{
    auto graph = compositeGraph();
    graph.clear_graph_definitions();
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    const auto result = DeploymentValidator(&registry).validate(graph);
    QVERIFY(!result.valid());
    QVERIFY(std::any_of(result.issues().begin(), result.issues().end(), [](const auto &item) {
        return item.code() == "GRAPH_DEFINITION_NOT_FOUND";
    }));
}

void tst_RuntimeNestedGraphPhase6::dependencyCycleIsRejected()
{
    auto graph = compositeGraph();
    auto *definition = graph.add_graph_definitions();
    definition->set_graph_id("cycle");
    definition->set_graph_version("v1");
    auto *child = definition->add_components();
    child->set_instance_id("self");
    child->set_composite_graph_id("cycle");
    child->set_composite_graph_version("v1");
    child->set_state_schema_version(1);
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    const auto result = DeploymentValidator(&registry).validate(graph);
    QVERIFY(!result.valid());
    QVERIFY(std::any_of(result.issues().begin(), result.issues().end(), [](const auto &item) {
        return item.code() == "GRAPH_DEPENDENCY_CYCLE";
    }));
}

void tst_RuntimeNestedGraphPhase6::flatGraphCompilesDeterministically()
{
    const auto graph = flatGraph();
    const auto first = FlattenCompiler().compile(graph);
    const auto second = FlattenCompiler().compile(graph);
    QVERIFY2(first.valid, qPrintable(first.issues.isEmpty() ? QString() : first.issues.first().message));
    QCOMPARE(first.plan.leaves.size(), 2);
    QCOMPARE(first.plan.routes.size(), 1);
    QCOMPARE(first.plan.hash, second.plan.hash);
    QCOMPARE(first.plan.leaves.at(0).qualifiedPath, QStringLiteral("root/source"));
}

void tst_RuntimeNestedGraphPhase6::compositeBoundaryCompilesToLeafRoute()
{
    const auto result = FlattenCompiler().compile(compositeGraph());
    QVERIFY2(result.valid, qPrintable(result.issues.isEmpty() ? QString() : result.issues.first().message));
    QCOMPARE(result.plan.leaves.size(), 2);
    QCOMPARE(result.plan.routes.size(), 1);
    QCOMPARE(result.plan.routes.first().sourceLeafPath, QStringLiteral("root/source"));
    QCOMPARE(result.plan.routes.first().targetLeafPath, QStringLiteral("root/child-instance/worker"));
}

void tst_RuntimeNestedGraphPhase6::deploymentResolvesPackageAndExecutesNestedLeaf()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    RuntimeDescriptor descriptor;
    descriptor.set_runtime_id("nested-runtime");
    descriptor.set_protocol_version("1.0");
    descriptor.set_mode(RUNTIME_MODE_BACKGROUND);
    RuntimeService service(descriptor);
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    GraphComponentPackageStore store;
    QString error;
    QVERIFY2(store.setStoragePath(directory.filePath(QStringLiteral("packages.pb")), &error),
             qPrintable(error));

    cme::package::v1::GraphComponentPackage package;
    package.set_identity("sample.nested");
    package.set_version("1.0.0");
    package.set_name("Nested worker");
    auto *definition = package.mutable_definition();
    definition->set_graph_id("sample.nested");
    definition->set_graph_version("1.0.0");
    auto *worker = definition->add_components();
    worker->set_instance_id("worker");
    worker->set_component_type("worker");
    worker->set_state_schema_version(1);
    addPort(worker, "in", PORT_DIRECTION_INPUT);
    auto *exposed = definition->add_exposed_ports();
    exposed->set_port_id("in");
    exposed->set_direction(PORT_DIRECTION_INPUT);
    exposed->set_message_type("fixture.event");
    exposed->set_internal_instance_id("worker");
    exposed->set_internal_port_id("in");
    package.set_integrity_sha256(QCryptographicHash::hash([&package] {
        auto canonical = package;
        canonical.clear_integrity_sha256();
        return QByteArray::fromStdString(canonical.SerializeAsString());
    }(), QCryptographicHash::Sha256).toStdString());
    QVERIFY2(store.publish(package, &error), qPrintable(error));

    DeploymentManager deployment(&service, &registry, nullptr, &store);
    RuntimeEngine engine(&service, &deployment, &registry);
    DeploymentGraph graph;
    graph.set_graph_id("root");
    graph.set_graph_version("root-v1");
    auto *instance = graph.add_components();
    instance->set_instance_id("package-instance");
    instance->set_component_identity("sample.nested");
    instance->set_component_version("latest");
    instance->set_resolution_policy("latest");
    instance->set_state_schema_version(1);
    addPort(instance, "in", PORT_DIRECTION_INPUT);
    const auto deploymentResult = deployment.deploy(graph);
    QVERIFY2(deploymentResult.valid(), qPrintable(QString::fromStdString(deploymentResult.DebugString())));
    QCOMPARE(deployment.stagedGraph().components(0).component_version(), std::string("1.0.0"));
    QVERIFY(deployment.activate().valid());
    QVERIFY2(engine.start(&error), qPrintable(error));

    RuntimeEvent event;
    event.eventId = "nested-event";
    event.messageType = "fixture.event";
    event.targetComponentId = "package-instance/worker";
    event.payload = "nested";
    RuntimeFailure failure;
    QVERIFY2(engine.publish(event, &failure), qPrintable(failure.code + QStringLiteral(": ") + failure.message));
    QCOMPARE(engine.processAll(), qsizetype(1));
    QCOMPARE(engine.stateStore().value(QStringLiteral("package-instance/worker")), QByteArray("nested"));
}

void tst_RuntimeNestedGraphPhase6::deploymentPinsLatestUntilActivationAndKeepsActivePinOnFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    GraphComponentPackageStore store;
    QString error;
    QVERIFY(store.setStoragePath(directory.filePath(QStringLiteral("pins.pb")), &error));
    const auto makePackage = [](const char *version, const char *type) {
        cme::package::v1::GraphComponentPackage package;
        package.set_identity("sample.pinned");
        package.set_version(version);
        package.set_name("Pinned sample");
        auto *definition = package.mutable_definition();
        definition->set_graph_id("sample.pinned");
        definition->set_graph_version(version);
        auto *worker = definition->add_components();
        worker->set_instance_id("worker");
        worker->set_component_type(type);
        worker->set_state_schema_version(1);
        return package;
    };
    const auto publish = [&store, &error](cme::package::v1::GraphComponentPackage package) {
        auto canonical = package;
        canonical.clear_integrity_sha256();
        package.set_integrity_sha256(QCryptographicHash::hash(
            QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256).toStdString());
        return store.publish(package, &error);
    };
    QVERIFY(publish(makePackage("1.0.0", "worker")));

    RuntimeDescriptor descriptor;
    descriptor.set_runtime_id("pin-runtime");
    descriptor.set_protocol_version("1.0");
    descriptor.set_mode(RUNTIME_MODE_BACKGROUND);
    RuntimeService service(descriptor);
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    DeploymentManager deployment(&service, &registry, nullptr, &store);
    const auto makeGraph = [](const char *graphVersion) {
        DeploymentGraph graph;
        graph.set_graph_id("root");
        graph.set_graph_version(graphVersion);
        auto *instance = graph.add_components();
        instance->set_instance_id("package-instance");
        instance->set_component_identity("sample.pinned");
        instance->set_component_version("latest");
        instance->set_state_schema_version(1);
        return graph;
    };

    auto first = deployment.deploy(makeGraph("root-v1"));
    QVERIFY2(first.valid(), qPrintable(QString::fromStdString(first.DebugString())));
    QCOMPARE(deployment.stagedGraph().components(0).component_version(), std::string("1.0.0"));
    QVERIFY(deployment.activate().valid());
    QVERIFY(publish(makePackage("2.0.0", "worker")));

    auto second = deployment.deploy(makeGraph("root-v2"));
    QVERIFY2(second.valid(), qPrintable(QString::fromStdString(second.DebugString())));
    QCOMPARE(deployment.stagedGraph().components(0).component_version(), std::string("1.0.0"));
    QVERIFY(deployment.activate().valid());

    DeploymentGraph failed = makeGraph("root-v3");
    failed.mutable_components(0)->set_component_version("9.9.9");
    const auto rejected = deployment.deploy(failed);
    QVERIFY(!rejected.valid());
    QCOMPARE(deployment.activeGraph().components(0).component_version(), std::string("1.0.0"));

    DeploymentGraph explicitUpgrade = makeGraph("root-v4");
    explicitUpgrade.mutable_components(0)->set_component_version("2.0.0");
    const auto stagedUpgrade = deployment.deploy(explicitUpgrade);
    QVERIFY2(stagedUpgrade.valid(), qPrintable(QString::fromStdString(stagedUpgrade.DebugString())));
    QCOMPARE(deployment.stagedGraph().components(0).component_version(), std::string("2.0.0"));
}

void tst_RuntimeNestedGraphPhase6::deploymentMaterializesRecursivePackageReferences()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    GraphComponentPackageStore store;
    QString error;
    QVERIFY(store.setStoragePath(directory.filePath(QStringLiteral("recursive.pb")), &error));
    const auto sealAndPublish = [&store, &error](cme::package::v1::GraphComponentPackage package) {
        auto canonical = package;
        canonical.clear_integrity_sha256();
        package.set_integrity_sha256(QCryptographicHash::hash(
            QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256).toStdString());
        return store.publish(package, &error);
    };

    cme::package::v1::GraphComponentPackage child;
    child.set_identity("sample.child");
    child.set_version("1.0.0");
    child.set_name("Child package");
    auto *childDefinition = child.mutable_definition();
    childDefinition->set_graph_id("sample.child");
    childDefinition->set_graph_version("1.0.0");
    auto *worker = childDefinition->add_components();
    worker->set_instance_id("worker");
    worker->set_component_type("worker");
    worker->set_state_schema_version(1);
    QVERIFY2(sealAndPublish(child), qPrintable(error));

    cme::package::v1::GraphComponentPackage parent;
    parent.set_identity("sample.parent");
    parent.set_version("1.0.0");
    parent.set_name("Parent package");
    auto *parentDefinition = parent.mutable_definition();
    parentDefinition->set_graph_id("sample.parent");
    parentDefinition->set_graph_version("1.0.0");
    auto *nested = parentDefinition->add_components();
    nested->set_instance_id("nested-child");
    nested->set_composite_graph_id("sample.child");
    nested->set_composite_graph_version("1.0.0");
    nested->set_state_schema_version(1);
    QVERIFY2(sealAndPublish(parent), qPrintable(error));

    RuntimeDescriptor descriptor;
    descriptor.set_runtime_id("recursive-runtime");
    descriptor.set_protocol_version("1.0");
    descriptor.set_mode(RUNTIME_MODE_BACKGROUND);
    RuntimeService service(descriptor);
    RuntimeHandlerRegistry registry;
    registerWorker(&registry);
    DeploymentManager deployment(&service, &registry, nullptr, &store);
    DeploymentGraph graph;
    graph.set_graph_id("root");
    graph.set_graph_version("recursive-v1");
    auto *instance = graph.add_components();
    instance->set_instance_id("root-parent");
    instance->set_component_identity("sample.parent");
    instance->set_component_version("1.0.0");
    instance->set_state_schema_version(1);
    const auto result = deployment.deploy(graph);
    QVERIFY2(result.valid(), qPrintable(QString::fromStdString(result.DebugString())));
    QVERIFY(deployment.activate().valid());
    QCOMPARE(deployment.activePlan().leaves.size(), 1);
    QCOMPARE(deployment.activePlan().leaves.first().qualifiedPath,
             QStringLiteral("root/root-parent/nested-child/worker"));
}

QTEST_MAIN(tst_RuntimeNestedGraphPhase6)
#include "tst_RuntimeNestedGraphPhase6.moc"

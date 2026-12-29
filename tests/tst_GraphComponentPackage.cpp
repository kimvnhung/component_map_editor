#include <QtTest>
#include <QTemporaryDir>
#include <pipeline_record.pb.h>
#include <QJsonArray>

#include "EditorFacade.h"
#include "componentmapeditormanager.h"
#include "extensions/contracts/GraphComponentPackageContract.h"
#include "extensions/providers/customizecomponenttypeprovider.h"
#include "component_map_runtime/GraphComponentPackageStore.h"
#include "component_map_runtime/GraphComponentPackageResolver.h"
#include "../customize_example/src/WorkflowPipelineBridge.h"

class tst_GraphComponentPackage : public QObject
{
    Q_OBJECT
private:
    static cme::package::v1::GraphComponentPackage validPackage(const QString &version)
    {
        cme::package::v1::GraphComponentPackage package;
        package.set_identity("sample.pipeline");
        package.set_version(version.toStdString());
        package.set_name("Sample pipeline");
        auto *definition = package.mutable_definition();
        definition->set_graph_id("sample.pipeline");
        definition->set_graph_version(version.toStdString());
        auto *component = definition->add_components();
        component->set_instance_id("ingest");
        auto *port = component->add_ports();
        port->set_port_id("records-out");
        port->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
        port->set_message_type("cme.pipeline.v1.RecordBatch");
        auto *interface = package.add_data_interfaces();
        interface->set_public_id("input");
        interface->set_direction(cme::runtime::v1::PORT_DIRECTION_OUTPUT);
        interface->set_message_type("cme.pipeline.v1.RecordBatch");
        interface->set_internal_instance_id("ingest");
        interface->set_internal_port_id("records-out");
        package.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(package).toStdString());
        return package;
    }
private slots:
    void validatesMappingsAndIntegrity()
    {
        auto package = validPackage(QStringLiteral("1.0.0"));
        QString error;
        QVERIFY2(cme::editor::GraphComponentPackageContract::validate(package, &error), qPrintable(error));

        auto invalidIdentity = package;
        invalidIdentity.set_identity("");
        QVERIFY(!cme::editor::GraphComponentPackageContract::validate(invalidIdentity, &error));
        QVERIFY(error.contains(QStringLiteral("identity")));
        auto invalidVersion = package;
        invalidVersion.set_version("");
        QVERIFY(!cme::editor::GraphComponentPackageContract::validate(invalidVersion, &error));
        QVERIFY(error.contains(QStringLiteral("version")));

        auto incompatibleMapping = package;
        incompatibleMapping.mutable_data_interfaces(0)->set_message_type("other.v1.Payload");
        incompatibleMapping.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(incompatibleMapping).toStdString());
        QVERIFY(!cme::editor::GraphComponentPackageContract::validate(incompatibleMapping, &error));
        QVERIFY(error.contains(QStringLiteral("incompatible")));

        package.add_data_interfaces()->set_public_id("input");
        QVERIFY(!cme::editor::GraphComponentPackageContract::validate(package, &error));
        QVERIFY(error.contains(QStringLiteral("unique")));
    }

    void resolverReportsDirectSelfCycle()
    {
        cme::runtime::GraphComponentPackageStore store;
        auto self = validPackage(QStringLiteral("1.0.0"));
        auto *dependency = self.add_dependencies();
        dependency->set_identity("sample.pipeline");
        dependency->set_version("1.0.0");
        self.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(self).toStdString());
        QString error;
        QVERIFY(store.publish(self, &error));

        cme::runtime::GraphComponentPackageResolver resolver(&store);
        const auto result = resolver.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"));
        QVERIFY(!result.diagnostics.isEmpty());
        QVERIFY(result.diagnostics.first().contains(
            QStringLiteral("sample.pipeline@1.0.0 -> sample.pipeline@1.0.0")));
    }
    void configuredStorePersistsPackagesAndCatalogAtomically()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("packages.pb"));
        cme::runtime::GraphComponentPackageStore store;
        QString error;
        QVERIFY2(store.setStoragePath(path, &error), qPrintable(error));
        const auto first = validPackage(QStringLiteral("1.0.0"));
        QVERIFY2(store.publishCatalog(QStringLiteral("stable"), {first}, &error), qPrintable(error));
        const auto second = validPackage(QStringLiteral("2.0.0"));
        auto invalid = validPackage(QStringLiteral("3.0.0"));
        invalid.set_integrity_sha256("bad");
        QVERIFY(!store.publishCatalog(QStringLiteral("stable"), {second, invalid}, &error));
        QCOMPARE(store.catalog(QStringLiteral("stable")).size(), 1);
        cme::runtime::GraphComponentPackageStore reopened;
        QVERIFY2(reopened.setStoragePath(path, &error), qPrintable(error));
        QCOMPARE(reopened.catalog(QStringLiteral("stable")).size(), 1);
        cme::package::v1::GraphComponentPackage resolved;
        QVERIFY(reopened.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"), &resolved, &error));
        QVERIFY(!reopened.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("2.0.0"), &resolved, &error));
    }

    void catalogPublicationIsAtomic()
    {
        cme::runtime::GraphComponentPackageStore store;
        auto original = validPackage(QStringLiteral("1.0.0"));
        QString error;
        QVERIFY(store.publishCatalog(QStringLiteral("stable"), {original}, &error));
        auto validNew = validPackage(QStringLiteral("2.0.0"));
        auto invalid = validPackage(QStringLiteral("3.0.0"));
        invalid.set_integrity_sha256("bad");
        QVERIFY(!store.publishCatalog(QStringLiteral("stable"), {validNew, invalid}, &error));
        QCOMPARE(store.catalog(QStringLiteral("stable")).size(), 1);
        cme::package::v1::GraphComponentPackage resolved;
        QVERIFY(!store.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("2.0.0"), &resolved, &error));
        QCOMPARE(store.latestChanges().size(), 0);
    }

    void latestUsesSemanticVersionOrdering()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        cme::runtime::GraphComponentPackageStore store;
        QString error;
        QVERIFY(store.setStoragePath(directory.filePath(QStringLiteral("versions.pb")), &error));
        QVERIFY(store.publish(validPackage(QStringLiteral("1.9.0")), &error));
        QVERIFY(store.publish(validPackage(QStringLiteral("1.10.0")), &error));
        cme::package::v1::GraphComponentPackage resolved;
        QVERIFY(store.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("latest"), &resolved, &error));
        QCOMPARE(resolved.version(), std::string("1.10.0"));
    }

    void storeKeepsPublishedVersionImmutableAndSupportsPortableRoundTrip()
    {
        cme::runtime::GraphComponentPackageStore store;
        auto package = validPackage(QStringLiteral("1.0.0"));
        QString error;
        QVERIFY2(store.publish(package, &error), qPrintable(error));
        const QByteArray bytes = store.exportPackage(QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"), &error);
        QVERIFY(!bytes.isEmpty());
        cme::runtime::GraphComponentPackageStore imported;
        QVERIFY2(imported.importPackage(bytes, &error), qPrintable(error));
        cme::package::v1::GraphComponentPackage resolved;
        QVERIFY(imported.resolve(QStringLiteral("sample.pipeline"), QStringLiteral("latest"), &resolved, &error));
        QCOMPARE(resolved.version(), std::string("1.0.0"));
        auto secondVersion = validPackage(QStringLiteral("2.0.0"));
        QVERIFY(imported.publish(secondVersion, &error));
        QVERIFY(imported.latestChanges().size() > 0);
        auto changed = package;
        changed.set_description("different bytes for same version");
        changed.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(changed).toStdString());
        QVERIFY(!store.publish(changed, &error));
        QVERIFY(error.contains(QStringLiteral("immutable")));
        QByteArray corrupt = bytes;
        corrupt[corrupt.size() - 1] ^= 1;
        QVERIFY(!imported.importPackage(corrupt, &error));

        auto dependency = validPackage(QStringLiteral("2.0.0"));
        dependency.set_identity("sample.dependency");
        dependency.mutable_definition()->set_graph_id("sample.dependency");
        dependency.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(dependency).toStdString());
        QVERIFY(store.publish(dependency, &error));
        auto parent = validPackage(QStringLiteral("2.0.0"));
        parent.set_identity("sample.parent");
        parent.mutable_definition()->set_graph_id("sample.parent");
        parent.add_dependencies()->set_identity("sample.dependency");
        parent.mutable_dependencies(0)->set_version("2.0.0");
        parent.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(parent).toStdString());
        QVERIFY(store.publish(parent, &error));
        cme::runtime::GraphComponentPackageResolver resolver(&store);
        const auto closure = resolver.resolve(QStringLiteral("sample.parent"), QStringLiteral("latest"));
        QCOMPARE(closure.packages.size(), 2);
        QVERIFY(closure.diagnostics.isEmpty());
        QCOMPARE(closure.resolvedVersions.value(QStringLiteral("sample.parent")), QStringLiteral("2.0.0"));
        QVERIFY(store.publish(validPackage(QStringLiteral("3.0.0")), &error));
        const auto pinned = resolver.resolve(QStringLiteral("sample.parent"), QStringLiteral("latest"));
        QCOMPARE(pinned.resolvedVersions.value(QStringLiteral("sample.parent")), QStringLiteral("2.0.0"));
    }
    void resolverPinsNestedLatestDependenciesAndReportsNestedFailures()
    {
        cme::runtime::GraphComponentPackageStore store;
        QString error;
        auto childV1 = validPackage(QStringLiteral("1.0.0"));
        childV1.set_identity("nested.child");
        childV1.mutable_definition()->set_graph_id("nested.child");
        childV1.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(childV1).toStdString());
        QVERIFY(store.publish(childV1, &error));
        auto middle = validPackage(QStringLiteral("1.0.0"));
        middle.set_identity("nested.middle");
        middle.mutable_definition()->set_graph_id("nested.middle");
        middle.add_dependencies()->set_identity("nested.child");
        middle.mutable_dependencies(0)->set_version("latest");
        middle.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(middle).toStdString());
        QVERIFY(store.publish(middle, &error));
        auto root = validPackage(QStringLiteral("1.0.0"));
        root.set_identity("nested.root");
        root.mutable_definition()->set_graph_id("nested.root");
        root.add_dependencies()->set_identity("nested.middle");
        root.mutable_dependencies(0)->set_version("1.0.0");
        root.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(root).toStdString());
        QVERIFY(store.publish(root, &error));

        cme::runtime::GraphComponentPackageResolver resolver(&store);
        const auto initial = resolver.resolve(QStringLiteral("nested.root"), QStringLiteral("latest"));
        QVERIFY2(initial.diagnostics.isEmpty(), qPrintable(initial.diagnostics.join(QStringLiteral("; "))));
        QCOMPARE(initial.resolvedVersions.value(QStringLiteral("nested.child")), QStringLiteral("1.0.0"));
        auto childV2 = validPackage(QStringLiteral("2.0.0"));
        childV2.set_identity("nested.child");
        childV2.mutable_definition()->set_graph_id("nested.child");
        childV2.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(childV2).toStdString());
        QVERIFY(store.publish(childV2, &error));
        auto middleV2 = validPackage(QStringLiteral("2.0.0"));
        middleV2.set_identity("nested.middle");
        middleV2.mutable_definition()->set_graph_id("nested.middle");
        middleV2.add_dependencies()->set_identity("nested.child");
        middleV2.mutable_dependencies(0)->set_version("latest");
        middleV2.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(middleV2).toStdString());
        QVERIFY(store.publish(middleV2, &error));
        const auto pinned = resolver.resolve(QStringLiteral("nested.root"), QStringLiteral("latest"));
        QVERIFY2(pinned.diagnostics.isEmpty(), qPrintable(pinned.diagnostics.join(QStringLiteral("; "))));
        QCOMPARE(pinned.resolvedVersions.value(QStringLiteral("nested.child")), QStringLiteral("1.0.0"));

        auto broken = validPackage(QStringLiteral("1.0.0"));
        broken.set_identity("nested.broken");
        broken.mutable_definition()->set_graph_id("nested.broken");
        broken.add_dependencies()->set_identity("nested.missing");
        broken.mutable_dependencies(0)->set_version("1.0.0");
        broken.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(broken).toStdString());
        QVERIFY(store.publish(broken, &error));
        const auto failure = resolver.resolve(QStringLiteral("nested.broken"), QStringLiteral("1.0.0"));
        QVERIFY(!failure.diagnostics.isEmpty());
        QVERIFY(failure.diagnostics.first().contains(
            QStringLiteral("nested.broken@1.0.0 -> nested.missing@1.0.0")));
    }

    void managerCanConfigurePersistentPackageStore()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("manager-packages.pb"));
        {
            ComponentMapEditorManager manager;
            QVERIFY(manager.configureGraphComponentPackageStore(path));
            auto package = validPackage(QStringLiteral("1.0.0"));
            QVERIFY(manager.publishGraphComponentPackage(QByteArray::fromStdString(package.SerializeAsString())));
        }
        ComponentMapEditorManager reopened;
        QVERIFY(reopened.configureGraphComponentPackageStore(path));
        const QVariantList resolved = reopened.resolveGraphComponentPackages(
            QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"));
        QCOMPARE(resolved.size(), 1);
        QCOMPARE(resolved.first().toMap().value(QStringLiteral("version")).toString(), QStringLiteral("1.0.0"));
    }

    void managerPinsLatestResolutionAcrossCalls()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        ComponentMapEditorManager manager(directory.filePath(QStringLiteral("manager-pin.pb")));
        auto first = validPackage(QStringLiteral("1.0.0"));
        QVERIFY(manager.publishGraphComponentPackage(QByteArray::fromStdString(first.SerializeAsString())));
        const QVariantList initial = manager.resolveGraphComponentPackages(
            QStringLiteral("sample.pipeline"), QStringLiteral("latest"));
        QCOMPARE(initial.size(), 1);
        QCOMPARE(initial.first().toMap().value(QStringLiteral("version")).toString(), QStringLiteral("1.0.0"));

        auto second = validPackage(QStringLiteral("2.0.0"));
        QVERIFY(manager.publishGraphComponentPackage(QByteArray::fromStdString(second.SerializeAsString())));
        const QVariantList pinned = manager.resolveGraphComponentPackages(
            QStringLiteral("sample.pipeline"), QStringLiteral("latest"));
        QCOMPARE(pinned.size(), 1);
        QCOMPARE(pinned.first().toMap().value(QStringLiteral("version")).toString(), QStringLiteral("1.0.0"));
        QVERIFY(!manager.packageLatestChanges().isEmpty());
    }

    void managerRuntimeAcceptanceReportsConnectedAndDisconnectedFailures()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        ComponentMapEditorManager manager(directory.filePath(QStringLiteral("runtime-packages.pb")));
        manager.runtimeClient()->setTimeoutMs(100);
        manager.setRuntimeAddress(QStringLiteral("127.0.0.1:1"));
        QTest::qWait(20);
        QVERIFY(!manager.refreshRuntimeCatalog());
        QVERIFY(!manager.runtimeLastError().isEmpty());
        WorkflowPipelineBridge bridge(&manager);
        QVERIFY(bridge.recordSummary(QStringLiteral("sample-export"),
                                     QStringLiteral("sample-reject-export")).isEmpty());
        QVERIFY(!manager.runtimeLastError().isEmpty());
        QVERIFY(!manager.startRuntime());
        QVERIFY(!manager.runtimeLastError().isEmpty());

        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        const auto source = facade.createComponent(QStringLiteral("pipeline/validate"), 0, 0);
        const auto target = facade.createComponent(QStringLiteral("pipeline/export"), 160, 0);
        const auto route = facade.connectPorts(source, target);
        QVERIFY(!route.isEmpty());
        QVERIFY(facade.setConnectionOutputKey(route, QStringLiteral("rejects")));
        QVERIFY(!manager.deployAndActivate(facade.graph(), QStringLiteral("invalid-output-key")));
    }

    void managerRuntimeAcceptanceReadsCorePipelineSummary()
    {
        class Query final : public cme::runtime::v1::RuntimeQuery::Service {
        public:
            grpc::Status GetComponentStatus(grpc::ServerContext *,
                    const cme::runtime::v1::ComponentStatusRequest *request,
                    cme::runtime::v1::ComponentStatusResponse *response) override
            {
                response->set_found(true);
                response->set_component_id(request->component_id());
                response->set_component_type("pipeline/export");
                cme::pipeline::v1::RecordBatch batch;
                batch.set_schema_version(1);
                auto *record = batch.add_records();
                record->set_record_id(request->component_id() == "sample-export" ? "valid-1" : "reject-1");
                record->set_name(request->component_id() == "sample-export" ? "Ada Lovelace" : "Negative");
                record->set_amount(request->component_id() == "sample-export" ? 42.5 : -1.0);
                record->set_active(true);
                if (request->component_id() != "sample-export") {
                    record->set_rejected(true);
                    record->set_rejection_reason("negative_amount");
                }
                std::string bytes;
                batch.SerializeToString(&bytes);
                response->set_state(bytes);
                return grpc::Status::OK;
            }
        } query;
        grpc::ServerBuilder builder;
        int port = 0;
        builder.AddListeningPort("127.0.0.1:0", grpc::InsecureServerCredentials(), &port);
        builder.RegisterService(&query);
        auto server = builder.BuildAndStart();
        QVERIFY(server != nullptr);
        {
            ComponentMapEditorManager manager;
            manager.runtimeClient()->setTimeoutMs(500);
            manager.setRuntimeAddress(QStringLiteral("127.0.0.1:%1").arg(port));
            WorkflowPipelineBridge bridge(&manager);
            const QVariantMap summary = bridge.recordSummary(
                QStringLiteral("sample-export"), QStringLiteral("sample-reject-export"));
            QCOMPARE(summary.value(QStringLiteral("valid")).toList().size(), 1);
            QCOMPARE(summary.value(QStringLiteral("rejected")).toList().size(), 1);
            const QVariantMap valid = summary.value(QStringLiteral("valid")).toList().first().toMap();
            QCOMPARE(valid.value(QStringLiteral("recordId")).toString(), QStringLiteral("valid-1"));
            QCOMPARE(valid.value(QStringLiteral("name")).toString(), QStringLiteral("Ada Lovelace"));
            const QVariantMap rejected = summary.value(QStringLiteral("rejected")).toList().first().toMap();
            QVERIFY(rejected.value(QStringLiteral("rejected")).toBool());
            QCOMPARE(rejected.value(QStringLiteral("reason")).toString(), QStringLiteral("negative_amount"));
        }
        server->Shutdown();
    }

    void resolverReportsMissingDependenciesAndCycles()
    {
        cme::runtime::GraphComponentPackageStore store;
        QString error;
        auto missingParent = validPackage(QStringLiteral("1.0.0"));
        missingParent.set_identity("missing.parent");
        missingParent.mutable_definition()->set_graph_id("missing.parent");
        auto *missing = missingParent.add_dependencies();
        missing->set_identity("missing.child");
        missing->set_version("1.0.0");
        missingParent.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(missingParent).toStdString());
        QVERIFY(store.publish(missingParent, &error));
        cme::runtime::GraphComponentPackageResolver resolver(&store);
        auto result = resolver.resolve(QStringLiteral("missing.parent"), QStringLiteral("1.0.0"));
        QVERIFY(!result.diagnostics.isEmpty());
        QVERIFY(result.diagnostics.first().contains(QStringLiteral("dependency path")));

        auto a = validPackage(QStringLiteral("1.0.0"));
        a.set_identity("cycle.a");
        a.mutable_definition()->set_graph_id("cycle.a");
        auto *aToB = a.add_dependencies();
        aToB->set_identity("cycle.b");
        aToB->set_version("1.0.0");
        a.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(a).toStdString());
        auto b = validPackage(QStringLiteral("1.0.0"));
        b.set_identity("cycle.b");
        b.mutable_definition()->set_graph_id("cycle.b");
        auto *bToA = b.add_dependencies();
        bToA->set_identity("cycle.a");
        bToA->set_version("1.0.0");
        b.set_integrity_sha256(
            cme::editor::GraphComponentPackageContract::integrityDigest(b).toStdString());
        QVERIFY(store.publish(a, &error));
        QVERIFY(store.publish(b, &error));
        result = resolver.resolve(QStringLiteral("cycle.a"), QStringLiteral("1.0.0"));
        QVERIFY(!result.diagnostics.isEmpty());
        QVERIFY(result.diagnostics.first().contains(QStringLiteral("cycle.a@1.0.0 -> cycle.b@1.0.0 -> cycle.a@1.0.0")));
    }

    void publishedPipelinePackageCanBeInsertedIntoParentGraph()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        const QString ingest = facade.createComponent(QStringLiteral("pipeline/ingest"), 0, 0);
        const QString transform = facade.createComponent(QStringLiteral("pipeline/transform"), 160, 0);
        const QString validate = facade.createComponent(QStringLiteral("pipeline/validate"), 320, 0);
        const QString output = facade.createComponent(QStringLiteral("pipeline/export"), 480, 0);
        QVERIFY(!ingest.isEmpty() && !transform.isEmpty() && !validate.isEmpty() && !output.isEmpty());
        QVERIFY(!facade.connectPorts(ingest, transform).isEmpty());
        QVERIFY(!facade.connectPorts(transform, validate).isEmpty());
        QVERIFY(!facade.connectPorts(validate, output).isEmpty());
        const QVariantList mappings{
            QVariantMap{{QStringLiteral("publicId"), QStringLiteral("records-in")},
                        {QStringLiteral("internalInstanceId"), ingest},
                        {QStringLiteral("internalObjectId"), QStringLiteral("records-out")},
                        {QStringLiteral("messageType"), QStringLiteral("cme.pipeline.v1.RecordBatch")},
                        {QStringLiteral("direction"), static_cast<int>(cme::runtime::v1::PORT_DIRECTION_OUTPUT)}},
            QVariantMap{{QStringLiteral("publicId"), QStringLiteral("records-out")},
                        {QStringLiteral("internalInstanceId"), output},
                        {QStringLiteral("internalObjectId"), QStringLiteral("records-in")},
                        {QStringLiteral("messageType"), QStringLiteral("cme.pipeline.v1.RecordBatch")},
                        {QStringLiteral("direction"), static_cast<int>(cme::runtime::v1::PORT_DIRECTION_INPUT)}}};
        const QByteArray bytes = facade.exportGraphComponentPackage(
            QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"),
            QStringLiteral("Included Records Pipeline"), mappings, &error);
        QVERIFY2(!bytes.isEmpty(), qPrintable(error));

        cme::runtime::GraphComponentPackageStore store;
        QVERIFY2(store.importPackage(bytes, &error), qPrintable(error));
        const QByteArray published = store.exportPackage(QStringLiteral("sample.pipeline"),
                                                         QStringLiteral("1.0.0"), &error);
        QVERIFY2(!published.isEmpty(), qPrintable(error));
        QVERIFY2(facade.insertGraphComponentPackage(published, QStringLiteral("reuse-"), &error),
                 qPrintable(error));
        QCOMPARE(facade.graph()->componentCount(), 8);
        QCOMPARE(facade.graph()->connectionCount(), 6);
        QVERIFY(facade.graph()->componentById(QStringLiteral("reuse-") + ingest));
        QVERIFY(facade.graph()->componentById(QStringLiteral("reuse-") + output));
    }

    void facadeSnapshotIsIndependentAndPackageImportRoundTrips()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        const QString component = facade.createComponent(QStringLiteral("pipeline/ingest"), 0, 0);
        QVERIFY(!component.isEmpty());
        QVERIFY(facade.setComponentProperty(component, QStringLiteral("datasetId"), QStringLiteral("included-records-v1")));
        const QString original = facade.exportService()->exportToJson(facade.graph());
        const QVariantList mappings{QVariantMap{
            {QStringLiteral("publicId"), QStringLiteral("records-out")},
            {QStringLiteral("internalInstanceId"), component},
            {QStringLiteral("internalObjectId"), QStringLiteral("records-out")},
            {QStringLiteral("messageType"), QStringLiteral("cme.pipeline.v1.RecordBatch")},
            {QStringLiteral("direction"), static_cast<int>(cme::runtime::v1::PORT_DIRECTION_OUTPUT)}}};
        const QByteArray package = facade.packageService()->exportPackage(
            facade.graph(), QStringLiteral("sample.pipeline"), QStringLiteral("1.0.0"),
            QStringLiteral("Sample pipeline"), mappings, &error);
        QVERIFY2(!package.isEmpty(), qPrintable(error));
        QCOMPARE(facade.exportService()->exportToJson(facade.graph()), original);
        ComponentMapEditorFacade imported;
        QVERIFY2(imported.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(imported.packageService()->importPackage(imported.graph(), package, &error), qPrintable(error));
        QCOMPARE(imported.graph()->componentCount(), 1);
        QCOMPARE(imported.graph()->componentList().first()->componentIdentity(), QStringLiteral("pipeline/ingest"));
        QCOMPARE(imported.graph()->componentList().first()->dynamicPropertyValue(QStringLiteral("datasetId")).toString(),
                 QStringLiteral("included-records-v1"));
        QCOMPARE(imported.graph()->componentList().first()->ports().size(), 1);
    }
};

QTEST_MAIN(tst_GraphComponentPackage)
#include "tst_GraphComponentPackage.moc"

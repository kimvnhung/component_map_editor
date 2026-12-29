#include <QtTest>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QUrl>
#include <pipeline_record.pb.h>
#include <grpcpp/grpcpp.h>
#include <query.grpc.pb.h>

#include "EditorFacade.h"
#include "componentmapeditormanager.h"
#include "../customize_example/src/WorkflowPipelineBridge.h"
#include "services/ExportService.h"
#include "extensions/providers/customizecomponenttypeprovider.h"
#include "extensions/providers/customizeconnectionpolicyprovider.h"
#include "extensions/providers/customizevalidationprovider.h"
#include "extensions/providers/customizepropertyschemaprovider.h"
#include "services/DeploymentGraphExporter.h"

class tst_CustomizeExampleAuthoring : public QObject
{
    Q_OBJECT

private slots:
    void packageUiExposesResolutionDiagnosticsAndVersionChanges()
    {
        QFile qml(QStringLiteral(CME_CUSTOMIZE_QML_FILE));
        QVERIFY2(qml.open(QIODevice::ReadOnly), qPrintable(qml.errorString()));
        const QString source = QString::fromUtf8(qml.readAll());
        QVERIFY(source.contains(QStringLiteral("Resolve Package")));
        QVERIFY(source.contains(QStringLiteral("resolveGraphComponentPackages(")));
        QVERIFY(source.contains(QStringLiteral("editorManager.runtimeStatus !== \"stopped\" && !editorManager.stopRuntime()")));
        QVERIFY(source.contains(QStringLiteral("if (!editorManager.refreshRuntimeStatus())")));
        QVERIFY(source.contains(QStringLiteral("Core status refresh failed:")));
        QVERIFY(source.contains(QStringLiteral("Core could not stop before deployment:")));
        QVERIFY(source.contains(QStringLiteral("Package resolution failed:")));
        QVERIFY(source.contains(QStringLiteral("New package versions published:")));
        QVERIFY(source.contains(QStringLiteral("window.packageStatus")));
    }

    void mainQmlLoadsAndShowsDisconnectedSummary()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizeConnectionPolicyProvider policies;
        CustomizePropertySchemaProvider schemas;
        CustomizeValidationProvider validation;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerConnectionPolicy(&policies, &error), qPrintable(error));
        QVERIFY2(facade.registerPropertySchemaProvider(&schemas, &error), qPrintable(error));
        QVERIFY2(facade.registerValidationProvider(&validation, &error), qPrintable(error));
        ComponentMapEditorManager manager;
        manager.setRuntimeAddress(QStringLiteral("127.0.0.1:1"));

        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(COMPONENT_MAP_EDITOR_IMPORT_DIR));
        engine.rootContext()->setContextProperty(QStringLiteral("editorFacade"), &facade);
        engine.rootContext()->setContextProperty(QStringLiteral("editorManager"), &manager);
        engine.rootContext()->setContextProperty(QStringLiteral("sampleRecordsJson"), QStringLiteral("{\"records\":[]}"));
        QQmlComponent component(&engine);
        component.loadUrl(QUrl::fromLocalFile(QStringLiteral(CME_CUSTOMIZE_QML_FILE)));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QObject *root = component.create();
        QVERIFY2(root, qPrintable(component.errorString()));
        QVERIFY(QMetaObject::invokeMethod(root, "refreshCorePipelineSummary"));
        QVERIFY(QMetaObject::invokeMethod(root, "loadSamplePipeline"));
        QCOMPARE(facade.graph()->componentCount(), 5);
        QCOMPARE(facade.graph()->connectionCount(), 4);
        QVERIFY(QMetaObject::invokeMethod(root, "refreshCorePipelineSummary"));
        QCOMPARE(root->property("corePipelineSummary").toString(),
                 QStringLiteral("Core disconnected; no authoritative pipeline result"));
        const QVariantMap records = root->property("coreRecordSummary").toMap();
        QVERIFY(records.value(QStringLiteral("valid")).toList().isEmpty());
        QVERIFY(records.value(QStringLiteral("rejected")).toList().isEmpty());
        delete root;
    }

    void mainQmlShowsConnectedCoreSummary()
    {
        class Query final : public cme::runtime::v1::RuntimeQuery::Service {
        public:
            grpc::Status GetComponentStatus(grpc::ServerContext *,
                    const cme::runtime::v1::ComponentStatusRequest *request,
                    cme::runtime::v1::ComponentStatusResponse *response) override
            {
                response->set_found(true);
                response->set_component_id(request->component_id());
                cme::pipeline::v1::RecordBatch batch;
                batch.set_schema_version(1);
                auto *record = batch.add_records();
                record->set_record_id(request->component_id() == "sample-export" ? "valid-ui" : "reject-ui");
                record->set_name(request->component_id() == "sample-export" ? "Ada" : "Negative");
                record->set_amount(request->component_id() == "sample-export" ? 10.0 : -1.0);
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
        class Control final : public cme::runtime::v1::RuntimeControl::Service {
        public:
            grpc::Status GetRuntimeStatus(grpc::ServerContext *,
                    const cme::runtime::v1::RuntimeStatusRequest *,
                    cme::runtime::v1::RuntimeStatusResponse *response) override
            {
                response->set_success(true);
                response->set_runtime_id("main-qml-test");
                response->set_protocol_version("1.0");
                response->set_status(cme::runtime::v1::RUNTIME_STATUS_RUNNING);
                return grpc::Status::OK;
            }

            grpc::Status StartRuntime(grpc::ServerContext *,
                    const cme::runtime::v1::EmptyRequest *,
                    cme::runtime::v1::ControlResponse *response) override
            {
                response->set_success(true);
                response->set_status(cme::runtime::v1::RUNTIME_STATUS_RUNNING);
                return grpc::Status::OK;
            }

            grpc::Status StopRuntime(grpc::ServerContext *,
                    const cme::runtime::v1::EmptyRequest *,
                    cme::runtime::v1::ControlResponse *response) override
            {
                response->set_success(true);
                response->set_status(cme::runtime::v1::RUNTIME_STATUS_STOPPED);
                return grpc::Status::OK;
            }

            grpc::Status DeployGraph(grpc::ServerContext *,
                    const cme::runtime::v1::DeployGraphRequest *,
                    cme::runtime::v1::ControlResponse *response) override
            {
                response->set_success(true);
                return grpc::Status::OK;
            }

            grpc::Status ActivateGraph(grpc::ServerContext *,
                    const cme::runtime::v1::ActivateGraphRequest *,
                    cme::runtime::v1::ControlResponse *response) override
            {
                response->set_success(true);
                return grpc::Status::OK;
            }
        } control;
        grpc::ServerBuilder builder;
        int port = 0;
        builder.AddListeningPort("127.0.0.1:0", grpc::InsecureServerCredentials(), &port);
        builder.RegisterService(&query);
        builder.RegisterService(&control);
        auto server = builder.BuildAndStart();
        QVERIFY(server != nullptr);
        {
            ComponentMapEditorFacade facade;
            ComponentMapEditorManager manager;
            manager.runtimeClient()->setTimeoutMs(500);
            manager.setRuntimeAddress(QStringLiteral("127.0.0.1:%1").arg(port));
            QQmlEngine engine;
            engine.addImportPath(QStringLiteral(COMPONENT_MAP_EDITOR_IMPORT_DIR));
            engine.rootContext()->setContextProperty(QStringLiteral("editorFacade"), &facade);
            engine.rootContext()->setContextProperty(QStringLiteral("editorManager"), &manager);
            WorkflowPipelineBridge pipelineBridge(&manager);
            engine.rootContext()->setContextProperty(QStringLiteral("workflowPipelineBridge"), &pipelineBridge);
            engine.rootContext()->setContextProperty(QStringLiteral("sampleRecordsJson"), QStringLiteral("{\"records\":[]}"));
            QQmlComponent component(&engine);
            component.loadUrl(QUrl::fromLocalFile(QStringLiteral(CME_CUSTOMIZE_QML_FILE)));
            QVERIFY2(component.isReady(), qPrintable(component.errorString()));
            QObject *root = component.create();
            QVERIFY2(root, qPrintable(component.errorString()));
            QVERIFY(manager.refreshRuntimeStatus());
            QTRY_VERIFY(manager.runtimeConnected());
            root->setProperty("coreConnected", true);
            QVERIFY(QMetaObject::invokeMethod(root, "refreshCorePipelineSummary"));
            QCOMPARE(root->property("corePipelineSummary").toString(),
                     QStringLiteral("Core accepted 1 record(s) and rejected 1 record(s). Editor validation is separate."));
            const QVariantMap records = root->property("coreRecordSummary").toMap();
            QCOMPARE(records.value(QStringLiteral("valid")).toList().size(), 1);
            QCOMPARE(records.value(QStringLiteral("rejected")).toList().size(), 1);
            delete root;
        }
        server->Shutdown();
    }

    void deployValidatesFixtureBeforeCallingCore()
    {
        QFile qml(QStringLiteral(CME_CUSTOMIZE_QML_FILE));
        QVERIFY2(qml.open(QIODevice::ReadOnly), qPrintable(qml.errorString()));
        const QString source = QString::fromUtf8(qml.readAll());
        const int parse = source.indexOf("fixture = JSON.parse(sampleRecordsJson)");
        const int refreshStatus = source.indexOf("if (!editorManager.refreshRuntimeStatus())", parse);
        const int stopBeforeDeploy = source.indexOf("editorManager.runtimeStatus !== \"stopped\" && !editorManager.stopRuntime()", refreshStatus);
        const int deploy = source.indexOf("editorManager.deployAndActivate(graph, graphVersionField.text)", stopBeforeDeploy);
        QVERIFY(refreshStatus > parse);
        QVERIFY(stopBeforeDeploy > refreshStatus);
        QVERIFY(deploy > stopBeforeDeploy);
        QVERIFY(parse >= 0);
        QVERIFY(deploy > parse);
    }

    void includedSampleRecordsAreDeterministicAndExportable()
    {
        QFile fixture(QStringLiteral(CUSTOMIZE_SAMPLE_RECORDS_FILE));
        QVERIFY2(fixture.open(QIODevice::ReadOnly), qPrintable(fixture.errorString()));
        const QJsonDocument document = QJsonDocument::fromJson(fixture.readAll());
        QVERIFY(document.isObject());
        const QJsonObject root = document.object();
        QCOMPARE(root.value(QStringLiteral("dataset")).toString(), QStringLiteral("included-records-v1"));

        const QJsonArray records = root.value(QStringLiteral("records")).toArray();
        QCOMPARE(records.size(), 3);
        QSet<QString> ids;
        int validCount = 0;
        int rejectedCount = 0;
        QJsonArray exported;
        for (const QJsonValue &value : records) {
            const QJsonObject record = value.toObject();
            const QString id = record.value(QStringLiteral("recordId")).toString();
            QVERIFY(!id.isEmpty());
            QVERIFY(!ids.contains(id));
            ids.insert(id);

            const double amount = record.value(QStringLiteral("amount")).toDouble(-1.0);
            const QString normalizedName = record.value(QStringLiteral("name")).toString().trimmed().toUpper();
            QVERIFY(!normalizedName.isEmpty());
            if (amount >= 0.0) {
                ++validCount;
                QJsonObject output = record;
                output.insert(QStringLiteral("name"), normalizedName);
                exported.append(output);
            } else {
                ++rejectedCount;
            }
        }
        QCOMPARE(validCount, 2);
        QCOMPARE(rejectedCount, 1);
        QCOMPARE(exported.size(), 2);
        QCOMPARE(exported.at(0).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("ADA LOVELACE"));
        QCOMPARE(exported.at(1).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("GRACE HOPPER"));
    }

    void editingInteractionsPreserveUndoRedoAndConnections()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizeConnectionPolicyProvider policies;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerConnectionPolicy(&policies, &error), qPrintable(error));

        const QString startId = facade.createComponent(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypeStart), 0, 0);
        const QString processId = facade.createComponent(QStringLiteral("process"), 100, 0);
        const QString stopId = facade.createComponent(
            QString::fromLatin1(CustomizeComponentTypeProvider::TypeStop), 200, 0);
        QVERIFY(!startId.isEmpty());
        QVERIFY(!processId.isEmpty());
        QVERIFY(!stopId.isEmpty());

        const QString firstConnection = facade.connectPorts(startId, processId);
        const QString secondConnection = facade.connectPorts(processId, stopId);
        QVERIFY(!firstConnection.isEmpty());
        QVERIFY(!secondConnection.isEmpty());
        QCOMPARE(facade.graph()->connectionCount(), 2);

        const qreal oldX = facade.graph()->componentById(processId)->x();
        const qreal oldY = facade.graph()->componentById(processId)->y();
        QVariantList moves{QVariantMap{{QStringLiteral("id"), processId},
                                       {QStringLiteral("oldX"), oldX},
                                       {QStringLiteral("oldY"), oldY},
                                       {QStringLiteral("newX"), oldX + 35.0},
                                       {QStringLiteral("newY"), oldY + 20.0}}};
        QVERIFY(facade.controller()->commitMoveBatch(moves));
        QCOMPARE(facade.graph()->componentById(processId)->x(), oldX + 35.0);
        QCOMPARE(facade.graph()->componentById(processId)->y(), oldY + 20.0);
        facade.undoStack()->undo();
        QCOMPARE(facade.graph()->componentById(processId)->x(), oldX);
        QCOMPARE(facade.graph()->componentById(processId)->y(), oldY);
        facade.undoStack()->redo();
        QCOMPARE(facade.graph()->componentById(processId)->x(), oldX + 35.0);

        facade.undoStack()->pushRemoveConnection(facade.graph(), firstConnection);
        QVERIFY(!facade.graph()->connectionById(firstConnection));
        facade.undoStack()->undo();
        QVERIFY(facade.graph()->connectionById(firstConnection));
        facade.undoStack()->redo();
        QVERIFY(!facade.graph()->connectionById(firstConnection));
        facade.undoStack()->undo();

        QVERIFY(facade.removeComponent(processId));
        QVERIFY(!facade.graph()->componentById(processId));
        QCOMPARE(facade.graph()->connectionCount(), 0);
        facade.undoStack()->undo();
        QVERIFY(facade.graph()->componentById(processId));
        QCOMPARE(facade.graph()->connectionCount(), 2);
        facade.undoStack()->redo();
        QVERIFY(!facade.graph()->componentById(processId));
        QCOMPARE(facade.graph()->connectionCount(), 0);
    }

    void pipelineDescriptorsSchemasAndDeploymentContracts()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizePropertySchemaProvider schemas;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerPropertySchemaProvider(&schemas, &error), qPrintable(error));

        facade.graph()->setId(QStringLiteral("sample-pipeline"));
        const QString ingest = facade.createComponent(QStringLiteral("pipeline/ingest"), 0, 0);
        const QString transform = facade.createComponent(QStringLiteral("pipeline/transform"), 160, 0);
        const QString validate = facade.createComponent(QStringLiteral("pipeline/validate"), 320, 0);
        const QString output = facade.createComponent(QStringLiteral("pipeline/export"), 480, 0);
        const QString rejectedOutput = facade.createComponent(QStringLiteral("pipeline/export"), 480, 120);
        QVERIFY(!ingest.isEmpty()); QVERIFY(!transform.isEmpty());
        QVERIFY(!validate.isEmpty()); QVERIFY(!output.isEmpty()); QVERIFY(!rejectedOutput.isEmpty());
        QCOMPARE(facade.graph()->componentById(ingest)->componentIdentity(), QStringLiteral("pipeline/ingest"));
        QCOMPARE(facade.graph()->componentById(ingest)->componentVersion(), QStringLiteral("1.0.0"));
        QCOMPARE(facade.propertySchemaRegistry()->componentSchemaRows(QStringLiteral("pipeline/ingest")).size(), 1);
        QCOMPARE(facade.propertySchemaRegistry()->componentSchemaRows(QStringLiteral("pipeline/validate")).size(), 2);
        const QVariantMap pipelineDescriptor = facade.typeRegistry()->componentTypeDescriptor(QStringLiteral("pipeline/validate"));
        QCOMPARE(pipelineDescriptor.value(QStringLiteral("outputProperties")).toList().size(), 2);

        const QString c1 = facade.connectPorts(ingest, transform);
        const QString c2 = facade.connectPorts(transform, validate);
        const QString c3 = facade.connectPorts(validate, output);
        const QString c4 = facade.connectPorts(validate, rejectedOutput);
        QVERIFY(!c1.isEmpty()); QVERIFY(!c2.isEmpty()); QVERIFY(!c3.isEmpty()); QVERIFY(!c4.isEmpty());
        QVERIFY(facade.setConnectionOutputKey(c1, QStringLiteral("records")));
        QVERIFY(facade.setConnectionOutputKey(c2, QStringLiteral("records")));
        QVERIFY(facade.setConnectionOutputKey(c3, QStringLiteral("records")));
        QVERIFY(facade.setConnectionOutputKey(c4, QStringLiteral("rejects")));
        QVERIFY(!facade.setConnectionOutputKey(QStringLiteral("missing"), QStringLiteral("rejects")));
        QVERIFY(facade.setGraphIdentity(QStringLiteral("Included Records — Sample Pipeline")));
        QCOMPARE(facade.graph()->title(), QStringLiteral("Included Records — Sample Pipeline"));

        cme::editor::DeploymentGraphExporter::Options options;
        options.graphVersion = QStringLiteral("pipeline-v1");
        cme::runtime::v1::DeploymentGraph deployment;
        QVERIFY2(cme::editor::DeploymentGraphExporter::exportGraph(facade.graph(), options, &deployment, &error),
                 qPrintable(error));
        QCOMPARE(deployment.components_size(), 5);
        QCOMPARE(deployment.routes_size(), 4);
        QCOMPARE(QString::fromStdString(deployment.routes(2).output_key()), QStringLiteral("records"));
        QCOMPARE(QString::fromStdString(deployment.routes(3).output_key()), QStringLiteral("rejects"));
        QCOMPARE(QString::fromStdString(deployment.routes(0).source_port_id()), QStringLiteral("output"));
        QCOMPARE(QString::fromStdString(deployment.routes(0).target_port_id()), QStringLiteral("input"));
        QCOMPARE(deployment.routes(0).delivery_mode(), cme::runtime::v1::DELIVERY_MODE_AT_MOST_ONCE);
        QVERIFY(deployment.components(0).component_identity().empty());
        QCOMPARE(deployment.components(0).ports_size(), 1);
        QCOMPARE(QString::fromStdString(deployment.components(0).ports(0).port_id()), QStringLiteral("output"));
    }

    void pipelineConfigurationAndValidationAreFacadeVisible()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizePropertySchemaProvider schemas;
        CustomizeValidationProvider validation;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerPropertySchemaProvider(&schemas, &error), qPrintable(error));
        QVERIFY2(facade.registerValidationProvider(&validation, &error), qPrintable(error));

        const QString ingest = facade.createComponent(QStringLiteral("pipeline/ingest"), 0, 0);
        const QString transform = facade.createComponent(QStringLiteral("pipeline/transform"), 160, 0);
        const QString validate = facade.createComponent(QStringLiteral("pipeline/validate"), 320, 0);
        const QString output = facade.createComponent(QStringLiteral("pipeline/export"), 480, 0);
        QVERIFY(!ingest.isEmpty()); QVERIFY(!transform.isEmpty());
        QVERIFY(!validate.isEmpty()); QVERIFY(!output.isEmpty());
        QVERIFY(facade.setComponentProperty(ingest, QStringLiteral("datasetId"),
                                            QStringLiteral("included-records-v1")));
        QVERIFY(facade.setComponentProperty(transform, QStringLiteral("normalizeName"), true));
        QVERIFY(facade.setComponentProperty(validate, QStringLiteral("rejectNegativeAmounts"), true));
        QVERIFY(facade.validateGraph());
        QVERIFY(facade.validationService()->validationErrors(facade.graph()).isEmpty());

        QVERIFY(!facade.connectPorts(ingest, transform).isEmpty());
        QVERIFY(!facade.connectPorts(transform, validate).isEmpty());
        QVERIFY(!facade.connectPorts(validate, output).isEmpty());
        QVERIFY(facade.validateGraph());

        QVERIFY(facade.setComponentProperty(validate, QStringLiteral("rejectNegativeAmounts"), false));
        QVERIFY(facade.validateGraph());
        QVERIFY(facade.setComponentProperty(validate, QStringLiteral("rejectNegativeAmounts"), true));
        QVERIFY(facade.validateGraph());
        QVERIFY(facade.clearGraph());
        const QVariantList editorIssues = facade.validationErrors();
        QVERIFY(!editorIssues.isEmpty());
        bool foundMissingStartIssue = false;
        for (const QVariant &value : editorIssues) {
            const QVariantMap issue = value.toMap();
            if (issue.value(QStringLiteral("code")).toString() == QStringLiteral("W001"))
                foundMissingStartIssue = true;
        }
        QVERIFY(foundMissingStartIssue);
        QVERIFY(!facade.validateGraph());
    }

    void facadeOutputKeyMutationSupportsUndoRedo()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        const QString source = facade.createComponent(QStringLiteral("pipeline/validate"), 0, 0);
        const QString target = facade.createComponent(QStringLiteral("pipeline/export"), 180, 0);
        QVERIFY(!source.isEmpty());
        QVERIFY(!target.isEmpty());
        const QString connectionId = facade.connectPorts(source, target);
        QVERIFY(!connectionId.isEmpty());
        facade.undoStack()->clear();

        QVERIFY(facade.setConnectionOutputKey(connectionId, QStringLiteral("records")));
        QCOMPARE(facade.graph()->connectionById(connectionId)->outputKey(), QStringLiteral("records"));
        QVERIFY(facade.setConnectionOutputKey(connectionId, QStringLiteral("rejects")));
        QCOMPARE(facade.graph()->connectionById(connectionId)->outputKey(), QStringLiteral("rejects"));
        QVERIFY(!facade.setConnectionOutputKey(connectionId, QStringLiteral("unknown")));
        QCOMPARE(facade.graph()->connectionById(connectionId)->outputKey(), QStringLiteral("rejects"));
        QCOMPARE(facade.undoStack()->count(), 1);
        facade.undoStack()->undo();
        QCOMPARE(facade.graph()->connectionById(connectionId)->outputKey(), QString());
        facade.undoStack()->redo();
        QCOMPARE(facade.graph()->connectionById(connectionId)->outputKey(), QStringLiteral("rejects"));
        QVERIFY(!facade.setConnectionOutputKey(QStringLiteral("missing"), QStringLiteral("rejects")));
    }

    void pipelineGraphJsonPreservesDescriptorAndOutputSelection()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        const QString source = facade.createComponent(QStringLiteral("pipeline/validate"), 0, 0);
        const QString target = facade.createComponent(QStringLiteral("pipeline/export"), 180, 0);
        const QString connectionId = facade.connectPorts(source, target);
        QVERIFY(!connectionId.isEmpty());
        facade.graph()->connectionById(connectionId)->setOutputKey(QStringLiteral("rejects"));
        const QString json = facade.exportService()->exportToJson(facade.graph());
        QVERIFY(!json.isEmpty());

        ComponentMapEditorFacade reopened;
        QVERIFY2(reopened.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY(reopened.exportService()->importFromJson(reopened.graph(), json));
        QCOMPARE(reopened.graph()->componentCount(), 2);
        QCOMPARE(reopened.graph()->connectionCount(), 1);
        QCOMPARE(reopened.graph()->componentList().first()->componentIdentity(), QStringLiteral("pipeline/validate"));
        QCOMPARE(reopened.graph()->componentList().first()->descriptorMetadata().value(QStringLiteral("ports")).toList().size(), 2);
        QCOMPARE(reopened.graph()->connectionList().first()->outputKey(), QStringLiteral("rejects"));
    }

    void domainWorkflowUsesEditorFacade()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizeConnectionPolicyProvider policies;
        CustomizeValidationProvider validation;
        QString error;

        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerConnectionPolicy(&policies, &error), qPrintable(error));
        QVERIFY2(facade.registerValidationProvider(&validation, &error), qPrintable(error));

        const QString start = facade.createComponent(QString::fromLatin1(CustomizeComponentTypeProvider::TypeStart), 0, 0);
        const QString process = facade.createComponent(QStringLiteral("process"), 100, 0);
        const QString stop = facade.createComponent(QString::fromLatin1(CustomizeComponentTypeProvider::TypeStop), 200, 0);
        QVERIFY(!start.isEmpty());
        QVERIFY(!process.isEmpty());
        QVERIFY(!stop.isEmpty());

        QVERIFY(facade.setComponentProperty(process, QStringLiteral("inputNumber"), 7));
        const QString clone = facade.cloneComponent(process, 0, 80);
        QVERIFY(!clone.isEmpty());

        QVERIFY(!facade.connectPorts(start, process).isEmpty());
        QVERIFY(!facade.connectPorts(process, stop).isEmpty());
        QVERIFY(facade.validateGraph());

        ExportService exporter;
        const QString artifact = exporter.exportToJson(facade.graph());
        QVERIFY(artifact.contains(QStringLiteral("components")));
        QVERIFY(artifact.contains(QStringLiteral("connections")));
    }
    void orderWorkflowUsesPublicFacadeAndPersistsLoops()
    {
        ComponentMapEditorFacade facade;
        CustomizeComponentTypeProvider types;
        CustomizeConnectionPolicyProvider policies;
        CustomizeValidationProvider validation;
        CustomizePropertySchemaProvider schemas;
        QString error;
        QVERIFY2(facade.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY2(facade.registerConnectionPolicy(&policies, &error), qPrintable(error));
        QVERIFY2(facade.registerValidationProvider(&validation, &error), qPrintable(error));
        QVERIFY2(facade.registerPropertySchemaProvider(&schemas, &error), qPrintable(error));
        const QString intake = facade.createComponent("order/intake", 0, 0);
        const QString inventory = facade.createComponent("order/inventory-check", 200, 0);
        const QString packing = facade.createComponent("order/packing", 400, 0);
        const QString shipment = facade.createComponent("order/shipment", 600, 0);
        const QString delivery = facade.createComponent("order/delivery", 800, 0);
        const QString exportStage = facade.createComponent("order/export", 1000, 0);
        const QString inventoryRecovery = facade.createComponent("order/inventory-recovery", 400, 180);
        const QString deliveryRetry = facade.createComponent("order/delivery-retry", 800, 180);
        QVERIFY(!intake.isEmpty()); QVERIFY(!inventory.isEmpty()); QVERIFY(!packing.isEmpty());
        QVERIFY(!shipment.isEmpty()); QVERIFY(!delivery.isEmpty()); QVERIFY(!exportStage.isEmpty());
        QVERIFY(!inventoryRecovery.isEmpty()); QVERIFY(!deliveryRetry.isEmpty());
        QVERIFY(facade.propertySchemaRegistry()->componentSchemaRows("order/delivery-retry").size() > 0);
        for (const auto &pair : QList<QPair<QString, QString>>{
                {intake, inventory}, {inventory, packing}, {packing, shipment}, {shipment, delivery},
                {delivery, exportStage}, {inventory, inventoryRecovery}, {inventoryRecovery, inventory},
                {delivery, deliveryRetry}, {deliveryRetry, shipment}})
            QVERIFY2(!facade.connectPorts(pair.first, pair.second).isEmpty(), qPrintable(error));
        const QString json = facade.exportService()->exportToJson(facade.graph());
        QVERIFY(json.contains("order/inventory-recovery"));
        QVERIFY(json.contains("order/delivery-retry"));
        ComponentMapEditorFacade reopened;
        QVERIFY2(reopened.registerComponentType(&types, &error), qPrintable(error));
        QVERIFY(reopened.exportService()->importFromJson(reopened.graph(), json));
        QCOMPARE(reopened.graph()->componentCount(), 8);
        QCOMPARE(reopened.graph()->connectionCount(), 9);
    }
};

QTEST_MAIN(tst_CustomizeExampleAuthoring)
#include "tst_CustomizeExampleAuthoring.moc"

#include <QtTest>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include "EditorFacade.h"
#include "services/ExportService.h"
#include "extensions/providers/customizecomponenttypeprovider.h"
#include "extensions/providers/customizeconnectionpolicyprovider.h"
#include "extensions/providers/customizevalidationprovider.h"

class tst_CustomizeExampleAuthoring : public QObject
{
    Q_OBJECT

private slots:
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
};

QTEST_MAIN(tst_CustomizeExampleAuthoring)
#include "tst_CustomizeExampleAuthoring.moc"

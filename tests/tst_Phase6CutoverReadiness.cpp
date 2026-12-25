#include <QFile>
#include <QtTest>

#ifndef CME_SOURCE_DIR
#define CME_SOURCE_DIR "."
#endif

namespace {

QString readTextFile(const QString &relativePath)
{
    QFile file(QStringLiteral(CME_SOURCE_DIR) + QStringLiteral("/") + relativePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(file.readAll());
}

} // namespace

class tst_Phase6CutoverReadiness : public QObject
{
    Q_OBJECT

private slots:
    void managerDoesNotExposeSandbox();
    void productionExampleUsesRuntimePanel();
    void exampleQmlUsesPublishedClearOperation();
    void exampleQmlAuthoringUsesPublishedOperations();
    void editorBuildSourcesExcludeExecutionStack();
};

void tst_Phase6CutoverReadiness::managerDoesNotExposeSandbox()
{
    const QString header = readTextFile(QStringLiteral("component_map_editor/componentmapeditormanager.h"));
    QVERIFY2(!header.isEmpty(), "Could not read component map editor manager header");
    QVERIFY2(!header.contains(QStringLiteral("GraphExecutionSandbox")),
             "Production manager must not expose the local execution sandbox");
    QVERIFY2(!header.contains(QStringLiteral("executionSandbox")),
             "Production manager must not expose an executionSandbox property");
}

void tst_Phase6CutoverReadiness::productionExampleUsesRuntimePanel()
{
    const QString mainQml = readTextFile(QStringLiteral("customize_example/qml/Main.qml"));
    QVERIFY2(!mainQml.isEmpty(), "Could not read customize example QML");
    QVERIFY2(mainQml.contains(QStringLiteral("ExecutionPanel")),
             "Customize example must retain the runtime execution panel");
    QVERIFY2(!mainQml.contains(QStringLiteral("executionSandbox")),
             "Customize example must not access the local execution sandbox");
}

void tst_Phase6CutoverReadiness::exampleQmlUsesPublishedClearOperation()
{
    const QString mainQml = readTextFile(QStringLiteral("customize_example/qml/Main.qml"));
    QVERIFY2(!mainQml.isEmpty(), "Could not read customize example QML");
    QVERIFY2(mainQml.contains(QStringLiteral("editorFacade.clearGraph()")),
             "Customize example must clear graph through the published facade API");
    QVERIFY2(!mainQml.contains(QStringLiteral("graph.clear()")),
             "Customize example must not directly clear graph domain state");
    QVERIFY2(!mainQml.contains(QStringLiteral("undoStack.clear()")),
             "Customize example must not discard undo history to bypass mutation boundary");
}

void tst_Phase6CutoverReadiness::exampleQmlAuthoringUsesPublishedOperations()
{
    const QString mainQml = readTextFile(QStringLiteral("customize_example/qml/Main.qml"));
    QVERIFY2(!mainQml.isEmpty(), "Could not read customize example QML");
    QVERIFY2(mainQml.contains(QStringLiteral("exportToJson")),
             "Customize example must serialize graph state through the public export service");
    QVERIFY2(mainQml.contains(QStringLiteral("importFromJson")),
             "Customize example must restore graph state through the public export service");
    QVERIFY2(mainQml.contains(QStringLiteral("editorManager.reloadComponentTypes()")),
             "Customize example must reload provider-backed component types through the manager");
    QVERIFY2(mainQml.contains(QStringLiteral("editorManager.deployAndActivate(")),
             "Customize example must deploy through the public manager API");
    QVERIFY2(mainQml.contains(QStringLiteral("editorManager.refreshRuntimeCatalog()")),
             "Customize example must refresh the runtime catalog through the public manager API");
    QVERIFY2(mainQml.contains(QStringLiteral("validator.validationErrors(")),
             "Customize example must request editor validation through the public service");
    QVERIFY2(!mainQml.contains(QStringLiteral("graph.addComponent")),
             "Customize example must not add components by direct domain mutation");
    QVERIFY2(!mainQml.contains(QStringLiteral("graph.addConnection")),
             "Customize example must not add connections by direct domain mutation");
    QVERIFY2(!mainQml.contains(QStringLiteral("graph.removeComponent")),
             "Customize example must not remove components by direct domain mutation");
    QVERIFY2(!mainQml.contains(QStringLiteral("graph.removeConnection")),
             "Customize example must not remove connections by direct domain mutation");
    QVERIFY2(!mainQml.contains(QStringLiteral("component.x =")),
             "Customize example must not write component geometry directly");
    QVERIFY2(!mainQml.contains(QStringLiteral("component.y =")),
             "Customize example must not write component geometry directly");
}

void tst_Phase6CutoverReadiness::editorBuildSourcesExcludeExecutionStack()
{
    const QString cmake = readTextFile(QStringLiteral("component_map_editor/CMakeLists.txt"));
    QVERIFY2(!cmake.isEmpty(), "Could not read editor CMake file");
    QVERIFY2(!cmake.contains(QStringLiteral("cme_editor_compat")),
             "Legacy simulator compatibility target must be removed");
    QVERIFY2(!cmake.contains(QStringLiteral("GraphExecutionSandbox")),
             "Production editor must not reference GraphExecutionSandbox");
    QVERIFY2(!cmake.contains(QStringLiteral("ActorMailboxExecutionEngine")),
             "Production editor must not reference actor execution");
}

QTEST_MAIN(tst_Phase6CutoverReadiness)
#include "tst_Phase6CutoverReadiness.moc"

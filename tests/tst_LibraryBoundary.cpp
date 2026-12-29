#include <QtTest>
#include <QFile>

class tst_LibraryBoundary : public QObject {
    Q_OBJECT
private slots:
    void editorManifestExcludesExampleSources();
    void runtimeManifestExcludesExampleExtensions();
};

static QString source(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(file.readAll());
}

void tst_LibraryBoundary::editorManifestExcludesExampleSources()
{
    const QString text = source(QStringLiteral(CME_SOURCE_DIR "/component_map_editor/CMakeLists.txt"));
    QVERIFY(!text.isEmpty());
    QVERIFY(!text.contains(QStringLiteral("sample_pack")));
    QVERIFY(!text.contains(QStringLiteral("pipeline_record.proto")));
}

void tst_LibraryBoundary::runtimeManifestExcludesExampleExtensions()
{
    const QString text = source(QStringLiteral(CME_SOURCE_DIR "/component_map_runtime/CMakeLists.txt"));
    QVERIFY(!text.isEmpty());
    QVERIFY(!text.contains(QStringLiteral("OrderFulfillmentExtension")));
    QVERIFY(!text.contains(QStringLiteral("RecordPipelineExtension")));
}

QTEST_MAIN(tst_LibraryBoundary)
#include "tst_LibraryBoundary.moc"

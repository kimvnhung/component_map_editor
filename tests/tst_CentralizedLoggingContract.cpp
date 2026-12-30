#include <QtTest/QtTest>
#include <algorithm>

#include "../component_map_editor/models/LogSessionStore.h"

class CentralizedLoggingContractTest final : public QObject
{
    Q_OBJECT
private slots:
    void retainsMaximumAndEvictsOldest();
    void filtersByLevelAndSearchableFields();
    void ordersByTimestampThenSequence();
    void normalizesUnknownLevel();
    void retainsAndSearchesGrpcFailureFields();
};

namespace
{
LogRecord record(std::uint64_t sequence, std::int64_t timestamp, const char *level,
                 const char *source, const char *context, const char *message)
{
    LogRecord value;
    value.sequence = sequence;
    value.timestamp_ms = timestamp;
    value.level = level;
    value.source = source;
    value.context = context;
    value.message = message;
    return value;
}
}

void CentralizedLoggingContractTest::retainsMaximumAndEvictsOldest()
{
    LogSessionStore store;
    for (int i = 0; i < LogSessionStore::MaxRecords + 1; ++i)
        store.append(record(0, i, "info", "editor", "test", qPrintable(QString::number(i))));

    QCOMPARE(store.size(), LogSessionStore::MaxRecords);
    const auto rows = store.records();
    QCOMPARE(rows.first().toMap().value("message").toString(), QStringLiteral("10000"));
    QVERIFY(std::none_of(rows.cbegin(), rows.cend(), [](const QVariant &row) {
        return row.toMap().value("message").toString() == QStringLiteral("0");
    }));
}

void CentralizedLoggingContractTest::filtersByLevelAndSearchableFields()
{
    LogSessionStore store;
    store.append(record(0, 1, "warning", "core", "ROUTE_X", "Connection failed"));
    store.append(record(0, 2, "info", "editor", "canvas", "Ready"));

    QCOMPARE(store.filteredRecords({QStringLiteral("warning")}, {}).size(), 1);
    QCOMPARE(store.filteredRecords({}, QStringLiteral("route_x")).size(), 1);
    QCOMPARE(store.filteredRecords({QStringLiteral("warning")}, QStringLiteral("FAILED")).size(), 1);
    QCOMPARE(store.filteredRecords({QStringLiteral("info")}, QStringLiteral("core")).size(), 0);
}

void CentralizedLoggingContractTest::ordersByTimestampThenSequence()
{
    LogSessionStore store;
    store.append(record(0, 100, "info", "editor", "same", "older"));
    store.append(record(0, 100, "info", "editor", "same", "newer"));
    store.append(record(0, 200, "info", "editor", "later", "latest"));

    const auto rows = store.records();
    QCOMPARE(rows.at(0).toMap().value("message").toString(), QStringLiteral("latest"));
    QCOMPARE(rows.at(1).toMap().value("message").toString(), QStringLiteral("newer"));
    QCOMPARE(rows.at(2).toMap().value("message").toString(), QStringLiteral("older"));
}

void CentralizedLoggingContractTest::retainsAndSearchesGrpcFailureFields()
{
    LogSessionStore store;
    LogRecord failure = record(0, 1700000000000, "error", "editor",
                               "gRPC RuntimeControl.GetRuntimeStatus status=14",
                               "runtime unavailable");
    failure.code = "GRPC_14";
    store.append(failure);

    QCOMPARE(store.filteredRecords({QStringLiteral("error")}, QStringLiteral("grpc")).size(), 1);
    QCOMPARE(store.filteredRecords({}, QStringLiteral("runtimecontrol.getruntimestatus")).size(), 1);
    QCOMPARE(store.filteredRecords({}, QStringLiteral("GRPC_14")).size(), 1);
    QCOMPARE(store.filteredRecords({}, QStringLiteral("runtime unavailable")).size(), 1);
    QCOMPARE(store.filteredRecords({QStringLiteral("warning")}, {}).size(), 0);
    QCOMPARE(store.size(), 1);
}

void CentralizedLoggingContractTest::normalizesUnknownLevel()
{
    LogSessionStore store;
    store.append(record(0, 1, "verbose-custom", "core", "ctx", "message"));

    const auto rows = store.records();
    QCOMPARE(rows.size(), 1);
    QCOMPARE(rows.first().toMap().value("level").toString(), QStringLiteral("unknown"));
    QCOMPARE(store.filteredRecords({QStringLiteral("unknown")}, {}).size(), 1);
}

QTEST_MAIN(CentralizedLoggingContractTest)
#include "tst_CentralizedLoggingContract.moc"

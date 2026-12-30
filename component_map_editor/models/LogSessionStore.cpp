#include "LogSessionStore.h"

#include <algorithm>
#include <QMutexLocker>

namespace {
QString levelFor(const std::string &level)
{
    const QString value = QString::fromStdString(level).toLower();
    static const QSet<QString> known{QStringLiteral("trace"), QStringLiteral("debug"),
                                    QStringLiteral("info"), QStringLiteral("warning"),
                                    QStringLiteral("error"), QStringLiteral("critical")};
    return known.contains(value) ? value : QStringLiteral("unknown");
}
}

QString LogSessionStore::normalizedLevel(const QString &level)
{
    return levelFor(level.toStdString());
}

QString LogSessionStore::searchableText(const LogRecord &record)
{
    return QString::fromStdString(record.message + " " + record.source + " "
                                   + record.context + " " + record.code).toCaseFolded();
}

QVariantMap LogSessionStore::toVariant(const LogRecord &record)
{
    return {{QStringLiteral("sequence"), QVariant::fromValue<qulonglong>(record.sequence)},
            {QStringLiteral("createdAt"), QVariant::fromValue<qlonglong>(record.timestamp_ms)},
            {QStringLiteral("timestamp"), QVariant::fromValue<qlonglong>(record.timestamp_ms)},
            {QStringLiteral("level"), normalizedLevel(QString::fromStdString(record.level))},
            {QStringLiteral("source"), QString::fromStdString(record.source)},
            {QStringLiteral("code"), QString::fromStdString(record.code)},
            {QStringLiteral("context"), QString::fromStdString(record.context)},
            {QStringLiteral("message"), QString::fromStdString(record.message)}};
}

QVariantList LogSessionStore::records() const
{
    return filteredRecords({}, {});
}

int LogSessionStore::size() const
{
    QMutexLocker locker(&m_mutex);
    return m_records.size();
}

QVariantList LogSessionStore::filteredRecords(const QSet<QString> &levels,
                                               const QString &keyword) const
{
    QMutexLocker locker(&m_mutex);
    const QString foldedKeyword = keyword.toCaseFolded();
    QVariantList result;
    QList<LogRecord> ordered = m_records;
    std::stable_sort(ordered.begin(), ordered.end(), [](const LogRecord &left, const LogRecord &right) {
        if (left.timestamp_ms != right.timestamp_ms)
            return left.timestamp_ms > right.timestamp_ms;
        return left.sequence > right.sequence;
    });
    for (auto it = ordered.cbegin(); it != ordered.cend(); ++it) {
        const QString level = normalizedLevel(QString::fromStdString(it->level));
        if (!levels.isEmpty() && !levels.contains(level))
            continue;
        if (!foldedKeyword.isEmpty() && !searchableText(*it).contains(foldedKeyword))
            continue;
        result.append(toVariant(*it));
    }
    return result;
}

void LogSessionStore::append(const LogRecord &input)
{
    QMutexLocker locker(&m_mutex);
    LogRecord record = input;
    record.sequence = ++m_nextSequence;
    if (record.source.empty()) record.source = "editor";
    m_records.append(std::move(record));
    while (m_records.size() > MaxRecords)
        m_records.removeFirst();
}

void LogSessionStore::clear()
{
    QMutexLocker locker(&m_mutex);
    m_records.clear();
    m_nextSequence = 0;
}

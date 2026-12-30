#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QMutex>

#include <base_log.h>

class LogSessionStore
{
public:
    static constexpr int MaxRecords = 10000;

    QVariantList records() const;
    QVariantList filteredRecords(const QSet<QString> &levels, const QString &keyword) const;
    void append(const LogRecord &record);
    void clear();
    int size() const;

private:
    static QString normalizedLevel(const QString &level);
    static QString searchableText(const LogRecord &record);
    static QVariantMap toVariant(const LogRecord &record);

    QList<LogRecord> m_records;
    std::uint64_t m_nextSequence = 0;
    mutable QMutex m_mutex;
};

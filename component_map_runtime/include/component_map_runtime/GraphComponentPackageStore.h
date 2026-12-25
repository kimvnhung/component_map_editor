#ifndef COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_STORE_H
#define COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_STORE_H

#include <graph_component_package.pb.h>

#include <QReadWriteLock>
#include <QString>
#include <QStringList>
#include <QHash>

namespace cme::runtime
{

class GraphComponentPackageStore
{
public:
    bool publish(const cme::package::v1::GraphComponentPackage &package,
                 QString *error = nullptr);
    bool importPackage(const QByteArray &bytes, QString *error = nullptr);
    QByteArray exportPackage(const QString &identity, const QString &version,
                             QString *error = nullptr) const;
    bool resolve(const QString &identity, const QString &versionOrLatest,
                 cme::package::v1::GraphComponentPackage *package,
                 QString *error = nullptr) const;
    bool publishCatalog(const QString &catalogId,
                        const QList<cme::package::v1::GraphComponentPackage> &packages,
                        QString *error = nullptr);
    bool openConfigured(const QString &filePath, QString *error = nullptr);
    bool saveConfigured(QString *error = nullptr) const;
    bool setStoragePath(const QString &filePath, QString *error = nullptr);
    QString storagePath() const { return m_storagePath; }
    QList<cme::package::v1::GraphComponentPackage> catalog(const QString &catalogId) const;
    QStringList latestChanges() const;
    QStringList takeLatestChanges();
    void clearLatestChanges();
    bool resolveLatest(const QString &identity, const QString &versionOrLatest,
                       cme::package::v1::GraphComponentPackage *package,
                       QHash<QString, QString> *deploymentPins, QString *error = nullptr) const;

private:
    static QString key(const QString &identity, const QString &version);
    mutable QReadWriteLock m_lock;
    QHash<QString, cme::package::v1::GraphComponentPackage> m_packages;
    QHash<QString, QList<cme::package::v1::GraphComponentPackage>> m_catalogs;
    QStringList m_latestChanges;
    QString m_storagePath;
};

} // namespace cme::runtime

#endif // COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_STORE_H

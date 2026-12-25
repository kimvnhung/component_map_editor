#include "component_map_runtime/GraphComponentPackageStore.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QReadLocker>
#include <QSaveFile>
#include <QWriteLocker>
#include <QSet>
#include <QDir>
#include <QRegularExpression>

namespace cme::runtime
{
namespace
{
bool versionGreater(const QString &candidate, const QString &current)
{
    static const QRegularExpression pattern(QStringLiteral("^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(?:-([0-9A-Za-z.-]+))?(?:\\+[0-9A-Za-z.-]+)?$"));
    const auto left = pattern.match(candidate);
    const auto right = pattern.match(current);
    if (!left.hasMatch() || !right.hasMatch())
        return candidate > current;
    for (int i = 1; i <= 3; ++i) {
        const auto a = left.captured(i).toULongLong();
        const auto b = right.captured(i).toULongLong();
        if (a != b) return a > b;
    }
    const QString leftPre = left.captured(4);
    const QString rightPre = right.captured(4);
    if (leftPre.isEmpty() != rightPre.isEmpty()) return leftPre.isEmpty();
    if (leftPre.isEmpty()) return false;
    const auto a = leftPre.split(QLatin1Char('.'));
    const auto b = rightPre.split(QLatin1Char('.'));
    const int count = qMax(a.size(), b.size());
    for (int i = 0; i < count; ++i) {
        if (i >= a.size()) return true;
        if (i >= b.size()) return false;
        bool aNumeric = false, bNumeric = false;
        const auto an = a[i].toULongLong(&aNumeric);
        const auto bn = b[i].toULongLong(&bNumeric);
        if (aNumeric && bNumeric) {
            if (an != bn) return an > bn;
        } else if (aNumeric != bNumeric) {
            return !aNumeric;
        } else if (a[i] != b[i]) {
            return a[i] > b[i];
        }
    }
    return false;
}
}

QString GraphComponentPackageStore::key(const QString &identity, const QString &version)
{
    return identity + QLatin1Char('@') + version;
}

bool GraphComponentPackageStore::publish(
    const cme::package::v1::GraphComponentPackage &package, QString *error)
{
    const auto &definition = package.definition();
    if (package.identity().empty() || package.version().empty() || package.name().empty()
        || definition.graph_id() != package.identity() || definition.graph_version() != package.version()) {
        if (error)
            *error = QStringLiteral("Package identity, name, and matching immutable definition are required.");
        return false;
    }
    auto canonical = package;
    const auto digest = QByteArray::fromStdString(canonical.integrity_sha256());
    canonical.clear_integrity_sha256();
    const auto expected = QCryptographicHash::hash(
        QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256);
    if (digest.size() != 32 || digest != expected) {
        if (error)
            *error = QStringLiteral("Package integrity check failed.");
        return false;
    }
    const QString identity = QString::fromStdString(package.identity());
    const QString version = QString::fromStdString(package.version());
    QWriteLocker lock(&m_lock);
    const QString packageKey = key(identity, version);
    const auto existing = m_packages.constFind(packageKey);
    if (existing != m_packages.cend() && existing->SerializeAsString() != package.SerializeAsString()) {
        if (error)
            *error = QStringLiteral("Published package versions are immutable.");
        return false;
    }
    if (existing == m_packages.cend()) {
        for (auto it = m_packages.cbegin(); it != m_packages.cend(); ++it) {
            if (it->identity() == package.identity() && it->version() != package.version()) {
                m_latestChanges.append(identity + QStringLiteral(": ")
                                       + QString::fromStdString(it->version())
                                       + QStringLiteral(" -> ") + version);
            }
        }
    }
    const auto previousPackages = m_packages;
    const auto previousChanges = m_latestChanges;
    m_packages.insert(packageKey, package);
    if (!m_storagePath.isEmpty() && !saveConfigured(error)) {
        m_packages = previousPackages;
        m_latestChanges = previousChanges;
        return false;
    }
    if (error)
        error->clear();
    return true;
}

bool GraphComponentPackageStore::importPackage(const QByteArray &bytes, QString *error)
{
    cme::package::v1::GraphComponentPackage package;
    if (!package.ParseFromArray(bytes.constData(), bytes.size())) {
        if (error)
            *error = QStringLiteral("Package payload is not valid protobuf data.");
        return false;
    }
    return publish(package, error);
}

bool GraphComponentPackageStore::publishCatalog(
    const QString &catalogId,
    const QList<cme::package::v1::GraphComponentPackage> &packages,
    QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (catalogId.trimmed().isEmpty())
        return fail(QStringLiteral("Catalog identity is required."));

    QHash<QString, cme::package::v1::GraphComponentPackage> candidatePackages;
    QSet<QString> unique;
    for (const auto &package : packages) {
        const auto &definition = package.definition();
        if (package.identity().empty() || package.version().empty() || package.name().empty()
            || definition.graph_id() != package.identity()
            || definition.graph_version() != package.version())
            return fail(QStringLiteral("Package identity, name, and matching immutable definition are required."));
        auto canonical = package;
        const auto digest = QByteArray::fromStdString(canonical.integrity_sha256());
        canonical.clear_integrity_sha256();
        const auto expected = QCryptographicHash::hash(
            QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256);
        if (digest.size() != 32 || digest != expected)
            return fail(QStringLiteral("Package integrity check failed."));
        const QString itemKey = key(QString::fromStdString(package.identity()),
                                    QString::fromStdString(package.version()));
        if (unique.contains(itemKey))
            return fail(QStringLiteral("Catalog package identities and versions must be unique."));
        unique.insert(itemKey);
        candidatePackages.insert(itemKey, package);
    }

    QWriteLocker lock(&m_lock);
    for (auto it = candidatePackages.cbegin(); it != candidatePackages.cend(); ++it) {
        const auto existing = m_packages.constFind(it.key());
        if (existing != m_packages.cend()
            && existing->SerializeAsString() != it->SerializeAsString())
            return fail(QStringLiteral("Published package versions are immutable."));
    }
    const auto previousPackages = m_packages;
    const auto previousCatalogs = m_catalogs;
    const auto previousChanges = m_latestChanges;
    for (auto it = candidatePackages.cbegin(); it != candidatePackages.cend(); ++it) {
        if (!m_packages.contains(it.key())) {
            for (auto existing = m_packages.cbegin(); existing != m_packages.cend(); ++existing) {
                if (existing->identity() == it->identity()
                    && existing->version() != it->version()) {
                    m_latestChanges.append(QString::fromStdString(it->identity())
                                           + QStringLiteral(": ")
                                           + QString::fromStdString(existing->version())
                                           + QStringLiteral(" -> ")
                                           + QString::fromStdString(it->version()));
                }
            }
        }
        m_packages.insert(it.key(), it.value());
    }
    m_catalogs.insert(catalogId, packages);
    if (!m_storagePath.isEmpty() && !saveConfigured(error)) {
        m_packages = previousPackages;
        m_catalogs = previousCatalogs;
        m_latestChanges = previousChanges;
        return false;
    }
    if (error)
        error->clear();
    return true;
}

QList<cme::package::v1::GraphComponentPackage>
GraphComponentPackageStore::catalog(const QString &catalogId) const
{
    QReadLocker lock(&m_lock);
    return m_catalogs.value(catalogId);
}

QStringList GraphComponentPackageStore::latestChanges() const
{
    QReadLocker lock(&m_lock);
    return m_latestChanges;
}

QStringList GraphComponentPackageStore::takeLatestChanges()
{
    QWriteLocker lock(&m_lock);
    const QStringList changes = m_latestChanges;
    m_latestChanges.clear();
    return changes;
}

void GraphComponentPackageStore::clearLatestChanges()
{
    QWriteLocker lock(&m_lock);
    m_latestChanges.clear();
}

bool GraphComponentPackageStore::resolveLatest(
    const QString &identity, const QString &versionOrLatest,
    cme::package::v1::GraphComponentPackage *package,
    QHash<QString, QString> *deploymentPins, QString *error) const
{
    if (!package || !deploymentPins) {
        if (error)
            *error = QStringLiteral("Package output and deployment pin map are required.");
        return false;
    }
    const QString concreteVersion = versionOrLatest == QStringLiteral("latest")
        ? deploymentPins->value(identity) : versionOrLatest;
    if (!concreteVersion.isEmpty())
        return resolve(identity, concreteVersion, package, error);
    if (!resolve(identity, versionOrLatest, package, error))
        return false;
    deploymentPins->insert(identity, QString::fromStdString(package->version()));
    return true;
}

bool GraphComponentPackageStore::setStoragePath(const QString &filePath, QString *error)
{
    if (filePath.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Package-store path is required.");
        return false;
    }
    if (!openConfigured(filePath, error))
        return false;
    QWriteLocker lock(&m_lock);
    m_storagePath = QFileInfo(filePath).absoluteFilePath();
    return true;
}

bool GraphComponentPackageStore::openConfigured(const QString &filePath, QString *error)
{
    QFile file(filePath);
    if (!file.exists()) {
        if (error) error->clear();
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    cme::package::v1::PackageStoreSnapshot snapshot;
    const QByteArray bytes = file.readAll();
    if (!snapshot.ParseFromArray(bytes.constData(), bytes.size())) {
        if (error) *error = QStringLiteral("Configured package-store snapshot is invalid.");
        return false;
    }
    QHash<QString, cme::package::v1::GraphComponentPackage> packages;
    for (const auto &package : snapshot.packages()) {
        QString validationError;
        auto canonical = package;
        const auto digest = QByteArray::fromStdString(canonical.integrity_sha256());
        canonical.clear_integrity_sha256();
        if (package.identity().empty() || package.version().empty() || digest.size() != 32
            || digest != QCryptographicHash::hash(
                QByteArray::fromStdString(canonical.SerializeAsString()), QCryptographicHash::Sha256)) {
            if (error) *error = QStringLiteral("Configured package-store contains an invalid package.");
            return false;
        }
        const QString packageKey = key(QString::fromStdString(package.identity()),
                                       QString::fromStdString(package.version()));
        if (packages.contains(packageKey)) {
            if (error) *error = QStringLiteral("Configured package-store contains duplicate versions.");
            return false;
        }
        packages.insert(packageKey, package);
    }
    QHash<QString, QList<cme::package::v1::GraphComponentPackage>> catalogs;
    for (const auto &catalog : snapshot.catalogs()) {
        QList<cme::package::v1::GraphComponentPackage> items;
        for (const auto &package : catalog.packages()) {
            const QString packageKey = key(QString::fromStdString(package.identity()),
                                           QString::fromStdString(package.version()));
            if (!packages.contains(packageKey)
                || packages.value(packageKey).SerializeAsString() != package.SerializeAsString()) {
                if (error) *error = QStringLiteral("Configured catalog references a missing or changed package.");
                return false;
            }
            items.append(package);
        }
        catalogs.insert(QString::fromStdString(catalog.catalog_id()), items);
    }
    QWriteLocker lock(&m_lock);
    m_packages = std::move(packages);
    m_catalogs = std::move(catalogs);
    m_storagePath = QFileInfo(filePath).absoluteFilePath();
    if (error) error->clear();
    return true;
}

bool GraphComponentPackageStore::saveConfigured(QString *error) const
{
    if (m_storagePath.isEmpty()) {
        if (error) *error = QStringLiteral("Package-store path is not configured.");
        return false;
    }
    cme::package::v1::PackageStoreSnapshot snapshot;
    for (auto it = m_packages.cbegin(); it != m_packages.cend(); ++it)
        *snapshot.add_packages() = it.value();
    for (auto it = m_catalogs.cbegin(); it != m_catalogs.cend(); ++it) {
        auto *catalog = snapshot.add_catalogs();
        catalog->set_catalog_id(it.key().toStdString());
        for (const auto &package : it.value()) *catalog->add_packages() = package;
    }
    std::string encoded;
    if (!snapshot.SerializeToString(&encoded)) {
        if (error) *error = QStringLiteral("Could not encode package-store snapshot.");
        return false;
    }
    const QFileInfo info(m_storagePath);
    if (!QDir().mkpath(info.absolutePath())) {
        if (error) *error = QStringLiteral("Could not create package-store directory.");
        return false;
    }
    QSaveFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(encoded.data(), static_cast<qint64>(encoded.size())) != static_cast<qint64>(encoded.size())
        || !file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    if (error) error->clear();
    return true;
}

QByteArray GraphComponentPackageStore::exportPackage(
    const QString &identity, const QString &version, QString *error) const
{
    QReadLocker lock(&m_lock);
    const auto package = m_packages.constFind(key(identity, version));
    if (package == m_packages.cend()) {
        if (error)
            *error = QStringLiteral("Package version is not available.");
        return {};
    }
    if (error)
        error->clear();
    return QByteArray::fromStdString(package->SerializeAsString());
}

bool GraphComponentPackageStore::resolve(
    const QString &identity, const QString &versionOrLatest,
    cme::package::v1::GraphComponentPackage *package, QString *error) const
{
    if (!package) {
        if (error)
            *error = QStringLiteral("Package output is required.");
        return false;
    }
    QReadLocker lock(&m_lock);
    QString version = versionOrLatest;
    if (versionOrLatest == QStringLiteral("latest")) {
        version.clear();
        for (auto it = m_packages.cbegin(); it != m_packages.cend(); ++it) {
            const QString candidate = QString::fromStdString(it->version());
            if (QString::fromStdString(it->identity()) == identity
                && (version.isEmpty() || versionGreater(candidate, version)))
                version = candidate;
        }
    }
    const auto found = m_packages.constFind(key(identity, version));
    if (found == m_packages.cend()) {
        if (error)
            *error = QStringLiteral("Package dependency not found: %1@%2").arg(identity, version);
        return false;
    }
    *package = *found;
    if (error)
        error->clear();
    return true;
}

} // namespace cme::runtime

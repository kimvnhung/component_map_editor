#include "component_map_runtime/GraphComponentPackageResolver.h"

#include <QHash>
#include <QSet>
#include <functional>

namespace cme::runtime
{

GraphComponentPackageResolver::GraphComponentPackageResolver(const GraphComponentPackageStore *store)
    : m_store(store)
{
}

ResolvedGraphComponentPackages GraphComponentPackageResolver::resolve(
    const QString &identity, const QString &versionOrLatest) const
{
    ResolvedGraphComponentPackages result;
    if (!m_store) {
        result.diagnostics.append(QStringLiteral("Package store is not configured."));
        return result;
    }
    QHash<QString, cme::package::v1::GraphComponentPackage> packages;
    QSet<QString> visiting;
    QStringList path;
    std::function<bool(const QString &, const QString &)> visit =
        [&](const QString &packageId, const QString &requestedVersion) {
            cme::package::v1::GraphComponentPackage package;
            QString error;
            const QString effectiveVersion = requestedVersion == QStringLiteral("latest")
                ? m_pinnedVersions.value(packageId, requestedVersion) : requestedVersion;
            if (!m_store->resolve(packageId, effectiveVersion, &package, &error)) {
                QStringList failurePath = path;
                failurePath.append(packageId + QLatin1Char('@') + requestedVersion);
                result.diagnostics.append(error + QStringLiteral("; dependency path: ")
                                          + failurePath.join(QStringLiteral(" -> ")));
                return false;
            }
            const QString key = QString::fromStdString(package.identity()) + QLatin1Char('@')
                                + QString::fromStdString(package.version());
            const QString resolvedIdentity = QString::fromStdString(package.identity());
            const QString resolvedVersion = QString::fromStdString(package.version());
            result.resolvedVersions.insert(resolvedIdentity, resolvedVersion);
            if (visiting.contains(key)) {
                QStringList cyclePath = path;
                cyclePath.append(key);
                result.diagnostics.append(QStringLiteral("Dependency cycle: ")
                                          + cyclePath.join(QStringLiteral(" -> ")));
                return false;
            }
            if (packages.contains(key))
                return true;
            visiting.insert(key);
            path.append(key);
            for (const auto &dependency : package.dependencies()) {
                if (!visit(QString::fromStdString(dependency.identity()),
                           QString::fromStdString(dependency.version())))
                    return false;
            }
            path.removeLast();
            visiting.remove(key);
            packages.insert(key, package);
            return true;
        };
    if (visit(identity, versionOrLatest)) {
        for (auto it = packages.cbegin(); it != packages.cend(); ++it)
            result.packages.append(it.value());
        if (!result.resolvedVersions.isEmpty()) {
            if (versionOrLatest == QStringLiteral("latest") && !m_pinnedVersions.contains(identity))
                m_pinnedVersions = result.resolvedVersions;
        }
    }
    return result;
}

void GraphComponentPackageResolver::pin(const QHash<QString, QString> &versions)
{
    m_pinnedVersions = versions;
}

void GraphComponentPackageResolver::clearPins()
{
    m_pinnedVersions.clear();
}

} // namespace cme::runtime

#ifndef COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_RESOLVER_H
#define COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_RESOLVER_H

#include "component_map_runtime/GraphComponentPackageStore.h"

#include <QHash>
#include <QList>
#include <QSet>
#include <QStringList>

namespace cme::runtime
{

struct ResolvedGraphComponentPackages
{
    QList<cme::package::v1::GraphComponentPackage> packages;
    QStringList diagnostics;
    QHash<QString, QString> resolvedVersions;
};

class GraphComponentPackageResolver
{
public:
    explicit GraphComponentPackageResolver(const GraphComponentPackageStore *store);
    ResolvedGraphComponentPackages resolve(const QString &identity,
                                           const QString &versionOrLatest) const;
    void pin(const QHash<QString, QString> &versions);
    void clearPins();

private:
    const GraphComponentPackageStore *m_store = nullptr;
    mutable QHash<QString, QString> m_pinnedVersions;
};

} // namespace cme::runtime

#endif // COMPONENT_MAP_RUNTIME_GRAPH_COMPONENT_PACKAGE_RESOLVER_H

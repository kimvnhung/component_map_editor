#ifndef GRAPH_COMPONENT_PACKAGE_CONTRACT_H
#define GRAPH_COMPONENT_PACKAGE_CONTRACT_H

#include <graph_component_package.pb.h>
#include "models/GraphModel.h"

#include <QByteArray>
#include <QList>
#include <QString>

namespace cme::editor
{

struct GraphComponentPackageMapping
{
    QString publicId;
    QString internalInstanceId;
    QString internalObjectId;
    QString schemaJson;
    QString messageType;
    int direction = 0;
    bool configuration = false;
};

class GraphComponentPackageContract
{
public:
    static QByteArray integrityDigest(const cme::package::v1::GraphComponentPackage &package);
    static bool createSnapshot(const GraphModel *graph, const QString &identity,
                               const QString &version, const QString &name,
                               const QList<GraphComponentPackageMapping> &mappings,
                               cme::package::v1::GraphComponentPackage *package,
                               QString *error = nullptr);
    static bool validate(const cme::package::v1::GraphComponentPackage &package,
                         QString *error = nullptr);
};

} // namespace cme::editor

#endif // GRAPH_COMPONENT_PACKAGE_CONTRACT_H

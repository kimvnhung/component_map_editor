#ifndef GRAPH_COMPONENT_PACKAGE_SERVICE_H
#define GRAPH_COMPONENT_PACKAGE_SERVICE_H

#include "extensions/contracts/GraphComponentPackageContract.h"
#include "services/ExportService.h"

#include <QObject>

class GraphComponentPackageService : public QObject
{
    Q_OBJECT
public:
    explicit GraphComponentPackageService(QObject *parent = nullptr);
    Q_INVOKABLE QByteArray exportPackage(GraphModel *graph, const QString &identity,
                                         const QString &version, const QString &name,
                                         const QVariantList &mappings, QString *error = nullptr);
    Q_INVOKABLE bool importPackage(GraphModel *graph, const QByteArray &bytes,
                                   QString *error = nullptr);
    Q_INVOKABLE bool decodePackage(const QByteArray &bytes, GraphModel *graph,
                                   QString *error = nullptr);
private:
    ExportService m_graphJson;
};

#endif // GRAPH_COMPONENT_PACKAGE_SERVICE_H

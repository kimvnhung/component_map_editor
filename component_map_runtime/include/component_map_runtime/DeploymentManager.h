#ifndef COMPONENT_MAP_RUNTIME_DEPLOYMENT_MANAGER_H
#define COMPONENT_MAP_RUNTIME_DEPLOYMENT_MANAGER_H

#include "component_map_runtime/ComponentCatalog.h"
#include "component_map_runtime/FlattenCompiler.h"
#include "component_map_runtime/GraphComponentPackageStore.h"
#include "component_map_runtime/RuntimeHandlerRegistry.h"
#include "component_map_runtime/RuntimeService.h"

#include <deployment.pb.h>

namespace cme::runtime
{

class DeploymentManager
{
public:
    explicit DeploymentManager(RuntimeService *runtimeService,
                               const RuntimeHandlerRegistry *registry = nullptr,
                               const ComponentCatalog *catalog = nullptr,
                               const GraphComponentPackageStore *packageStore = nullptr);

    cme::runtime::v1::DeploymentValidationResult deploy(
        const cme::runtime::v1::DeploymentGraph &graph);
    cme::runtime::v1::DeploymentValidationResult activate();

    bool hasStagedGraph() const;
    bool hasActiveGraph() const;
    const cme::runtime::v1::DeploymentGraph &stagedGraph() const;
    const cme::runtime::v1::DeploymentGraph &activeGraph() const;
    const ExecutionPlan &activePlan() const;

private:
    RuntimeService *m_runtimeService = nullptr;
    const RuntimeHandlerRegistry *m_registry = nullptr;
    const ComponentCatalog *m_catalog = nullptr;
    const GraphComponentPackageStore *m_packageStore = nullptr;
    QHash<QString, QString> m_stagedPackagePins;
    QHash<QString, QString> m_activePackagePins;
    cme::runtime::v1::DeploymentGraph m_stagedGraph;
    cme::runtime::v1::DeploymentGraph m_activeGraph;
    ExecutionPlan m_stagedPlan;
    ExecutionPlan m_activePlan;
    bool m_hasStagedGraph = false;
    bool m_hasStagedPlan = false;
    bool m_hasActivePlan = false;
    bool m_hasActiveGraph = false;
};

} // namespace cme::runtime

#endif // COMPONENT_MAP_RUNTIME_DEPLOYMENT_MANAGER_H

#include "component_map_runtime/DeploymentManager.h"

#include "component_map_runtime/DeploymentValidator.h"
#include "component_map_runtime/FlattenCompiler.h"
#include "component_map_runtime/GraphComponentPackageResolver.h"

namespace
{
void addFlattenIssues(cme::runtime::v1::DeploymentValidationResult *result,
                      const cme::runtime::FlattenResult &flatten)
{
    for (const auto &item : flatten.issues)
    {
        auto *issue = result->add_issues();
        issue->set_code(item.code.toStdString());
        issue->set_severity(cme::runtime::v1::DEPLOYMENT_VALIDATION_SEVERITY_ERROR);
        issue->set_field_path(item.fieldPath.toStdString());
        issue->set_message(item.message.toStdString());
    }
}

void addManagerIssue(cme::runtime::v1::DeploymentValidationResult *result,
                     const char *code,
                     const char *path,
                     const char *message)
{
    auto *issue = result->add_issues();
    issue->set_code(code);
    issue->set_severity(cme::runtime::v1::DEPLOYMENT_VALIDATION_SEVERITY_ERROR);
    issue->set_field_path(path);
    issue->set_message(message);
}
}

namespace cme::runtime
{

DeploymentManager::DeploymentManager(RuntimeService *runtimeService,
                                     const RuntimeHandlerRegistry *registry,
                                     const ComponentCatalog *catalog,
                                     const GraphComponentPackageStore *packageStore)
    : m_runtimeService(runtimeService)
    , m_registry(registry)
    , m_catalog(catalog)
    , m_packageStore(packageStore)
{
}

cme::runtime::v1::DeploymentValidationResult DeploymentManager::deploy(
    const cme::runtime::v1::DeploymentGraph &graph)
{
    cme::runtime::v1::DeploymentValidationResult result;
    auto candidate = graph;
    QHash<QString, QString> deploymentPins = m_activePackagePins;
    QHash<QString, cme::package::v1::GraphComponentPackage> resolvedPackages;
    QStringList resolutionErrors;
    for (auto &instance : *candidate.mutable_components()) {
        const QString identity = QString::fromStdString(instance.component_identity());
        const QString requestedIdentity = identity.isEmpty()
            ? QString::fromStdString(instance.composite_graph_id()) : identity;
        if (requestedIdentity.isEmpty())
            continue;
        if (!identity.isEmpty() && m_catalog) {
            QString catalogError;
            if (!m_catalog->resolve(identity, QString::fromStdString(instance.component_version()), &catalogError).identity.isEmpty())
                continue;
        }
        const QString requested = instance.component_version().empty()
            ? QStringLiteral("latest") : QString::fromStdString(instance.component_version());
        if (requested == QStringLiteral("latest") && m_activePackagePins.contains(requestedIdentity))
            deploymentPins.insert(requestedIdentity, m_activePackagePins.value(requestedIdentity));
        if (!m_packageStore) {
            if (requested == QStringLiteral("latest"))
                resolutionErrors.append(QStringLiteral("Package store is not configured for %1.").arg(requestedIdentity));
            continue;
        }
        cme::runtime::GraphComponentPackageResolver resolver(m_packageStore);
        resolver.pin(deploymentPins);
        const auto resolved = resolver.resolve(requestedIdentity, requested);
        if (!resolved.diagnostics.isEmpty()) {
            resolutionErrors.append(resolved.diagnostics);
            continue;
        }
        for (const auto &package : resolved.packages)
            resolvedPackages.insert(QString::fromStdString(package.identity()) + QLatin1Char('@')
                                        + QString::fromStdString(package.version()), package);
        deploymentPins.insert(resolved.resolvedVersions);
        const auto resolvedVersion = resolved.resolvedVersions.value(requestedIdentity);
        if (resolvedVersion.isEmpty()) {
            resolutionErrors.append(QStringLiteral("Package resolver returned no version for %1.").arg(identity));
            continue;
        }
        instance.set_component_version(resolvedVersion.toStdString());
        instance.set_resolution_policy("exact");
        if (identity.isEmpty()) {
            instance.set_composite_graph_version(resolvedVersion.toStdString());
        } else {
            instance.set_composite_graph_id(identity.toStdString());
            instance.set_composite_graph_version(resolvedVersion.toStdString());
        }
    }
    for (auto &instance : *candidate.mutable_components()) {
        if (!instance.component_identity().empty() || instance.composite_graph_id().empty())
            continue;
        const QString identity = QString::fromStdString(instance.composite_graph_id());
        const QString version = QString::fromStdString(instance.composite_graph_version());
        if (!m_packageStore) {
            resolutionErrors.append(QStringLiteral("Package store is not configured for %1@%2.")
                                        .arg(identity, version));
            continue;
        }
        GraphComponentPackageResolver resolver(m_packageStore);
        resolver.pin(deploymentPins);
        const auto resolved = resolver.resolve(identity, version);
        if (!resolved.diagnostics.isEmpty()) {
            resolutionErrors.append(resolved.diagnostics);
            continue;
        }
        for (const auto &package : resolved.packages)
            resolvedPackages.insert(QString::fromStdString(package.identity()) + QLatin1Char('@')
                                        + QString::fromStdString(package.version()), package);
        deploymentPins.insert(resolved.resolvedVersions);
    }
    for (const auto &message : resolutionErrors)
        addManagerIssue(&result, "PACKAGE_RESOLUTION_FAILED", "components", message.toUtf8().constData());
    if (!resolutionErrors.isEmpty()) {
        result.set_valid(false);
        return result;
    }

    for (const auto &package : resolvedPackages) {
        const auto &definition = package.definition();
        bool exists = false;
        for (const auto &existing : candidate.graph_definitions())
            exists = exists || (existing.graph_id() == definition.graph_id()
                                && existing.graph_version() == definition.graph_version());
        if (!exists)
            *candidate.add_graph_definitions() = definition;
    }

    QSet<QString> materializedDefinitions;
    for (const auto &definition : candidate.graph_definitions())
        materializedDefinitions.insert(QString::fromStdString(definition.graph_id()) + QLatin1Char('@')
                                       + QString::fromStdString(definition.graph_version()));
    for (int i = 0; i < candidate.graph_definitions_size(); ++i) {
        QList<QPair<QString, QString>> references;
        for (const auto &component : candidate.graph_definitions(i).components()) {
            if (!component.composite_graph_id().empty() && !component.composite_graph_version().empty())
                references.append({QString::fromStdString(component.composite_graph_id()),
                                   QString::fromStdString(component.composite_graph_version())});
        }
        for (const auto &[identity, version] : references) {
            const QString key = identity + QLatin1Char('@') + version;
            if (materializedDefinitions.contains(key))
                continue;
            if (!m_packageStore) {
                resolutionErrors.append(QStringLiteral("Package store is not configured for %1.").arg(key));
                continue;
            }
            GraphComponentPackageResolver resolver(m_packageStore);
            resolver.pin(deploymentPins);
            const auto resolved = resolver.resolve(identity, version);
            if (!resolved.diagnostics.isEmpty()) {
                resolutionErrors.append(resolved.diagnostics);
                continue;
            }
            deploymentPins.insert(resolved.resolvedVersions);
            for (const auto &package : resolved.packages) {
                const QString packageKey = QString::fromStdString(package.identity()) + QLatin1Char('@')
                                           + QString::fromStdString(package.version());
                if (!materializedDefinitions.contains(packageKey)) {
                    *candidate.add_graph_definitions() = package.definition();
                    materializedDefinitions.insert(packageKey);
                }
            }
        }
    }
    if (!resolutionErrors.isEmpty()) {
        for (const auto &message : resolutionErrors)
            addManagerIssue(&result, "PACKAGE_RESOLUTION_FAILED", "graph_definitions", message.toUtf8().constData());
        result.set_valid(false);
        return result;
    }

    DeploymentValidator validator(m_registry, m_catalog);
    result = validator.validate(candidate);
    if (!result.valid())
        return result;

    if (m_hasActiveGraph && candidate.graph_version() == m_activeGraph.graph_version())
    {
        addManagerIssue(&result, "GRAPH_VERSION_ALREADY_ACTIVE", "graph_version",
                        "Graph version is already active.");
        result.set_valid(false);
        return result;
    }

    const auto flatten = FlattenCompiler().compile(candidate);
    if (!flatten.valid)
    {
        addFlattenIssues(&result, flatten);
        result.set_valid(false);
        return result;
    }

    m_stagedGraph = candidate;
    m_stagedPlan = flatten.plan;
    m_stagedPackagePins = deploymentPins;
    m_hasStagedGraph = true;
    m_hasStagedPlan = true;
    return result;
}

cme::runtime::v1::DeploymentValidationResult DeploymentManager::activate()
{
    cme::runtime::v1::DeploymentValidationResult result;
    if (!m_runtimeService)
    {
        addManagerIssue(&result, "RUNTIME_SERVICE_REQUIRED", "runtime_service",
                        "Runtime service must be provided.");
        result.set_valid(false);
        return result;
    }
    if (!m_hasStagedGraph)
    {
        addManagerIssue(&result, "GRAPH_NOT_STAGED", "graph",
                        "A valid graph must be deployed before activation.");
        result.set_valid(false);
        return result;
    }
    if (m_runtimeService->status() != cme::runtime::v1::RUNTIME_STATUS_STOPPED)
    {
        addManagerIssue(&result, "RUNTIME_MUST_BE_STOPPED", "runtime.status",
                        "Graph activation requires a stopped runtime.");
        result.set_valid(false);
        return result;
    }
    if (!m_hasStagedPlan)
    {
        addManagerIssue(&result, "EXECUTION_PLAN_NOT_READY", "execution_plan",
                        "The staged graph has no valid execution plan.");
        result.set_valid(false);
        return result;
    }

    m_activeGraph = m_stagedGraph;
    m_activePlan = m_stagedPlan;
    m_activePackagePins = m_stagedPackagePins;
    m_hasActiveGraph = true;
    m_hasActivePlan = true;
    result.set_valid(true);
    return result;
}

bool DeploymentManager::hasStagedGraph() const
{
    return m_hasStagedGraph;
}

bool DeploymentManager::hasActiveGraph() const
{
    return m_hasActiveGraph;
}

const cme::runtime::v1::DeploymentGraph &DeploymentManager::stagedGraph() const
{
    return m_stagedGraph;
}

const cme::runtime::v1::DeploymentGraph &DeploymentManager::activeGraph() const
{
    return m_activeGraph;
}

const ExecutionPlan &DeploymentManager::activePlan() const
{
    return m_activePlan;
}

} // namespace cme::runtime

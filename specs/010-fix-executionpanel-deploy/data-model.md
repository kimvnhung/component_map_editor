# Data Model: ExecutionPanel Deployment Selection

## Deployment Operation

Represents one user-triggered deployment request from the ExecutionPanel.

| Field | Type | Rules |
|---|---|---|
| graph | `GraphModel*` | Required; must refer to the graph currently bound to the panel. |
| graph version | `QString` | Required after trimming; blank values are rejected before runtime calls. |
| deployment graph | `DeploymentGraph` | Exported snapshot of the graph; carries the trimmed graph version and validated components/routes. |
| runtime response | `ControlResponse` | Reports success or the first failure from stop, deploy, or activate. |
| runtime status | `RuntimeStatusResponse` | Refreshed after successful activation to show the active graph version. |

### Lifecycle

1. **Idle** — no deployment operation is running.
2. **Preparing** — validate graph context, graph version, and current runtime state.
3. **Stopping** — if the runtime is not stopped, request stop before deployment.
4. **Deploying** — submit the exported graph to the runtime.
5. **Activating** — activate the staged graph while the runtime is stopped.
6. **Refreshing** — obtain current runtime status after activation.
7. **Succeeded** — report success and expose the active graph version.
8. **Failed** — preserve an actionable error, do not report success, and return to Idle.

Only one operation may be active at a time. A repeated Deploy selection while an operation is active is ignored or disabled and must not create another runtime request.

## Graph

The editor graph selected for deployment. Its identity and component/connection data are exported through `DeploymentGraphExporter`.

### Validation rules

- Graph reference must not be null.
- Graph identifier must be non-empty after trimming.
- Each component must have a unique, non-empty instance identifier and component type.
- Graph version must be non-empty after trimming.
- Existing exporter and runtime validation rules remain authoritative; invalid graphs cannot be activated.

## Runtime State

The runtime state relevant to the operation:

- **Stopped**: required before activation.
- **Running**: must be stopped before deployment activation.
- **Unavailable/unknown**: deployment fails with an actionable connection or status error.
- **Active graph version**: updated from the post-activation status refresh.

## Relationships

- An `ExecutionPanel` binds one current `Graph`.
- One `Deployment Operation` exports one graph snapshot and targets one graph version.
- A successful operation updates one `Runtime State` active graph version.
- A failed operation leaves the previously active runtime graph unchanged, except for any explicit stop requested as a deployment prerequisite.

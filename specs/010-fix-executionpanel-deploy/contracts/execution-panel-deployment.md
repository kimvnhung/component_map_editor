# ExecutionPanel Deployment Contract

## Public manager operation

`ComponentMapEditorManager::deployAndActivate(GraphModel *graph, const QString &graphVersion)` remains the public operation used by `ExecutionPanel`.

### Preconditions

- `graph` is non-null and is the graph bound to the panel.
- `graphVersion`, after trimming, is non-empty.
- The manager has a configured runtime client.

### Behavior

1. Read the current runtime state.
2. If the runtime is not stopped, stop it before deployment.
3. Export and validate an independent deployment snapshot using the supplied graph version.
4. Submit the snapshot for deployment.
5. Activate the staged graph.
6. Refresh runtime status and active graph version.

### Success contract

- Returns `true` only when stop (if required), deployment, activation, and status refresh all succeed.
- Clears the previous runtime error.
- Makes the active graph version observable through the existing runtime status properties.

### Failure contract

- Returns `false` when the graph, graph version, runtime connection, stop request, deployment, activation, or status refresh fails.
- Preserves an actionable error through `runtimeLastError`.
- Does not present a success state or activate an invalid graph.
- Must not send duplicate requests for a second Deploy selection while the first operation is active.

## QML panel contract

`DeploymentPanel` receives:

- `manager`: the public editor manager object.
- `graph`: the current graph object.
- `graphVersion`: the default version shown to the user.

The Deploy control invokes the public manager operation with the current graph and edited version. The panel does not call runtime RPCs directly and does not contain domain-specific deployment logic.

## Compatibility

No protobuf or gRPC schema change is required. Existing `DeployGraph`, `ActivateGraph`, `StopRuntime`, and `GetRuntimeStatus` contracts remain unchanged. The change is backward-compatible for applications that already use the public manager operation.

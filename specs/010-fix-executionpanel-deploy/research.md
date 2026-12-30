# Research: ExecutionPanel Deployment Selection

## Decision 1: Keep deployment orchestration in the editor manager and make the panel a thin trigger

- **Decision**: `ExecutionPanel`/`DeploymentPanel` continues to invoke the public `ComponentMapEditorManager::deployAndActivate` operation; deployment lifecycle handling belongs in the manager rather than QML.
- **Rationale**: The constitution requires QML presentation to use published mutation/control APIs and keeps execution out of the Editor UI. Centralizing the fix also makes the reusable panel behave consistently for host applications.
- **Alternatives considered**: Implementing stop/deploy/activate sequencing directly in QML was rejected because it duplicates runtime orchestration, couples the panel to runtime states, and would not protect other callers of the public manager operation.

## Decision 2: Ensure activation preconditions before deployment activation

- **Decision**: The manager must account for the runtime lifecycle precondition that activation requires a stopped runtime before reporting deployment success. If the runtime is running, it must stop it through the existing runtime client before deployment/activation; if stopping or either deployment stage fails, return the existing actionable error and do not report success.
- **Rationale**: `DeploymentManager::activate()` explicitly rejects any state other than stopped with `RUNTIME_MUST_BE_STOPPED`. The customize example already stops the runtime before calling `deployAndActivate`, while `DeploymentPanel` calls the operation directly. This explains the panel-specific failure and avoids an application-specific workaround.
- **Alternatives considered**: Relaxing the runtime activation precondition was rejected because it would change the runtime contract and could invalidate active execution. Requiring every application to stop the runtime before using the reusable panel was rejected because it violates the panel's expected self-contained deployment behavior.

## Decision 3: Validate input and preserve failure state

- **Decision**: Normalize and validate the graph version before making runtime requests, reject a null graph through the existing exporter error path, and preserve the first actionable failure from stop, deploy, activate, or status refresh. The in-progress guard is implemented at the manager/panel boundary using the existing synchronous public operation.
- **Rationale**: The exporter already rejects null graphs and blank graph versions, and `RuntimeClient` already maps runtime response failures to error text. Reusing those paths minimizes contract changes while preventing misleading success.
- **Alternatives considered**: Adding a new protobuf operation or changing the public RPC contract was rejected because the defect is orchestration at the Editor boundary, not a missing runtime capability.

## Testing approach

- Add focused manager tests covering a running runtime, stopped runtime, stop failure, deployment failure, activation failure, and successful status refresh.
- Add QML contract coverage proving the Deploy button is wired to the panel's bound graph and that the panel remains reusable.
- Reuse the existing fake gRPC runtime/client patterns rather than changing protobuf contracts.

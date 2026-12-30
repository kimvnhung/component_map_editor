# Quickstart: Validate ExecutionPanel Deployment Fix

## Prerequisites

- Qt 6 development environment and project dependencies are installed.
- The project is configured and built from the repository root.
- A local runtime is available on loopback for integration validation.
- The test target has been built.

## Focused tests

Run the manager/runtime-client and QML contract tests from the build directory:

```bash
ctest --test-dir build/Desktop_Qt_6_9_1_Debug -R 'RuntimeClient|EditorQmlModuleContract|CustomizeExampleAuthoring' --output-on-failure
```

Expected result: all selected tests pass, including deployment success and failure handling, runtime status refresh, and reusable `ExecutionPanel` loading.

## Manual validation scenarios

1. Open the example editor with a valid graph and a connected runtime.
2. Ensure the runtime is running, then select **Deploy** in `ExecutionPanel`.
3. Confirm the operation stops the runtime when required, deploys the current graph, activates it, and refreshes **Active Graph**.
4. Select **Deploy** with an empty graph version. Confirm no runtime deployment occurs and an actionable error is shown.
5. Select **Deploy** while the runtime is unavailable. Confirm the panel remains open and displays the runtime error.
6. Use an invalid graph. Confirm deployment/activation fails and the previous success state is not shown.
7. Select **Deploy** repeatedly during one operation. Confirm only one deployment request is sent.

## References

- Public operation and behavior: [contracts/execution-panel-deployment.md](contracts/execution-panel-deployment.md)
- Operation states and validation rules: [data-model.md](data-model.md)

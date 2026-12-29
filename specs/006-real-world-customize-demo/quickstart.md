# Quickstart: Validate Real-World Customize Example Demonstration

This guide is the acceptance-oriented validation target for the feature. Package contract, snapshot export/import, durable local store/catalog publication, dependency resolution, and Core deployment-scoped resolution/materialization with staged pins, latest stability across deployments, failed-deploy preservation, and recursive package references embedded in package definitions are implemented and unit tested. Rendered UI interactions verified connected deploy/Core summary, runtime stop, package publish/reuse, and disconnected status/error. The UI exposes local resolution diagnostics/version closure; Resolve Package was attempted but no reliable post-action capture is retained. Core catalog integration, mapping/cycle authoring fixtures, rendered package failure states, the connected-to-disconnected transition, and ordinary authoring/save-reopen interactions remain incomplete or unverified. Graph JSON persistence remains distinct from package portability. Core record execution is covered by focused integration tests. Pointer/capture behavior remains unreliable in this virtual-display setup.

## Prerequisites

- Qt 6.5 or newer
- CMake 3.21 or newer
- C++17 compiler
- Protobuf and gRPC CMake packages
- SQLite3 and other project dependencies
- Core runtime built and running for runtime/catalog acceptance checks
- The example configures its package store as a protobuf snapshot file under `QStandardPaths::AppLocalDataLocation`; publication is local to that configured store and is not integrated with Core's runtime catalog service

## Configure and build

From the repository root:

```bash
cmake -S . -B build/real-world-customize-demo \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6 \
  -DCME_BUILD_EXAMPLES=ON \
  -DCME_BUILD_TESTS=ON \
  -DCME_BUILD_RUNTIME=ON
cmake --build build/real-world-customize-demo
```

Verified configured build targets include `customize_example_app`, `cme_runtime_server`, and `tst_CustomizeExampleAuthoring`. Expected result: editor and runtime libraries, the example app, and enabled test targets build successfully.

## Current feature verification

Revalidated on 2026-12-27: `cmake --build build/Desktop_Qt_6_9_1_Debug --target customize_example_app -j2` succeeded and the complete CTest suite passed all 40 tests; `git diff --check` is clean. Manager tests verify connected Core RecordBatch summary parsing (one valid and one rejected record) and disconnected summary/runtime-operation failures. QML tests load actual `Main.qml` with the real facade/manager and verify disconnected and connected summary data; source-contract checks cover lifecycle/package controls. Rendered X11 interactions visibly verified sample reload, connected deploy/start and Core summary (two accepted, one rejected), runtime stop, package publish/reuse, and disconnected status/error. The disconnected image does not establish a live connected-to-disconnected transition. A reliable Resolve Package result, ordinary authoring/save-reopen interactions, and invalid-graph UI rejection remain unverified. X11 pointer/capture behavior is unreliable in this virtual-display setup. Rejection listing is not exposed by the RPC. Package tests cover invalid identity/version, incompatible mapping, cycles, missing dependencies, persistence, portable import/export, nested Core execution, pin behavior, and recursive references. The Qt 6.4 tree lacks required QML runtime modules; use the Qt 6.9 configured tree.

## Run automated tests

```bash
ctest --test-dir build/real-world-customize-demo --output-on-failure
```

Full verification was run from the existing configured build (`build/Desktop_Qt_6_9_1_Debug`): all 40 registered CTest tests passed. An additional Qt 6.4 configuration is not suitable for these QML tests in this environment because its QML runtime imports are missing.

## Run the example

1. Start the built Core runtime server (defaults to loopback port 50051 and `component_map_runtime.sqlite`):

   ```bash
   ./build/real-world-customize-demo/component_map_runtime/cme_runtime_server \
     --address 127.0.0.1:50051 \
     --database ./component_map_runtime.sqlite
   ```

   The executable supports `--address`, `--database`, and `--runtime-id`; these defaults/options are defined in `component_map_runtime/main.cpp`.
2. Start `customize_example_app` from the configured build.
3. Confirm the UI shows Core connected and exposes the provider-backed component palette.
4. Click **Reload Sample Pipeline** to replace the current graph and author ingest → transform → validate → valid/rejected export branches through the public controller/facade. Pipeline properties are available through the schema-backed Properties panel. The sample sets `records` and `rejects` output keys through the public undo-aware facade API; interactive selection/editing remains unverified.
5. Exercise selection, movement, deletion, undo/redo, compatible connections, validation, and graph save/reopen.
6. Deploy the graph to Core. The UI refreshes Core status and stops a running runtime before activation. Rendered acceptance verified deployment/start and a Core-produced summary of two accepted records and one rejected record. Arbitrary invalid-graph acceptance is not verified by this UI flow.
7. Stop Core and invoke a runtime/catalog control. The rendered UI showed Core disconnected with a connection-refused error; this verifies disconnected status, but not a captured connected-to-disconnected transition.
8. Click **Publish Sample Package** to publish the current sample snapshot with public input/output mappings, then click **Reuse Published Package** to insert that stored version into the current graph with a `reuse-` prefix. Package insertion conflicts and missing package versions report failure. Enter a package identity/version (or `latest`) and click **Resolve Package** to show the resolved dependency closure or local resolver diagnostic; this does not deploy to Core.

Expected result: authoring and editor validation remain distinct from Core acceptance; connected runtime results originate from Core; disconnected states remain failures. Rendered checks verified connected deploy/summary, stop, disconnected status/error, and package publish/reuse. The full documented UI acceptance sequence remains incomplete: ordinary authoring, save/reopen, invalid-graph UI rejection, reliable Resolve Package outcome, and a connected-to-disconnected transition were not verified. Package APIs and Core nested deployment have focused contract/runtime coverage. X11 interaction/capture remains unreliable; no unverified scenario is claimed as passed.

## Prerequisite to claiming full feature acceptance

Package envelope, contract validation, snapshot import/export, durable local store/catalog publication, dependency resolution, and Core package deployment with nested leaf execution exist, with focused package/runtime tests. Rendered checks verified connected deployment/Core summary, runtime stop, disconnected status/error, and package publish/reuse. Remaining acceptance gaps include interactive validation of dependency/mapping/cycle diagnostics, a captured connected-to-disconnected transition, rendered output-key selection, a reliable Resolve Package result, and ordinary authoring/save-reopen walkthrough. Do not claim the complete feature until these gaps are resolved and the documented UI quickstart is run.

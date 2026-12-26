# Quickstart: Validate Real-World Customize Example Demonstration

This guide is the acceptance-oriented validation target for the feature. Package contract, snapshot export/import, durable local store/catalog publication, dependency resolution, and Core deployment-scoped resolution/materialization with staged pins, latest stability across deployments, failed-deploy preservation, and recursive package references embedded in package definitions are implemented and unit tested. The UI exposes local resolution diagnostics/version closure and basic publish/reuse feedback; Core catalog integration, mapping/cycle authoring fixtures, and rendered package failure states remain incomplete. Graph JSON persistence remains distinct from package portability. Core record execution is covered by a focused integration test and the example QML publishes the deterministic fixture and renders observed Core records; live connected/disconnected UI acceptance remains unverified.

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

The Qt 6.9 configured working tree builds all configured targets, including `customize_example_app` and `cme_runtime_server`. The full CTest suite passed (40/40) in `build/Desktop_Qt_6_9_1_Debug`, including runtime catalog overlay coverage. Package coverage includes invalid identity/version, incompatible mapping, direct/indirect cycles, missing dependencies, nested `latest` resolution behavior, persistent store/catalog round-trip, portable import/export, Core nested-leaf execution, deployment pin promotion/failure preservation, and recursive package-reference materialization. A live X11 window showed the provider-backed palette and the five-component/four-connection sample pipeline. Starting Core changed the UI to connected. A live deploy first identified a missing graph ID; after startup identity was added, deployment reached Core validation and reported `REQUIRED_PORT_MISSING`. Inspection traced this to the example descriptors using `records-in`/`records-out` while Core's registered descriptors require `input`/`output`; the identifiers have since been aligned in the example descriptor contract. A rebuilt app has not yet been relaunched for a fresh live deploy, so successful record execution/Core Summary and disconnected UI acceptance remain unverified. The Qt 6.4 `build/phase1_runtime` test tree is missing Qt QML runtime modules and reports 2/39 CTest failures; use the Qt 6.9 configured tree for QML test verification.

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
6. Deploy the graph to Core. The example publishes the included fixture and the Execution tab's **Core Summary** area renders Core-reported valid/rejected record arrays; this UI flow has not yet been manually exercised. Arbitrary invalid-graph acceptance is not verified by this UI flow.
7. Stop Core and invoke a runtime/catalog control. Confirm the UI reports disconnection/failure and never indicates execution success; this rendered disconnected case remains to be exercised.
8. Click **Publish Sample Package** to publish the current sample snapshot with public input/output mappings, then click **Reuse Published Package** to insert that stored version into the current graph with a `reuse-` prefix. Package insertion conflicts and missing package versions report failure. Enter a package identity/version (or `latest`) and click **Resolve Package** to show the resolved dependency closure or local resolver diagnostic; this does not deploy to Core.

Expected result: authoring and editor validation remain distinct from Core acceptance; persistence restores authoring state; connected runtime results originate from Core; disconnected and invalid states remain failures. Package APIs and Core nested deployment have focused contract/runtime coverage, but package UI and live manager-to-Core acceptance remain incomplete.

## Prerequisite to claiming full feature acceptance

Package envelope, contract validation, snapshot import/export, durable local store/catalog publication, dependency resolution, and Core package deployment with nested leaf execution exist, with focused package/runtime tests. Remaining acceptance gaps include interactive validation of dependency/mapping/cycle diagnostics, live connected/disconnected manager acceptance, rendered output-key selection verification, and manual verification of the Core record-summary UI. Do not claim the complete feature until these gaps are resolved and the documented UI quickstart is run.

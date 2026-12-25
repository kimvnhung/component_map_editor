# Quickstart: Validate Real-World Customize Example Demonstration

This guide is the acceptance-oriented validation target for the feature. Package contract, snapshot export/import, in-memory catalog publication, and dependency resolution APIs now exist, but configured durable catalog integration, full deployment pinning, and package UI reuse remain incomplete. Graph JSON persistence remains distinct from package portability. The included JSON fixture is deterministic test/demo data, not evidence of a UI-driven Core execution pipeline; Core record execution is covered by a focused integration test, while connected/disconnected manager and UI record-summary acceptance remain incomplete.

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

The Qt 6.9 configured working tree builds all configured targets, including `customize_example_app` and `cme_runtime_server`. The full CTest suite passed (40/40) in `build/Desktop_Qt_6_9_1_Debug`; focused `tst_CustomizeExampleAuthoring` (9/9) and `tst_GraphComponentPackage` (14/14) also passed. Package coverage includes invalid identity/version, incompatible mapping, direct/indirect cycles, missing dependencies, nested `latest` pin behavior, persistent store/catalog round-trip, and portable import/export. An offscreen launch of `customize_example_app` loaded the QML module and remained running for 8 seconds (timeout exit 124); this is a launch smoke test, not rendered interaction evidence. The Qt 6.4 `build/phase1_runtime` test tree is missing Qt QML runtime modules and reports 2/39 CTest failures; use the Qt 6.9 configured tree for QML test verification. No live user-driven UI flow, arbitrary invalid pipeline rejection through Core, or Core-produced record-value summary has been verified.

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
4. Click **Reload Sample Pipeline** to replace the current graph and author ingest → transform → validate → export through the public controller/facade. Pipeline properties are available through the schema-backed Properties panel. Selecting the validate-to-export connection exposes a sample-specific `records`/`rejects` output-key control backed by the public undo-aware facade API; its rendered UI interaction has not yet been verified.
5. Exercise selection, movement, deletion, undo/redo, compatible connections, validation, and graph save/reopen.
6. Deploy the graph to Core and use the **Core Summary** action for Core-reported component status. The sample fixture is not yet injected from the UI and exported record values are not yet displayed. Arbitrary invalid-graph acceptance is not verified by this UI flow.
7. Stop Core and invoke a runtime/catalog control. Confirm the UI reports disconnection/failure and never indicates execution success.
8. Package contract, snapshot export/import, in-memory publication, and dependency resolution APIs are available through the manager/facade. The example has no package UI workflow or configured durable catalog yet; package reuse and Core deployment pinning are not demonstrated.

Expected result: authoring and editor validation remain distinct from Core acceptance; persistence restores authoring state; connected runtime results originate from Core; disconnected and invalid states remain failures. Package APIs have focused contract coverage, but package UI and deployment integration remain incomplete.

## Prerequisite to claiming full feature acceptance

Package envelope, contract validation, snapshot import/export, in-memory catalog publication, and dependency resolver code now exist, with focused package tests. Remaining acceptance gaps include configured durable store/catalog integration, deployment-scoped nested package pinning and notification verification, full package UI/reuse flow, Core-connected/disconnected manager acceptance, rendered output-key selection verification, and UI-visible Core record summaries. Do not claim the complete feature until these are implemented and the documented UI quickstart is run.

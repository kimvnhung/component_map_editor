# Quickstart: Validate Real-World Customize Example Demonstration

This guide is the acceptance-oriented validation target for the feature. The complete package workflow is gated on adding a public Graph Component package contract and implementation; graph JSON persistence alone is not a substitute. The included JSON fixture is deterministic test/demo data, not evidence of a Core execution pipeline; current example execution providers are excluded from the app target, so a Core-owned record payload contract and supported execution registration path must be established before the end-to-end record run can be claimed.

## Prerequisites

- Qt 6.5 or newer
- CMake 3.21 or newer
- C++17 compiler
- Protobuf and gRPC CMake packages
- SQLite3 and other project dependencies
- Core runtime built and running for runtime/catalog acceptance checks
- Configured package-store/catalog setup for package import/publication checks once implemented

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

The current working tree builds `customize_example_app` and the focused targets `tst_CustomizeExampleAuthoring`, `tst_RuntimeCorePhase3`, and `tst_RuntimeClient`. A focused run of `tst_EditorFacadeContract`, `tst_CustomizeExampleAuthoring`, `tst_EditorQmlModuleContract`, `tst_RuntimeClient`, `tst_Phase6CutoverReadiness`, `tst_RuntimeCorePhase3`, and `tst_RuntimeNestedGraphPhase6` passed (7/7) after adding facade-level pipeline schema/configuration and output-contract assertions. A full run of 39 CTest tests did not pass: `tst_PersistenceValidation` segfaulted in `GraphModel`/`ConnectionModel` destruction; `tst_GraphEditorController` also segfaulted after its token-key tests, and the CTest process later aborted. These failures are not claimed as feature regressions or resolved. This focused verification does not verify an end-to-end UI run, Core rejection of an invalid pipeline graph, connected/disconnected manager behavior, or Core-produced record summaries. `tst_RuntimeCorePhase3::deploymentRejectsPipelineRoutePayloadMismatch` verifies Core rejects a route whose declared message type disagrees with its pipeline ports; it does not validate arbitrary invalid graph structures or UI feedback.

## Run automated tests

```bash
ctest --test-dir build/real-world-customize-demo --output-on-failure
```

Focused verification run in the existing configured build (`build/Desktop_Qt_6_9_1_Debug`): `tst_CustomizeExampleAuthoring`, `tst_EditorFacadeContract`, `tst_EditorQmlModuleContract`, `tst_RuntimeClient`, `tst_PersistenceValidation`, `tst_GraphEditorController`, `tst_PropertySchemaRegistry`, and `tst_RuntimeNestedGraphPhase6` passed (8/8). The full CTest suite had 38/39 pass; `tst_RuntimeDeploymentPhase2` failed three existing assertions (`HANDLER_NOT_FOUND`, `REQUIRED_PROPERTY_MISSING`, and expected field path `components[0].ports.input` vs actual `components/producer-01.ports.input`). This feature did not modify those runtime validation expectations.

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
4. Create the included-record pipeline: ingest → transform → validate → export. Configure schema-driven properties and choose an output key where applicable.
5. Exercise selection, movement, deletion, undo/redo, compatible connections, validation, and graph save/reopen.
6. Run the valid graph through Core; observe deployment/lifecycle and available component status, event, log, and rejection information. Confirm Core rejects a deliberately invalid graph.
7. Stop Core and invoke a runtime/catalog control. Confirm the UI reports disconnection/failure and never indicates execution success.
8. After the package contract and implementation exist, export/import a reusable subgraph, publish it to the configured catalog, reuse it, and run package negative cases (bad mapping, missing dependency, direct/indirect cycle, version resolution/pinning, nested diagnostics).

Expected result: authoring and editor validation are visibly distinct from Core acceptance; persistence restores authoring state; connected runtime results originate from Core; disconnected and invalid states remain failures. The package steps must not be marked complete until their dedicated public contract and tests exist.

## Prerequisite to claiming full feature acceptance

Source survey found no Graph Component package envelope, dependency-manifest contract, import/export service, or publication operation in current editor/runtime/protobuf surfaces. T024–T035 and T047–T050 therefore remain incomplete; there are no package contract/test targets to execute. Before treating step 8 and the full specification as complete, implement this production support or obtain an approved specification scope change. Do not represent `ExportService` graph JSON or `ComponentCatalog` descriptor registration as package portability/publication. The current example also lacks a UI action to load the sample graph and a QML-to-Core record summary path; the runtime provider integration test is not UI acceptance evidence.

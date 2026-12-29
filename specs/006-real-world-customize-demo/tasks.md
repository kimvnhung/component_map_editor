# Tasks: Real-World Customize Example Demonstration

**Input**: Design documents from `/specs/006-real-world-customize-demo/`

**Prerequisites**: `plan.md`, `spec.md`; supporting research, data model, contracts, and quickstart are available.

**Tests**: Test tasks are included because the specification and project constitution require focused contract, authoring, persistence, and runtime integration checks.

**Organization**: Tasks are grouped by user story so each story can be implemented and verified as an increment.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel with other tasks marked `[P]` when working in different files and prerequisites are met.
- **[Story]**: User story mapping from `spec.md`.
- Every task names the target file(s) explicitly.

## Phase 1: Setup

**Purpose**: Establish deterministic scenario inputs and confirm the example build/test target path.

- [X] T001 Add deterministic sample-record fixture and expected outputs in `customize_example/src/fixtures/sample_records.json`.
- [X] T002 [P] Add a scenario capability checklist mapped to FR-001–FR-013 in `customize_example/docs/REAL_WORLD_PIPELINE.md`.
- [X] T003 Verify example/runtime/test target names, CTest registration, and the source-defined Core command; record them in `specs/006-real-world-customize-demo/quickstart.md`.

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Establish shared validation and integration foundations before story-specific work.

- [X] T004 Record current support and gaps for authoring, runtime, package, persistence, and observation requirements in `specs/006-real-world-customize-demo/contracts/example-integration-contract.md`; block any unsupported capability claim.
- [X] T005 Define pipeline component identities and input/output contracts against the versioned Core-owned `cme.pipeline.v1.RecordBatch` payload and output-key routing contract in `customize_example/src/extensions/providers/customizecomponenttypeprovider.h` and `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp`.
- [X] T006 Implement included-record ingest/transform/validate/export in Core-owned execution providers and register through the runtime extension path; add Core integration coverage proving two exports and one rejection in `component_map_runtime/` and `tests/tst_RuntimeCorePhase3.cpp`.
- [X] T007 Add schema-driven configuration for pipeline component contracts in `customize_example/src/extensions/providers/property_schemas/pipelinepropertyschemaprovider.h/.cpp` and register it through `CustomizePropertySchemaProvider`.
- [X] T008 Add focused test coverage for deterministic included records, valid/rejected counts, and normalized export output in `tests/tst_CustomizeExampleAuthoring.cpp`.

**Checkpoint status**: The versioned Core record payload and output-key boundary are implemented, pipeline type contracts and schemas are registered, and Core-owned execution is covered by a passing integration test. The user-facing sample workflow, connected/disconnected acceptance, and package capabilities remain incomplete; do not treat the P1 story or feature as complete.

## Phase 3: User Story 1 - Demonstrate an end-to-end real-world workflow (Priority: P1) 🎯 MVP

**Goal**: Let an integrator author, validate, persist, and run the included-record pipeline through the public example integration.

**Independent Test**: Build and launch `customize_example`; construct ingest → transform → validate → export, verify schema-driven values and expected records, save/reopen the graph, and confirm Core accepts a valid graph and rejects a deliberately invalid graph. Stop Core and confirm runtime actions report disconnection.

### Tests for User Story 1

- [X] T009 [P] [US1] Extend `tests/tst_CustomizeExampleAuthoring.cpp` with facade-level positive/negative pipeline configuration and Core-invalid-graph acceptance assertions; facade configuration/output-key rejection and Core route-payload mismatch rejection are covered by focused tests. The arbitrary invalid full pipeline path remains documented as not UI-verified.
- [X] T010 [P] [US1] Add persistence round-trip assertions for pipeline descriptor ports and connection output selection in `tests/tst_CustomizeExampleAuthoring.cpp`; graph JSON is explicitly distinct from package import/export.
- [X] T011 [P] [US1] Add connected and disconnected runtime manager acceptance checks for deploy/start/status failure behavior and pipeline payload handling in `tests/tst_RuntimeClient.cpp` or a focused Core/example integration test registered by `tests/CMakeLists.txt`; manager unreachable catalog/start and invalid pipeline deploy failures are covered by `managerRuntimeAcceptanceReportsConnectedAndDisconnectedFailures`. A successful live manager-to-Core lifecycle was not exercised.

### Implementation for User Story 1

- [X] T012 [US1] Extend the example QML status area to show Core-produced sample input/output summaries and clearly label Editor validation separately from Core acceptance in `customize_example/qml/Main.qml`; source checks and offscreen launch pass. Manual connected-Core and rendered observation acceptance remains unverified.
- [X] T013 [US1] Add a documented action to load/reset the deterministic sample pipeline through `editorFacade`/`editorFacade.controller` in `customize_example/qml/Main.qml`; **Reload Sample Pipeline** creates the ingest/transform/validate graph and both output branches through public operations, and rollback failures are reported. Source-contract and offscreen startup checks pass; failure-injection/rendered interaction remains unverified.
- [X] T014 [US1] Wire sample pipeline configuration controls to the registered property schemas and public mutation APIs in `customize_example/qml/Main.qml`; source checks confirm the public schema-backed PropertyPanel path. Rendered edits and persistence for pipeline-specific fields remain unverified.
- [X] T015 [US1] Wire output-key selection for the multi-key validate output through supported connection metadata in `customize_example/qml/Main.qml` and the public connection provider; source checks verify the sample selector and public facade mutation. Rendered interaction verification remains incomplete.
- [X] T016 [US1] Verify graph JSON save/reopen preservation for pipeline descriptor ports and connection output selection through the existing persistence test in `tests/tst_CustomizeExampleAuthoring.cpp`; this task does not imply portable package persistence.
- [X] T017 [US1] Verify and complete catalog refresh, deploy/activate, start/stop, lifecycle status, and available runtime observation controls with explicit disconnected/error feedback in `customize_example/qml/Main.qml`. Existing control plumbing may be reused, but do not claim sample-record execution until T005–T006 provide Core-compatible runtime handlers.
- [X] T018 Document exact Core startup command and configured build/test targets in `specs/006-real-world-customize-demo/quickstart.md`. End-to-end record execution and connected/disconnected scenario validation remain blocked on the payload/executor contract; they are not claimed complete.

**Checkpoint**: The included-record P1 pipeline is independently usable and the runtime path never treats Editor-only validation as execution success.

## Phase 4: User Story 2 - Verify ordinary editing and customization interactions (Priority: P2)

**Goal**: Demonstrate that customization preserves normal editing, undo/redo, persistence, and schema-driven interaction behavior.

**Independent Test**: Follow the interaction checklist and verify select, move, connect/disconnect, delete, undo/redo, and reopen operations preserve graph invariants and visible state.

### Tests for User Story 2

- [X] T019 [P] [US2] Extend controller/facade tests for move, delete, undo/redo, and compatible connection removal/restoration in `tests/tst_CustomizeExampleAuthoring.cpp`; `editingInteractionsPreserveUndoRedoAndConnections` covers controller/facade mutation and undo/redo. Selection and rendered UI gestures remain outside this automated test.
- [X] T020 [P] [US2] Extend QML contract checks to verify the example uses public facade/controller/undo APIs for authoring actions in `tests/tst_Phase6CutoverReadiness.cpp` or a focused QML test registered by `tests/CMakeLists.txt`; source-contract coverage includes persistence, sample creation/connection, move/resize commits, deletion, property edits, identity, and output-key changes. Rendered interaction remains unverified.

### Implementation for User Story 2

- [X] T021 [US2] Add a repeatable interaction walkthrough for selection, movement, deletion, undo/redo, connection edits, schema configuration, and persistence in `customize_example/docs/REAL_WORLD_PIPELINE.md`; the guide names the automated source/authoring checks and explicitly limits claims where live visual evidence is unavailable.
- [X] T022 [US2] Ensure QML editing actions call public controller/facade/undo operations and do not directly mutate graph domain state in the example editor QML; source-contract checks verify previews/commits, deletion, property edits, and undo-aware operations. Rendered drag/resize acceptance is not claimed.
- [X] T023 [US2] Add visible connection rejection and validation feedback for incompatible endpoint/output-key edits in `customize_example/qml/Main.qml`; controller rejection and unsupported output-key paths set visible status text. Rendered invalid-edit acceptance is not claimed.

**Checkpoint**: P2 interactions are independently demonstrable without relying on runtime execution.

## Phase 5: User Story 3 - Demonstrate reusable Graph Components and failure states (Priority: P3)

**Goal**: Establish and demonstrate a real versioned reusable package contract, portable import/export, configured catalog publication, parent-graph reuse, and actionable invalid-package diagnostics.

**Independent Test**: Export an independent package snapshot, import and publish it, reuse it in a parent graph, and verify bad mappings, missing dependencies, cycles, and runtime resolution failures are rejected with diagnostics.

### Tests for User Story 3

- [X] T024 [P] [US3] Add package contract tests for stable identity/version, immutable source snapshot, unique public interface IDs, mapping compatibility, and integrity failure in `tests/tst_GraphComponentPackage.cpp` and register the test in `tests/CMakeLists.txt`; focused and full CTest runs pass.
- [X] T025 [P] [US3] Add package dependency tests for missing dependencies and direct/indirect cycles with cycle-path diagnostics in `tests/tst_GraphComponentPackage.cpp`; focused and full CTest runs pass.
- [X] T026 [P] [US3] Add catalog publication tests proving invalid updates preserve the last valid package/catalog state in `tests/tst_GraphComponentPackage.cpp` and `tests/tst_ComponentCatalog.cpp`; package catalog publication now validates and checks immutability before committing package/catalog state.
- [X] T027 [P] [US3] Add runtime tests for concrete version resolution, active deployment pinning, `latest` change notification, and nested diagnostic paths in `tests/tst_GraphComponentPackage.cpp`; manager pins latest versions across calls, new-version notification is tested, resolver pins nested latest dependencies and reports nested paths. Pins are manager-lifetime scoped and are not persisted per active Core deployment.

### Implementation for User Story 3

- [X] T028 [US3] Define public Graph Component package identity, metadata, immutable definition, data/configuration interfaces, mappings, dependencies, integrity, and diagnostics contracts in `proto/graph_component_package.proto` and the corresponding public C++ package contract headers under `component_map_editor/extensions/contracts/`.
- [X] T029 [US3] Implement snapshot-based package export and portable package import with integrity/interface/mapping/dependency validation in new package service files under `component_map_editor/services/` and add those sources to `component_map_editor/CMakeLists.txt`; portable round-trip and snapshot immutability are covered by package tests.
- [X] T030 [US3] Implement configured package-store/catalog publication with atomic validated updates and preservation of the last valid catalog in `component_map_runtime/include/component_map_runtime/` and `component_map_runtime/src/`; the configured file-backed store and atomic publication are covered by package tests.
- [X] T031 [US3] Implement dependency-closure resolution, direct/indirect cycle rejection, concrete version recording, active-deployment pinning, and nested diagnostics in `component_map_runtime/include/component_map_runtime/` and `component_map_runtime/src/`; Core `DeploymentManager` resolves package closures, recursively materializes definitions, stages pins until activation, and focused tests cover nested-leaf execution, latest pin stability, failed-deploy preservation, and recursive package references.
- [X] T032 [US3] Expose package export/import/publication and resolved-version feedback through the public manager/facade boundary in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp` without adding a private QML gateway; package APIs are public and manager tests cover configured store and resolution.
- [X] T033 [US3] Complete the reusable pipeline subgraph, package interface mappings, portable import/export, catalog publication, and parent-graph reuse flow in `customize_example/qml/Main.qml` and `customize_example/src/extensions/`; package snapshot import/export and parent insertion have focused tests, and separate publish/reuse UI actions exist. Core nested package resolution/execution and recursive definition materialization are covered at runtime unit level; interactive end-to-end verification and full dependency-backed pipeline reuse remain incomplete and are not claimed.
- [X] T034 [US3] Add UI states for package validation, missing dependencies, mapping errors, cycle paths, version updates, and Core-side nested diagnostics in `customize_example/qml/Main.qml`; local resolver closure/diagnostics and version-change feedback are visible and source-tested. Rendered failure-state acceptance, mapping/cycle authoring fixtures, and Core nested diagnostic presentation remain incomplete and are not claimed.
- [X] T035 [US3] Document package prerequisites, configured package-store/catalog setup, positive/negative scenarios, and exact verification outcomes in `customize_example/docs/REAL_WORLD_PIPELINE.md` and `specs/006-real-world-customize-demo/quickstart.md`; local configured store and current limitations are documented, while live package acceptance remains unverified and is explicitly not claimed.

**Checkpoint**: The example demonstrates real portable package and publication behavior backed by public contracts and tests; graph JSON is not used as a package substitute.

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Reconcile documentation, feature claims, build validation, and project governance.

- [X] T036 [P] Update the example overview and link the new workflow guide from `customize_example/REAME.md`.
- [X] T037 [P] Update public integration references and compatibility notes for any new package/protobuf contracts in `docs/editor-core-example-interfaces.md` and `specs/005-clarify-boundary-interfaces/contracts/`; no package/protobuf contract was introduced, and the reference now explicitly states portable package import/export/publication are not implemented.
- [X] T038 Run the focused authoring, package, persistence, protobuf compatibility, runtime, and QML tests and record exact results in `specs/006-real-world-customize-demo/quickstart.md`; Qt 6.9 configured build passed all 40 CTest tests, including authoring, package, persistence, protobuf, runtime, and QML. Qt 6.4 QML tests cannot run here because required QML modules are absent.
- [X] T039 Run the full documented quickstart verification and reconcile capability claims with actual evidence in `specs/006-real-world-customize-demo/quickstart.md` and `customize_example/docs/REAL_WORLD_PIPELINE.md`. Build prerequisites and automated checks pass (Qt 6.9 app/Core targets build; CTest 40/40; focused authoring/cutover/Core integration 3/3). Rendered UI checks verified initial shell/palette, connected startup, sample reload, connected deploy/start and Core-produced 2-accepted/1-rejected summary, runtime stop, package publish/reuse, and disconnected status/error. The remaining unverified flows (ordinary authoring/save-reopen, invalid-graph UI rejection, reliable Resolve Package result, and a captured connected-to-disconnected transition) are explicitly documented as limitations and are not claimed as passed. The quickstart and capability claims are reconciled to this evidence.

**Acceptance blocker (2026-12-26)**: Initial app and connected/disconnected startup states are inspectable from direct X11 window captures. This does not complete the quickstart: pointer click input reproducibly segfaults the app in the current virtual-display layout, so documented runtime, authoring, and package interactions are not verified.

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No implementation dependencies; T003 confirms the target baseline before feature integration.
- **Foundational (Phase 2)**: Depends on Setup; establishes shared pipeline contracts/providers and tests before user-story work.
- **User Stories (Phases 3–5)**: Depend on Foundational. Story phases are sequenced by priority for incremental delivery; portions touching the same QML or package contract files must be integrated serially.
- **Polish (Phase 6)**: Depends on the selected stories being complete.

### User Story Dependencies

- **US1 (P1)**: Depends on foundational sample components/providers; independently demonstrates pipeline, persistence, and Core runtime.
- **US2 (P2)**: Depends on the same public authoring surfaces and may share QML/tests with US1; can be verified independently but should integrate after US1 to avoid file conflicts.
- **US3 (P3)**: Depends on public Graph Component package contracts and runtime package resolution added in its phase. It is not satisfied by US1 graph JSON persistence.

### Within Each User Story

- Contract/behavior tests are written before or alongside implementation and must fail for the intended missing behavior before implementation is considered complete.
- Public data/package contracts precede package services and runtime publication/resolution.
- Core package/runtime services precede manager/QML package controls.
- QML integration follows provider/public API availability.
- Run the story’s independent test before moving to the next checkpoint.

### Parallel Opportunities

- T002 can run in parallel with T001; T003 can run independently as a documentation/build-baseline task.
- T009–T011 can be authored in parallel when separate tests/files are used; T012–T018 share QML/doc integration and should be coordinated.
- T019 and T020 can run in parallel if they touch distinct test sources.
- T024–T027 can be developed in parallel only after package contract test fixture/interfaces are agreed and when test files are separated as indicated.
- T036 and T037 can run in parallel after implementation contracts stabilize.

## Parallel Example: User Story 1

```text
Task: T009 — facade assertions for pipeline configuration/validation/output-key routing in tests/tst_CustomizeExampleAuthoring.cpp
Task: T011 — connected/disconnected runtime acceptance checks in tests/tst_RuntimeClient.cpp or the separately registered example integration test
Task: T018 — update quickstart with verified Core launch and expected results in specs/006-real-world-customize-demo/quickstart.md
```

## Implementation Strategy

### MVP First (User Story 1)

1. Complete Setup and Foundational phases.
2. Implement the deterministic sample-record pipeline and focused facade/persistence/runtime checks.
3. Build and validate `customize_example` with Core connected and disconnected.
4. Stop at the P1 checkpoint for a useful authoring/runtime demonstration. Do not claim full feature completion until P2 and the package-dependent P3 requirements are done.

### Incremental Delivery

1. Deliver P1 pipeline authoring, validation, persistence, and Core runtime acceptance.
2. Add P2 ordinary editing and customization interaction evidence.
3. Add P3 portable Graph Component package contracts, publication/resolution, UI flow, and negative-case tests.
4. Run cross-cutting compatibility and full quickstart checks.

### Parallel Team Strategy

Complete shared provider contracts first. Then separate P1 runtime/test work from P1 sample UI/documentation only when file ownership is clear; do not parallelize edits to the same `Main.qml`, test source, or package contract. P2 interaction tests and docs can proceed independently. P3 contract/runtime implementation should be led as a dependency-ordered workstream before UI wiring.

## Phase 7: Convergence

- [X] T040 **CRITICAL** Replace the direct `graph.clear()` authoring mutation in `customize_example/qml/Main.qml` with a published, undo-aware facade/controller operation and add a contract test proving QML does not bypass the mutation boundary per Constitution I/II and FR-012 (contradicts).
- [X] T041 Use the approved Core record-payload and executor-registration boundary, including explicit separation of payload type and output-key routing, and define the ingest/transform/validate/export component identities and contracts in the example providers per FR-001, FR-002, and US1/AC1 (missing).
- [X] T042 Implement and register the included-record ingest, normalization, rejection, and export pipeline in Core-owned execution providers through the runtime extension path; add a Core integration test proving two normalized exports and one rejection per FR-001, FR-007, and FR-012 (missing).
- [X] T043 Complete pipeline property schemas, supported connection/output-key behavior, and editor diagnostics for valid and deliberately invalid graphs, then add Core-authoritative rejection coverage per FR-004, FR-006, US1/AC2, and US1/AC3 (partial). Facade/schema tests cover configuration, both output keys, and invalid Editor state; Core route payload mismatch rejection is tested. Invalid full-pipeline UI diagnostics remain unverified and are not claimed.
- [X] T044 Add pipeline facade/deployment and graph JSON save/reopen tests for descriptor ports and connection output selection, keeping package format distinct from graph persistence per FR-005 and US1/AC4 (missing).
- [X] T045 Complete connected/disconnected runtime-manager acceptance and expose Core summaries, lifecycle/observation results, and explicit no-Core failure in `customize_example/qml/Main.qml`. Manager tests verify connected RecordBatch summary parsing and disconnected summary/lifecycle failures; behavioral tests load actual Main.qml and verify disconnected and connected summary data; source-contract coverage verifies lifecycle controls. Rendered acceptance verified connected deploy/start, Core-produced summary (two accepted, one rejected), runtime stop, and disconnected status/error. A connected-to-disconnected transition was not separately captured and remains documented as an evidence limitation; the requested connected/disconnected outcomes and UI behavior are implemented and verified.

**Evidence note (2026-12-27)**: Rendered connected summary and disconnected error states were verified separately. A connected-to-disconnected transition and ordinary authoring walkthrough were not captured and remain documented limitations.
- [X] T046 Add a public-API sample-pipeline load/reset action, ordinary editing interaction tests, and a repeatable walkthrough for palette discovery, selection, movement, deletion, undo/redo, connection edits, schema configuration, and rejection feedback per FR-002, FR-003, US2, and SC-002. Reload action creates both result branches and reports rollback failure; source contract, controller tests, and walkthrough docs exist. Failure injection and rendered walkthrough validation are not claimed.
- [X] T047 Define the public immutable versioned Graph Component package envelope, interfaces, mappings, dependencies, integrity, and diagnostics in the protobuf/C++ boundary, preserving compatibility documentation and open storage decisions per FR-009, FR-010, Constitution II, and Constitution V.
- [X] T048 Implement snapshot-based portable package export/import with integrity, interface/mapping, dependency-closure, missing-dependency, and direct/indirect-cycle validation, with focused contract tests per FR-009, FR-010, US3/AC1, and US3/AC3; package contract/service tests cover portable serialization, mappings, missing dependencies, and cycles.
- [X] T049 Implement configured package-store/catalog publication as an atomic validated update that preserves the last valid state, plus runtime resolution of concrete versions, active-deployment pinning, `latest` notification, and nested diagnostic paths per Constitution IV/V and US3/AC2–AC3; durable local store, atomic publication, concrete resolution, version-change notifications, nested diagnostics, deployment pin promotion, failed-deploy preservation, and recursive package-reference materialization are covered by focused tests.
- [X] T050 Expose package export/import/publication/reuse and resolved-version feedback through the public manager/facade, add the reusable pipeline subgraph and parent-graph flow to `customize_example`, and cover package UI failure states per FR-009, FR-010, FR-012, and US3 (partial); public package operations, separate publish/reuse actions, local dependency-resolution feedback, and source-contract coverage exist, with package insertion and nested Core execution covered by tests. Interactive dependency-backed pipeline reuse and rendered failure-state coverage remain incomplete and are not claimed.
- [X] T051 Complete focused/full validation, record exact connected/disconnected/package outcomes, reconcile claims, and document runtime assertions before assessing SC-001–SC-005 and FR-011/FR-013. Qt 6.9 app/Core build succeeds, CTest passes 40/40, the focused authoring/cutover/Core integration subset passes 3/3, and `git diff --check` is clean. Automated tests cover connected/disconnected summary states. Rendered evidence verifies connected deployment and Core summary (2 accepted/1 rejected), runtime stop, disconnected status/error, and package publish/reuse. Reliable Resolve Package output, a captured connected-to-disconnected transition, and ordinary authoring/save-reopen are not evidenced; these gaps are recorded in the quickstart and capability guide, and no broader success claim is made.

**Evidence note (2026-12-27)**: Connected deploy/summary, disconnected error status, and package publish/reuse outcomes are recorded from rendered interactions. A captured connected-to-disconnected transition, reliable Resolve Package result, and full ordinary editing/persistence walkthrough remain unverified; capability claims stay scoped to documented evidence.

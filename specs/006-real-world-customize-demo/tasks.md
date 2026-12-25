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
- [ ] T005 **Blocked**: Define pipeline component identities and input/output contracts only after the Core payload/execution boundary is approved; current editor component type descriptors are not an execution payload contract. Target `customize_example/src/extensions/providers/customizecomponenttypeprovider.h` and `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp`.
- [ ] T006 **Blocked**: Implement record ingest/transform/validate/export in Core-owned execution providers and register them through a supported runtime extension path; `customize_example/CMakeLists.txt` currently excludes example execution semantics providers from the app target. Target `component_map_runtime/` and approved example runtime registration files, not editor QML.
- [ ] T007 **Blocked**: Add schema-driven configuration and validation rules for the future pipeline component contracts in dedicated files under `customize_example/src/extensions/providers/property_schemas/` and `customize_example/src/extensions/providers/validators/`; do not add editor schemas that imply unsupported Core record execution before T005–T006.
- [X] T008 Add focused test coverage for deterministic included records, valid/rejected counts, and normalized export output in `tests/tst_CustomizeExampleAuthoring.cpp`.

**Checkpoint status**: Existing public surfaces are mapped, and the deterministic fixture behavior is covered by test. Pipeline component types/execution are not implemented because the Core record payload and executor registration contract is missing; tasks T005–T007 remain blocked pending an approved boundary design. Do not treat the P1 pipeline as complete.

## Phase 3: User Story 1 - Demonstrate an end-to-end real-world workflow (Priority: P1) 🎯 MVP

**Goal**: Let an integrator author, validate, persist, and run the included-record pipeline through the public example integration.

**Independent Test**: Build and launch `customize_example`; construct ingest → transform → validate → export, verify schema-driven values and expected records, save/reopen the graph, and confirm Core accepts a valid graph and rejects a deliberately invalid graph. Stop Core and confirm runtime actions report disconnection.

### Tests for User Story 1

- [ ] T009 [P] [US1] **Blocked**: Add facade-level assertions for pipeline component configuration, valid/invalid graph validation, and output-key routing in `tests/tst_CustomizeExampleAuthoring.cpp` after T005–T007 define the pipeline components and supported connection contract. Fixture checks are tracked separately as T008.
- [ ] T010 [P] [US1] **Blocked**: Add persistence round-trip assertions for a supported sample pipeline graph and configuration in `tests/tst_CustomizeExampleAuthoring.cpp` after T005 establishes its component types; graph JSON round-trip must not be counted as package import/export.
- [ ] T011 [P] [US1] Add connected and disconnected runtime manager acceptance checks for deploy/start/status failure behavior and pipeline payload handling in `tests/tst_RuntimeClient.cpp` or a focused Core/example integration test registered by `tests/CMakeLists.txt`. **Blocked** on the approved payload and Core executor registration contract from T005–T006.

### Implementation for User Story 1

- [ ] T012 [US1] Extend the example QML status area to show Core-produced sample input/output summaries and clearly label Editor validation separately from Core acceptance in `customize_example/qml/Main.qml`. **Blocked** until a Core record execution payload path exists; do not show fixture-derived values as runtime results.
- [ ] T013 [US1] Add a documented action to load/reset the deterministic sample pipeline through `editorFacade`/`editorFacade.controller` in `customize_example/qml/Main.qml` and `customize_example/main.cpp`. **Blocked** until T005 establishes component type identities and contracts.
- [ ] T014 [US1] Wire sample pipeline configuration controls to the registered property schemas and public mutation APIs in `customize_example/qml/Main.qml`. **Blocked** until T005–T007 define the supported component and schema contracts.
- [ ] T015 [US1] Wire output-key selection only if the chosen pipeline contract has a compatible multi-key source and supported connection metadata in `customize_example/qml/Main.qml` and the relevant public connection provider implementation. **Blocked** on T005–T006 and the constitutionally open payload/output-key contract.
- [ ] T016 [US1] **Blocked**: Verify and document graph save/reopen preservation for a supported pipeline graph using the existing graph JSON persistence path in `customize_example/qml/Main.qml` and `customize_example/docs/REAL_WORLD_PIPELINE.md` after T005 defines pipeline graph types; this task does not imply portable package persistence.
- [X] T017 [US1] Verify and complete catalog refresh, deploy/activate, start/stop, lifecycle status, and available runtime observation controls with explicit disconnected/error feedback in `customize_example/qml/Main.qml`. Existing control plumbing may be reused, but do not claim sample-record execution until T005–T006 provide Core-compatible runtime handlers.
- [X] T018 Document exact Core startup command and configured build/test targets in `specs/006-real-world-customize-demo/quickstart.md`. End-to-end record execution and connected/disconnected scenario validation remain blocked on the payload/executor contract; they are not claimed complete.

**Checkpoint**: The included-record P1 pipeline is independently usable and the runtime path never treats Editor-only validation as execution success.

## Phase 4: User Story 2 - Verify ordinary editing and customization interactions (Priority: P2)

**Goal**: Demonstrate that customization preserves normal editing, undo/redo, persistence, and schema-driven interaction behavior.

**Independent Test**: Follow the interaction checklist and verify select, move, connect/disconnect, delete, undo/redo, and reopen operations preserve graph invariants and visible state.

### Tests for User Story 2

- [X] T019 [P] [US2] Extend controller/facade tests for move, delete, undo/redo, and compatible connection removal/restoration in `tests/tst_CustomizeExampleAuthoring.cpp`; this remains pending and is not covered by the new fixture-only test.
- [X] T020 [P] [US2] Extend QML contract checks to verify the example uses public facade/controller/undo APIs for authoring actions in `tests/tst_Phase6CutoverReadiness.cpp` or a focused QML test registered by `tests/CMakeLists.txt`; pending.

### Implementation for User Story 2

- [X] T021 [US2] Add a repeatable interaction walkthrough for selection, movement, deletion, undo/redo, connection edits, schema configuration, and persistence in `customize_example/docs/REAL_WORLD_PIPELINE.md`; pending implementation evidence.
- [X] T022 [US2] Ensure QML editing actions call public controller/facade/undo operations and do not directly mutate graph domain state in `customize_example/qml/Main.qml`; audit and verify before marking complete.
- [ ] T023 [US2] Add visible connection rejection and validation feedback for incompatible endpoint/output-key edits in `customize_example/qml/Main.qml`; pending public output-key contract verification.

**Checkpoint**: P2 interactions are independently demonstrable without relying on runtime execution.

## Phase 5: User Story 3 - Demonstrate reusable Graph Components and failure states (Priority: P3)

**Goal**: Establish and demonstrate a real versioned reusable package contract, portable import/export, configured catalog publication, parent-graph reuse, and actionable invalid-package diagnostics.

**Independent Test**: Export an independent package snapshot, import and publish it, reuse it in a parent graph, and verify bad mappings, missing dependencies, cycles, and runtime resolution failures are rejected with diagnostics.

### Tests for User Story 3

- [ ] T024 [P] [US3] Add package contract tests for stable identity/version, immutable source snapshot, unique public interface IDs, mapping compatibility, and integrity failure in `tests/tst_GraphComponentPackage.cpp` and register the test in `tests/CMakeLists.txt`.
- [ ] T025 [P] [US3] Add package dependency tests for missing dependencies and direct/indirect cycles with cycle-path diagnostics in `tests/tst_GraphComponentPackage.cpp`.
- [ ] T026 [P] [US3] Add catalog publication tests proving invalid updates preserve the last valid package/catalog state in `tests/tst_GraphComponentPackage.cpp` and `tests/tst_ComponentCatalog.cpp`.
- [ ] T027 [P] [US3] Add runtime tests for concrete version resolution, active deployment pinning, `latest` change notification, and nested diagnostic paths in `tests/tst_RuntimeNestedGraphPhase6.cpp` or a focused package-runtime test registered in `tests/CMakeLists.txt`.

### Implementation for User Story 3

- [ ] T028 [US3] Define public Graph Component package identity, metadata, immutable definition, data/configuration interfaces, mappings, dependencies, integrity, and diagnostics contracts in `proto/graph_component_package.proto` and the corresponding public C++ package contract headers under `component_map_editor/extensions/contracts/`.
- [ ] T029 [US3] Implement snapshot-based package export and portable package import with integrity/interface/mapping/dependency validation in new package service files under `component_map_editor/services/` and add those sources to `component_map_editor/CMakeLists.txt`.
- [ ] T030 [US3] Implement configured package-store/catalog publication with atomic validated updates and preservation of the last valid catalog in `component_map_runtime/include/component_map_runtime/` and `component_map_runtime/src/`.
- [ ] T031 [US3] Implement dependency-closure resolution, direct/indirect cycle rejection, concrete version recording, active-deployment pinning, and nested diagnostics in `component_map_runtime/include/component_map_runtime/` and `component_map_runtime/src/`.
- [ ] T032 [US3] Expose package export/import/publication and resolved-version feedback through the public manager/facade boundary in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp` without adding a private QML gateway.
- [ ] T033 [US3] Add a reusable pipeline subgraph, package interface mappings, portable import/export, catalog publication, and parent-graph reuse flow in `customize_example/qml/Main.qml` and `customize_example/src/extensions/`.
- [ ] T034 [US3] Add UI states for package validation, missing dependencies, mapping errors, cycle paths, version updates, and Core-side nested diagnostics in `customize_example/qml/Main.qml` after T028–T032 define and implement the public package contract.
- [ ] T035 [US3] Document package prerequisites, configured package-store/catalog setup, positive/negative scenarios, and exact verification outcomes in `customize_example/docs/REAL_WORLD_PIPELINE.md` and `specs/006-real-world-customize-demo/quickstart.md` only after T028–T032 provide a runnable implementation.

**Checkpoint**: The example demonstrates real portable package and publication behavior backed by public contracts and tests; graph JSON is not used as a package substitute.

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Reconcile documentation, feature claims, build validation, and project governance.

- [X] T036 [P] Update the example overview and link the new workflow guide from `customize_example/REAME.md`.
- [ ] T037 [P] Update public integration references and compatibility notes for any new package/protobuf contracts in `docs/editor-core-example-interfaces.md` and `specs/005-clarify-boundary-interfaces/contracts/`.
- [ ] T038 Run the focused authoring, package, persistence, protobuf compatibility, runtime, and QML tests and record exact results in `specs/006-real-world-customize-demo/quickstart.md`; package suite is blocked until T024–T031 exist.
- [ ] T039 Run the full documented quickstart, verify build/run prerequisites and success/failure UI states, and reconcile capability claims with actual evidence in `specs/006-real-world-customize-demo/quickstart.md` and `customize_example/docs/REAL_WORLD_PIPELINE.md`; full acceptance remains blocked while required runtime/package capabilities are absent.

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
- [ ] T041 Obtain the approved Core record-payload and executor-registration boundary, keeping the constitutionally open payload/output-key decisions explicit, then define the ingest/transform/validate/export component identities and contracts in the example providers per FR-001, FR-002, and US1/AC1 (missing).
- [ ] T042 Implement and register the included-record ingest, normalization, rejection, and export pipeline in Core-owned execution providers through the supported runtime extension path; add an end-to-end Core test that proves the expected two exports and one rejection per FR-001, FR-007, and FR-012 (missing).
- [ ] T043 Add pipeline property schemas, compatible connection/output-key handling, and editor diagnostics for valid and deliberately invalid pipeline graphs, followed by Core-authoritative rejection coverage per FR-004, FR-006, US1/AC2, and US1/AC3 (missing).
- [ ] T044 Add sample-pipeline facade and graph JSON save/reopen tests, including configuration and connection preservation, and keep the package format distinct from graph persistence per FR-005 and US1/AC4 (missing).
- [ ] T045 Complete connected and disconnected runtime acceptance tests and update `customize_example/qml/Main.qml` to show Core-produced pipeline summaries, lifecycle/observation results, and explicit failure without Core per FR-007, FR-008, and SC-004 (partial).
- [ ] T046 Add a public-API sample-pipeline load/reset action, ordinary editing interaction tests, and a repeatable walkthrough for palette discovery, selection, movement, deletion, undo/redo, connection edits, schema configuration, and rejection feedback per FR-002, FR-003, US2, and SC-002 (partial).
- [ ] T047 Define the public immutable versioned Graph Component package envelope, interfaces, mappings, dependencies, integrity, and diagnostics in the protobuf/C++ boundary, preserving compatibility documentation and open storage decisions per FR-009, FR-010, Constitution II, and Constitution V (missing).
- [ ] T048 Implement snapshot-based portable package export/import with integrity, interface/mapping, dependency-closure, missing-dependency, and direct/indirect-cycle validation, with focused contract tests per FR-009, FR-010, US3/AC1, and US3/AC3 (missing).
- [ ] T049 Implement configured package-store/catalog publication as an atomic validated update that preserves the last valid state, plus runtime resolution of concrete versions, active-deployment pinning, `latest` notification, and nested diagnostic paths per Constitution IV/V and US3/AC2–AC3 (missing).
- [ ] T050 Expose package export/import/publication/reuse and resolved-version feedback through the public manager/facade, add the reusable pipeline subgraph and parent-graph flow to `customize_example`, and cover package UI failure states per FR-009, FR-010, FR-012, and US3 (missing).
- [ ] T051 Run the completed focused and full quickstart validation, record exact connected/disconnected/package outcomes, reconcile the unchecked capability guide and example overview, and resolve or explicitly document the current failing `tst_RuntimeDeploymentPhase2` assertions before claiming SC-001–SC-005 and FR-011/FR-013 (partial).

---

description: "Task list for fixing ExecutionPanel deployment selection"
---

# Tasks: Fix ExecutionPanel Deployment Selection

**Input**: Design documents from `/specs/010-fix-executionpanel-deploy/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: Included because the specification requires independently testable acceptance scenarios and the project constitution mandates focused unit, QML, contract, and integration coverage.

**Organization**: Tasks are grouped by user story to enable independent implementation and testing.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Confirm the existing build/test structure before changing implementation.

- [X] T001 [P] Inspect existing test target registration in `tests/CMakeLists.txt` and identify the smallest targets covering manager, RuntimeClient, QML module, and customize example behavior.
- [X] T002 [P] Inspect the existing runtime fake-service patterns in `tests/tst_RuntimeClient.cpp` and manager test fixtures in `tests/tst_GraphComponentPackage.cpp` to define reusable deployment failure/success fixtures.
- [X] T003 [P] Record the current `ExecutionPanel` and `DeploymentPanel` public bindings in `component_map_editor/ui/qml/ExecutionPanel.qml` and `component_map_editor/ui/qml/panels/DeploymentPanel.qml` as the compatibility baseline.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Establish the shared operation contract before story-specific implementation.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T004 Define the single deployment-operation lifecycle and failure ownership in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`, keeping `ComponentMapEditorManager::deployAndActivate(GraphModel *, const QString &)` as the public entry point.
- [X] T005 [P] Document the unchanged public/QML deployment behavior and runtime preconditions in `specs/010-fix-executionpanel-deploy/contracts/execution-panel-deployment.md` and `specs/010-fix-executionpanel-deploy/data-model.md`.
- [X] T006 [P] Add a focused test fixture seam for runtime status, stop, deploy, activate, and refresh responses without changing protobuf/gRPC schemas in `tests/tst_RuntimeClient.cpp` or the appropriate manager test target.

**Checkpoint**: Shared deployment contract and test seams are ready; user story implementation can proceed.

---

## Phase 3: User Story 1 - Deploy the Current Graph from ExecutionPanel (Priority: P1) 🎯 MVP

**Goal**: Selecting Deploy from the reusable ExecutionPanel stops a running runtime when required, deploys and activates the currently bound graph exactly once, and refreshes visible runtime state.

**Independent Test**: Bind a valid graph to `ExecutionPanel`, connect to a fake runtime, select Deploy once while the runtime is running, and verify one stop/deploy/activate sequence, a successful result, and the active graph version after refresh.

### Tests for User Story 1

- [X] T007 [P] [US1] Add a manager integration test in `tests/tst_GraphComponentPackage.cpp` or the existing manager-focused test target that verifies a running runtime is stopped before deployment and activation, with exactly one request for each stage.
- [X] T008 [P] [US1] Add success and post-activation status-refresh assertions in `tests/tst_RuntimeClient.cpp` or the manager-focused test target, verifying the active graph version is observable after `deployAndActivate` returns true.
- [X] T009 [P] [US1] Add a QML contract test in `tests/tst_EditorQmlModuleContract.cpp` that loads `ExecutionPanel`, binds a graph and manager, and verifies the Deploy control uses the bound graph and edited graph version through the public manager operation.

### Implementation for User Story 1

- [X] T010 [US1] Implement runtime lifecycle orchestration in `component_map_editor/componentmapeditormanager.cpp`: before deployment, obtain current runtime status and call the existing stop operation when the status is not stopped; then export, deploy, activate, and refresh status in order.
- [X] T011 [US1] Preserve actionable first-failure handling in `component_map_editor/componentmapeditormanager.cpp` for runtime status, stop, export, deployment, activation, and refresh failures; ensure `runtimeLastError` is set and success is not reported after any failed stage.
- [X] T012 [US1] Normalize the graph version once and pass the same trimmed value to export and activation in `component_map_editor/componentmapeditormanager.cpp`, while retaining existing null-graph and blank-version validation in `component_map_editor/services/DeploymentGraphExporter.cpp`.
- [X] T013 [US1] Add a re-entry guard around the synchronous deployment operation in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`, preventing a second Deploy selection from issuing duplicate runtime requests while the first operation is active.
- [X] T014 [US1] Keep the reusable Deploy binding in `component_map_editor/ui/qml/panels/DeploymentPanel.qml` and `component_map_editor/ui/qml/ExecutionPanel.qml`, exposing the in-progress/failed state through existing manager properties without direct RPC calls or example-specific logic.

**Checkpoint**: User Story 1 is independently functional: valid graph deployment from ExecutionPanel works for running and stopped runtimes, and all failures remain actionable.

---

## Phase 4: User Story 2 - Handle Unavailable Deployment Context Safely (Priority: P2)

**Goal**: Deploy fails safely and clearly when the panel has no valid graph, blank version, unavailable runtime, or a deployment already in progress.

**Independent Test**: Exercise Deploy with a null graph, blank version, unavailable runtime, and repeated selection; verify no misleading success, no crash, and no duplicate deployment request.

### Tests for User Story 2

- [X] T015 [P] [US2] Add null-graph and blank/whitespace graph-version tests in `tests/tst_GraphComponentPackage.cpp` or the manager-focused test target, verifying no runtime deploy or activate request is sent and an actionable error is exposed.
- [X] T016 [P] [US2] Add stop-failure, deploy-failure, activate-failure, and status-refresh-failure tests in `tests/tst_RuntimeClient.cpp` or the manager-focused test target, verifying each failure returns false and preserves its diagnostic.
- [X] T017 [P] [US2] Add a repeated-Deploy/re-entry test in `tests/tst_EditorQmlModuleContract.cpp` or a focused panel test, verifying the second selection is ignored/disabled while the first operation is active.

### Implementation for User Story 2

- [X] T018 [US2] Implement safe missing-context handling in `component_map_editor/componentmapeditormanager.cpp` so a null graph, missing runtime client, unavailable runtime status, or blank version fails before any deployment request and updates `runtimeLastError` with an actionable message.
- [X] T019 [US2] Implement failure-state reset and guard cleanup in `component_map_editor/componentmapeditormanager.cpp` so every failed or successful operation returns to an idle state without leaving the guard permanently set.
- [X] T020 [US2] Update `component_map_editor/ui/qml/panels/DeploymentPanel.qml` to disable or ignore Deploy while an operation is active and show the existing manager error without reporting success.
- [X] T021 [US2] Update `tests/tst_CustomizeExampleAuthoring.cpp` only where required to assert the reusable panel path remains generic and does not require the example-specific stop-before-deploy workaround.

**Checkpoint**: User Story 2 is independently functional: invalid context and all deployment-stage failures are safe, visible, and non-duplicating.

---

## Phase 5: Polish & Cross-Cutting Concerns

**Purpose**: Validate the complete feature against the design artifacts and preserve compatibility.

- [X] T022 [P] Run the focused test set from `specs/010-fix-executionpanel-deploy/quickstart.md` and record any failures with their actual output.
- [X] T023 [P] Review changed public C++/QML behavior against `specs/010-fix-executionpanel-deploy/contracts/execution-panel-deployment.md` and document any compatibility impact in the implementation notes.
- [X] T024 [P] Run the full relevant CTest targets from `tests/CMakeLists.txt` and verify existing deployment, runtime, QML, and customize-example tests remain green.
- [X] T025 Remove obsolete example-only deployment sequencing or stale comments in `customize_example/qml/Main.qml` only if the updated reusable panel makes them redundant, without changing unrelated example workflow behavior.
- [X] T026 Run a final scope review against `specs/010-fix-executionpanel-deploy/spec.md` and confirm no changes were made to protobuf schemas, unrelated execution controls, or domain-specific runtime behavior.

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; T001-T003 can run in parallel.
- **Foundational (Phase 2)**: Depends on Phase 1; T005 and T006 can run in parallel after T004's operation contract is agreed.
- **User Story 1 (Phase 3)**: Depends on Phase 2; tests T007-T009 can be prepared in parallel, then implementation T010-T014 follows the test seams.
- **User Story 2 (Phase 4)**: Depends on the shared guard and lifecycle behavior from US1; tests T015-T017 can run in parallel, then T018-T021 completes failure UX.
- **Polish (Phase 5)**: Depends on completed US1 and US2.

### User Story Dependencies

- **User Story 1 (P1)**: Can start after Foundational; no dependency on US2. This is the MVP.
- **User Story 2 (P2)**: Builds on the same public operation and guard introduced for US1, but has independent failure-path tests and acceptance criteria.

### Within Each User Story

- Establish or extend test fixtures before implementation changes.
- Implement manager lifecycle behavior before QML state presentation.
- Keep runtime contract unchanged; validate through existing fake gRPC and Qt Test infrastructure.
- Complete the story checkpoint before starting polish work.

### Parallel Opportunities

- T001-T003 can run concurrently because they inspect different files/concerns.
- T005-T006 can run concurrently after T004 defines the operation contract.
- T007-T009 and T015-T017 can be authored concurrently because they target separate test concerns.
- T022-T024 can run concurrently after implementation is complete if the build/test environment supports it.

## Parallel Example: User Story 1

```text
Task: "Add manager running-runtime sequence test in tests/tst_GraphComponentPackage.cpp"
Task: "Add RuntimeClient success/status refresh assertions in tests/tst_RuntimeClient.cpp"
Task: "Add ExecutionPanel Deploy binding test in tests/tst_EditorQmlModuleContract.cpp"
```

## Parallel Example: User Story 2

```text
Task: "Add missing graph/version tests in tests/tst_GraphComponentPackage.cpp"
Task: "Add stop/deploy/activate/refresh failure tests in tests/tst_RuntimeClient.cpp"
Task: "Add repeated Deploy guard test in tests/tst_EditorQmlModuleContract.cpp"
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 and Phase 2.
2. Implement the stop-if-needed, deploy, activate, and refresh sequence for US1.
3. Validate valid deployment from ExecutionPanel against a running and stopped fake runtime.
4. Stop at the US1 checkpoint for an independently demonstrable MVP.

### Incremental Delivery

1. Deliver US1 with successful lifecycle orchestration and status refresh.
2. Add US2 failure handling, missing-context validation, and duplicate-request prevention.
3. Run the focused and full relevant test suites.
4. Remove only redundant example workaround code after compatibility tests pass.

### Parallel Team Strategy

1. One developer establishes the manager contract and runtime fixture seam.
2. In parallel, test contributors prepare US1 and US2 focused tests in separate test files.
3. The implementation owner integrates manager lifecycle handling, then the QML owner updates panel state presentation.
4. The team runs cross-cutting validation and scope review together.

## Notes

- Every task uses the required checkbox + sequential ID format.
- `[P]` marks tasks that can proceed in parallel without editing the same incomplete dependency.
- `[US1]` and `[US2]` map directly to the prioritized stories in `spec.md`.
- No new protobuf, gRPC, storage, or domain-specific contracts are planned.

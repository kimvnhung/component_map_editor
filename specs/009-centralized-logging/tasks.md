---

description: "Task list for centralized logging and LogPanel"
---

# Tasks: Centralized Logging and Log Panel

**Input**: Design documents from `/specs/009-centralized-logging/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/runtime-log-stream.md](contracts/runtime-log-stream.md), [quickstart.md](quickstart.md)

**Organization**: Tasks are grouped by user story. Shared logging and transport prerequisites are completed before story-specific work.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Register the feature files and establish the build/test touchpoints.

- [X] T001 Add the centralized logging source, QML, and test file locations to the relevant CMake targets in `base_log/CMakeLists.txt`, `proto/runtime/CMakeLists.txt`, `component_map_editor/CMakeLists.txt`, and `tests/CMakeLists.txt`
- [X] T002 [P] Add a centralized logging contract test target registration for `tests/tst_CentralizedLoggingContract.cpp` in `tests/CMakeLists.txt`
- [X] T003 [P] Add the new `LogPanel.qml` path to the `COMPONENT_MAP_EDITOR_QML` list in `component_map_editor/CMakeLists.txt`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Implement the shared structured record, Core transport, and Editor session store required by all user stories.

**⚠️ CRITICAL**: User story work depends on this phase.

### Structured logging foundation

- [X] T004 [P] Define the normalized structured log record, canonical levels (`trace`, `debug`, `info`, `warning`, `error`, `critical`), unknown-level fallback, source values (`core`, `editor`), and sink/subscriber API in `base_log/include/base_log.h`
- [X] T005 Implement timestamped structured dispatch, source/context extraction, thread-safe subscriber delivery, and existing console output preservation in `base_log/src/base_log.cpp`
- [X] T006 [P] Extend `base_log/tests/test.cpp` with tests for record fields, all canonical level mappings, unknown-level retention, empty messages, and subscriber ordering

### Runtime contract and publication

- [X] T007 [P] Add versioned `LogSubscriptionRequest` and structured runtime log message fields (`timestamp_ms`, `level`, `source`, `code`, `message`, `context`, `sequence`) plus `SubscribeRuntimeLogs` server-streaming RPC in `proto/runtime/event.proto`
- [X] T008 Regenerate and expose the new runtime protobuf/gRPC sources through `proto/runtime/CMakeLists.txt` while preserving existing generated contracts
- [X] T009 Add the runtime log subscriber registry and active-stream lifecycle declarations to `component_map_runtime/include/component_map_runtime/RuntimeGrpcServer.h`
- [X] T010 Implement active runtime log stream registration, cancellation, new-record publication, and no-history-backfill behavior in `component_map_runtime/src/RuntimeGrpcServer.cpp`
- [X] T011 Update Core logging producers and persistence mapping in `component_map_runtime/src/RuntimeCore.cpp`, `component_map_runtime/src/RuntimePersistence.cpp`, and `component_map_runtime/include/component_map_runtime/RuntimePersistence.h` to create millisecond timestamps, preserve codes/messages, and publish structured Core records without changing the legacy `ListRuntimeLogs` behavior

### Editor session store and client boundary

- [X] T012 [P] Define the Editor log record/session store API with monotonic session sequence, reverse-chronological ordering, case-folded searchable text, source/level normalization, and a 10,000-record oldest-first retention cap in `component_map_editor/models/LogSessionStore.h`
- [X] T013 Implement thread-safe insertion, unknown-level fallback, combined Core/Editor aggregation, stable timestamp/sequence ordering, filter predicates, and silent oldest-record eviction in `component_map_editor/models/LogSessionStore.cpp`
- [X] T014 Add RuntimeClient stream declarations, callback delivery, cancellation, and reconnect epoch state to `component_map_editor/services/RuntimeClient.h`
- [X] T015 Implement RuntimeClient `SubscribeRuntimeLogs` handling so each successful connect/reconnect starts a new post-connect stream, disconnect preserves accepted records, and no historical `ListRuntimeLogs` backfill occurs in `component_map_editor/services/RuntimeClient.cpp`
- [X] T016 Integrate the structured `base_log` Editor sink and RuntimeClient Core callback into the session store, expose the store/model to QML, and add change notifications in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T017 Add foundational unit and boundary tests for 10,000-record retention, oldest-first eviction, same-timestamp sequence ordering, unknown levels, Core disconnect/reconnect cutoff, and Editor logs while Core is unavailable in `tests/tst_CentralizedLoggingContract.cpp`

**Checkpoint**: Structured records, live Core transport, and the bounded Editor store are available to all user stories.

---

## Phase 3: User Story 1 - Xem log tập trung (Priority: P1) 🎯 MVP

**Goal**: Show live Core and Editor records in one Log tab with timestamp, level, source, context, and message.

**Independent Test**: Generate one Editor record and one Core record, open the Log tab, and verify both appear with correct source/level/message; disconnect Core and verify Editor records still appear without a panel error.

### Tests for User Story 1

- [X] T018 [P] [US1] Add a QML contract test that instantiates `LogPanel.qml`, injects Core and Editor records, and verifies timestamp, level, source, context, and message rendering in `tests/tst_EditorQmlModuleContract.cpp`
- [X] T019 [P] [US1] Add an integration test for live Core plus Editor ingestion and post-reconnect no-backfill behavior in `tests/tst_RuntimeClient.cpp` and `tests/tst_RuntimeProcessPhase5.cpp`

### Implementation for User Story 1

- [X] T020 [US1] Create reusable newest-first log list, record delegate, source/level/context/message columns, and no-record empty state in `component_map_editor/ui/qml/panels/LogPanel.qml`
- [X] T021 [US1] Bind `LogPanel.qml` to the manager's centralized session model and update the model incrementally when new Core or Editor records arrive in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T022 [US1] Add a dedicated `Log` inspector tab and `LogPanel` page while retaining `Properties` and `Execution` pages in `customize_example/qml/Main.qml`
- [X] T023 [US1] Verify the Log tab remains usable when Core is unavailable and renders Editor-only records without clearing the session model in `component_map_editor/ui/qml/panels/LogPanel.qml`

**Checkpoint**: User Story 1 is independently demonstrable as a centralized live log viewer.

---

## Phase 4: User Story 2 - Lọc log theo level và từ khóa (Priority: P1)

**Goal**: Filter the centralized stream by one or more levels and a case-insensitive keyword over message, source, and displayed context.

**Independent Test**: Load records from every canonical level plus an unknown level, select one/multiple levels, enter matching and non-matching keywords, and verify AND semantics, fallback display, empty state, and responsive updates.

### Tests for User Story 2

- [X] T024 [P] [US2] Add model tests for OR-within-levels, AND-between-level-and-keyword, case-insensitive matching across message/source/context, unknown-level fallback, empty messages, and stable newest-first results in `tests/tst_CentralizedLoggingContract.cpp`
- [X] T025 [P] [US2] Add QML tests for level selection, keyword changes, combined filters, filter clearing, no-results state, and preserved filter state in `tests/tst_EditorQmlModuleContract.cpp`

### Implementation for User Story 2

- [X] T026 [US2] Add multi-select canonical level controls, selected-level state, and clearable case-insensitive keyword input to `component_map_editor/ui/qml/panels/LogPanel.qml`
- [X] T027 [US2] Implement filter state preservation and bind filter changes to the session store's combined predicates in `component_map_editor/ui/qml/panels/LogPanel.qml` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T028 [US2] Render the explicit no-results state and safely display empty messages and unknown/fallback levels in `component_map_editor/ui/qml/panels/LogPanel.qml`
- [ ] T029 [US2] Add a 10,000-record QML/model performance test covering panel creation and filter updates within the one-second target in `tests/tst_CentralizedLoggingContract.cpp`

**Checkpoint**: User Story 2 is independently demonstrable with all level and keyword filtering behavior.

---

## Phase 5: User Story 3 - Tách hiển thị log khỏi Execution Panel (Priority: P2)

**Goal**: Make LogPanel the sole centralized log presentation while preserving all unrelated execution controls and status content.

**Independent Test**: Open Execution and Log tabs, verify logs appear only in LogPanel, verify Execution status/deployment/component/event/rejection sections remain, then switch tabs and confirm LogPanel filters persist.

### Tests for User Story 3

- [X] T030 [P] [US3] Update the QML module contract test to instantiate both `ExecutionPanel` and `LogPanel`, assert LogPanel is available, and assert ExecutionPanel retains non-log sections in `tests/tst_EditorQmlModuleContract.cpp`
- [X] T031 [P] [US3] Update source cutover assertions for the inspector tab count, Log tab, and absence of `RuntimeLogPanel` from `ExecutionPanel.qml` in `tests/tst_Phase6CutoverReadiness.cpp`

### Implementation for User Story 3

- [X] T032 [US3] Remove the `logs` property, `RuntimeLogPanel` instance, and `runtimeLogs(50)` polling assignment from `component_map_editor/ui/qml/ExecutionPanel.qml` while preserving runtime overview, deployment, component status, event history, and rejection panels
- [X] T033 [US3] Remove obsolete runtime-log polling/entry plumbing from the Execution page in `customize_example/qml/Main.qml` and keep the Execution page's existing runtime summaries and controls
- [X] T034 [US3] Remove or repurpose the legacy `component_map_editor/ui/qml/panels/RuntimeLogPanel.qml` registration so only `LogPanel.qml` presents centralized logs, and update `component_map_editor/CMakeLists.txt`

**Checkpoint**: User Story 3 is independently demonstrable with no duplicated centralized log view.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Complete compatibility, documentation, performance, and full validation across all stories.

- [ ] T035 [P] Document the additive protobuf/C++/QML compatibility impact and Core reconnect semantics in `docs/sdd.md` or the feature contract documentation referenced by the project
- [ ] T036 [P] Add thread-safety and recursion-guard coverage for the logging sink and manager error path in `base_log/tests/test.cpp` and `tests/tst_CentralizedLoggingContract.cpp`
- [X] T037 Run the complete build and CTest suite, then resolve failures in the affected implementation/test files using the scenarios in `specs/009-centralized-logging/quickstart.md`
- [X] T038 Run the manual end-to-end Log tab validation from `specs/009-centralized-logging/quickstart.md` against `customize_example` and record any deviations in the feature documentation

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No implementation dependency; establishes target/file registration.
- **Foundational (Phase 2)**: Depends on Setup and blocks all user stories.
- **User Story 1 (Phase 3)**: Depends on Foundational; delivers the MVP centralized viewer.
- **User Story 2 (Phase 4)**: Depends on the Foundational store/model and can start after it; it extends the LogPanel from US1.
- **User Story 3 (Phase 5)**: Depends on the LogPanel from US1 and the filter state from US2 for the complete tab cutover; it preserves unrelated Execution content.
- **Polish (Phase 6)**: Depends on all desired stories.

### User Story Dependencies

- **US1 (P1)**: Depends on Phase 2 only; MVP.
- **US2 (P1)**: Depends on Phase 2 and shares the US1 LogPanel file; implement after US1 for sequential work, or coordinate file ownership for parallel work.
- **US3 (P2)**: Depends on US1's Log tab and US2's filter persistence behavior; it changes the shared QML integration files.

### Within Each User Story

- Write the story tests before implementation and confirm they fail for the missing behavior.
- Complete model/store behavior before QML bindings that consume it.
- Complete Core/Client ingestion before live integration assertions.
- Complete the story checkpoint before proceeding to the next story.

## Parallel Opportunities

- Phase 1: T002 and T003 can run in parallel after T001's target review.
- Phase 2: T004/T006, T007/T009, and T012 can be prepared in parallel; T005 follows the record API, T010 follows the protobuf generation, and T013 follows the store API.
- US1: T018 and T019 can run in parallel; T020 and T022 can run in parallel if the QML file ownership is coordinated.
- US2: T024 and T025 can run in parallel; T026 and T029 can run in parallel after the store API is stable.
- US3: T030 and T031 can run in parallel; T032 and T033 touch different QML files and can run in parallel.
- Polish: T035, T036, and T038 can run in parallel after implementation stabilization.

## Parallel Example: User Story 1

```text
Task: "[US1] Add QML contract coverage in tests/tst_EditorQmlModuleContract.cpp"
Task: "[US1] Add Core/Editor ingestion integration coverage in tests/tst_RuntimeClient.cpp and tests/tst_RuntimeProcessPhase5.cpp"
Task: "[US1] Create the LogPanel delegate and empty state in component_map_editor/ui/qml/panels/LogPanel.qml"
Task: "[US1] Add the Log inspector tab in customize_example/qml/Main.qml"
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Setup and Foundational phases.
2. Complete US1 tests and implementation.
3. Validate that Core and Editor records appear together, including Editor-only operation during Core unavailability.
4. Stop and demo the centralized Log tab before adding filtering and Execution cutover.

### Incremental Delivery

1. Add US1 centralized live viewer.
2. Add US2 filtering and 10,000-record usability validation.
3. Add US3 Execution panel cutover and filter persistence verification.
4. Complete compatibility documentation and full quickstart validation.

### Parallel Team Strategy

After Foundational completion, assign one owner to RuntimeClient/Core stream, one to session model and tests, and one to QML panel/integration. For US3, coordinate ownership because `ExecutionPanel.qml`, `Main.qml`, and QML contract tests are shared integration files.

## Notes

- Every task uses the required `- [ ] T###` checklist format.
- `[P]` marks only tasks that can work in parallel without depending on incomplete changes in the same file.
- Story labels map to the three user stories in `spec.md`.
- Existing `RuntimeLogPanel.qml` is intentionally removed or retired after `LogPanel.qml` becomes the sole centralized presentation.

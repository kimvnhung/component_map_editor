---

description: "Task list for showing handled gRPC failures in LogPanel"
---

# Tasks: Show gRPC Errors in LogPanel

**Input**: Design documents from `/specs/012-show-grpc-errors-log-panel/`

**Prerequisites**: `plan.md`, `spec.md`, `research.md`, `data-model.md`, `contracts/grpc-error-logging.md`, `quickstart.md`

**Organization**: Tasks are grouped by user story so each story can be implemented and validated independently.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Confirm the existing build and test targets used by this feature.

- [X] T001 Verified CMake targets `tst_RuntimeClient` and `tst_CentralizedLoggingContract` build from `build/Desktop_Qt_6_9_1_Debug` as registered in `tests/CMakeLists.txt`; the repository-root `build` path itself is not a configured CMake directory
- [X] T002 [P] Reviewed the existing `LogRecord` fields and centralized sink registration in `base_log/include/base_log.h` and `component_map_editor/componentmapeditormanager.cpp` against `contracts/grpc-error-logging.md`
- [X] T003 [P] Reviewed all `RuntimeClient::checkRpc` call sites in `component_map_editor/services/RuntimeClient.cpp` and assigned stable operation names to each unary RPC

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Establish the shared failure-record mapping and emission boundary before story-specific behavior is added.

**⚠️ CRITICAL**: Complete this phase before user story implementation.

- [X] T004 Defined gRPC failure record mapping in `component_map_editor/services/RuntimeClient.h` and `component_map_editor/services/RuntimeClient.cpp`, preserving existing `QString *error` behavior and mapping level `error`, source `editor`, numeric status code, operation context, and status message
- [X] T005 Implemented fallback normalization in `component_map_editor/services/RuntimeClient.cpp` so empty or whitespace-only status messages produce exactly `gRPC request failed`
- [X] T006 Implemented centralized emission from `component_map_editor/services/RuntimeClient.cpp` using the existing `base_log` sinks, with one record per observed failed attempt and no record for intentional cancellation
- [X] T007 [P] Added gRPC-shaped record assertions to `tests/tst_CentralizedLoggingContract.cpp` for `error` level, `editor` source, searchable code/context/message fields, fallback-compatible message, and stable store ordering

**Checkpoint**: The common record shape and emission rules are ready for unary and streaming failure scenarios.

---

## Phase 3: User Story 1 - See gRPC Failures in LogPanel (Priority: P1) 🎯 MVP

**Goal**: Ensure every handled unary RPC failure and non-cancelled stream failure reaches the existing centralized LogPanel stream and remains available while the panel is closed.

**Independent Test**: Induce a handled unary gRPC failure and a handled stream failure using the in-process gRPC fixture, then verify one `error` record per failed attempt is available through the existing manager log stream and can be found with the Error filter.

### Tests for User Story 1

- [X] T008 [P] [US1] Extended the fake gRPC services in `tests/tst_RuntimeClient.cpp` with non-OK unary statuses and non-cancelled runtime event/log stream termination statuses
- [X] T009 [P] [US1] Added unary failure coverage in `tests/tst_RuntimeClient.cpp` for status code, original message, stable operation context, source `editor`, level `error`, and exactly one emitted record per failed call
- [X] T010 [P] [US1] Added whitespace-only status message coverage in `tests/tst_RuntimeClient.cpp`, verifying the record message is `gRPC request failed` and the RPC caller still receives a failure
- [X] T011 [P] [US1] Added runtime event-stream and runtime log-stream termination tests in `tests/tst_RuntimeClient.cpp`, verifying each non-cancelled failed attempt emits one record and normal reconnect behavior remains active

### Implementation for User Story 1

- [X] T012 [US1] Updated every unary `checkRpc` call in `component_map_editor/services/RuntimeClient.cpp` to pass a stable operation identifier without changing public method signatures
- [X] T013 [US1] Report non-OK `Finish()` statuses from `subscribeRuntimeLogs` in `component_map_editor/services/RuntimeClient.cpp`, excluding intentional cancellation and preserving callback/thread shutdown behavior
- [X] T014 [US1] Report non-cancelled failed `Finish()` statuses from `subscribeRuntimeEvents` and `requestRuntimeSnapshot` in `component_map_editor/services/RuntimeClient.cpp`, retaining the existing synthetic diagnostic and reconnect behavior
- [X] T015 [US1] Verified `component_map_editor/componentmapeditormanager.cpp` only updates runtime state for synthetic stream diagnostics and does not emit a second centralized gRPC record; each `Finish()` is reported once at the RuntimeClient boundary
- [X] T016 [US1] Verified emitted gRPC records use the existing `ComponentMapEditorManager` sink in `component_map_editor/componentmapeditormanager.cpp`, which stores them and emits `logRecordsChanged` independent of panel visibility; no second QML model was added

**Checkpoint**: User Story 1 is independently functional: handled unary and stream gRPC failures appear as centralized error records, including failures generated while LogPanel is closed.

---

## Phase 4: User Story 2 - Diagnose the Failed gRPC Operation (Priority: P2)

**Goal**: Make each displayed failure actionable by preserving operation context, status details, retry-attempt history, and safe fallback values without hiding records.

**Independent Test**: Trigger failures from at least two different RPC operations and repeated stream retry attempts, then search the existing LogPanel stream by operation, status code, and original message and verify each failed attempt is distinguishable.

### Tests for User Story 2

- [X] T017 [P] [US2] Added operation-context assertions through unary, runtime log-stream, and runtime event-stream failure coverage in `tests/tst_RuntimeClient.cpp`
- [X] T018 [P] [US2] Added retry-attempt assertions in `tests/tst_RuntimeClient.cpp`, verifying separate failed stream attempts create separate records and each termination is reported once
- [X] T019 [P] [US2] Added cancellation assertions in `tests/tst_RuntimeClient.cpp`, verifying explicit event subscription stop and client shutdown do not emit user-visible gRPC error records
- [X] T020 [P] [US2] Extended `tests/tst_CentralizedLoggingContract.cpp` to verify gRPC code, operation context, status message, and source are searchable and records remain retained when the active level filter hides them

### Implementation for User Story 2

- [X] T021 [US2] Normalized every numeric gRPC status, including unrecognized values, in `component_map_editor/services/RuntimeClient.cpp` as `GRPC_<number>` and retained it in searchable context
- [X] T022 [US2] Verified failure-attempt handling: unary failures report at the single `checkRpc` boundary, stream failures report once after each `Finish()`, and synthetic diagnostics are state-only; retry attempts remain separate records without additional identity tracking
- [X] T023 [US2] Render operation names and status details through existing `LogRecord.code`, `LogRecord.context`, and `LogRecord.message` fields in `component_map_editor/services/RuntimeClient.cpp` without changing `proto/runtime/event.proto`
- [X] T024 [US2] Validated through `tests/tst_CentralizedLoggingContract.cpp` and the existing manager sink that `component_map_editor/models/LogSessionStore.cpp` and `component_map_editor/ui/qml/panels/LogPanel.qml` need no gRPC-specific changes

**Checkpoint**: User Story 2 is independently functional: users can identify the affected operation and status, distinguish retries, and safely handle missing/unknown details.

---

## Phase 5: Polish & Cross-Cutting Concerns

**Purpose**: Validate compatibility, documentation, and the complete feature contract.

- [X] T025 [P] Updated `specs/012-show-grpc-errors-log-panel/contracts/grpc-error-logging.md` to specify the empty/whitespace status-message fallback precisely
- [X] T026 [P] Added focused comments in `component_map_editor/services/RuntimeClient.h` documenting additive failure reporting and intentional-cancellation exclusion
- [X] T027 Ran the focused build and test commands against `build/Desktop_Qt_6_9_1_Debug`; `tst_RuntimeClient` and `tst_CentralizedLoggingContract` passed
- [X] T028 Ran 16 broader relevant CTest targets (runtime reconnect/process, centralized logging, RuntimeClient, contracts, and related suites); all passed. `tst_EditorQmlModuleContract` remains excluded because its existing ten-minute idle-watchdog test exceeds the 300-second CTest limit.
- [X] T029 Performed final compatibility review of `component_map_editor/services/RuntimeClient.h`, `proto/runtime/event.proto`, `component_map_editor/models/LogSessionStore.h`, and `component_map_editor/ui/qml/panels/LogPanel.qml`; no breaking public/protobuf contract changes were introduced

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; T002 and T003 can run in parallel after T001 confirms the build context.
- **Foundational (Phase 2)**: Depends on Setup; T004-T006 establish the shared implementation boundary, while T007 can proceed in parallel against the existing store contract.
- **User Story 1 (Phase 3)**: Depends on Foundational; T008-T011 can be prepared in parallel, then T012-T016 implement and integrate the P1 behavior.
- **User Story 2 (Phase 4)**: Depends on Foundational and the shared RuntimeClient reporting path; can start after T004-T006, but its integration assertions should follow US1 stream behavior from T013-T015.
- **Polish (Phase 5)**: Depends on the desired user stories being complete.

### User Story Dependencies

- **User Story 1 (P1)**: Can start after Phase 2; no dependency on User Story 2. This is the MVP.
- **User Story 2 (P2)**: Uses the shared reporting path from Phase 2 and the stream behavior established by US1, but remains independently testable through RuntimeClient and LogSessionStore contracts.

### Within Each User Story

- Write or extend the focused tests before implementation where practical and confirm they fail for the missing behavior.
- Complete the RuntimeClient mapping before manager integration validation.
- Preserve the existing LogPanel data path; do not add UI code unless a contract test identifies a real gap.
- Run the story's independent test at its checkpoint before proceeding.

### Parallel Opportunities

- T002, T003, and T007 can be performed in parallel with no shared implementation changes.
- T008, T009, T010, and T011 touch the same test fixture and should be parallelized only by separate workers with coordinated merges; otherwise execute sequentially in one test task group.
- T017-T020 are logically parallel test additions if the test file is assigned to one worker or changes are merged carefully.
- T025 and T026 are independent documentation tasks.
- US1 and US2 can be assigned to separate workers only after T004-T006 are stable; because both extend `RuntimeClient`, serial execution is safer for a single checkout.

## Parallel Example: User Story 1

```text
Task T008: Extend the fake gRPC services in tests/tst_RuntimeClient.cpp
Task T007: Add centralized LogRecord contract assertions in tests/tst_CentralizedLoggingContract.cpp

# After the shared reporting boundary is stable:
Task T009: Add unary gRPC failure assertions in tests/tst_RuntimeClient.cpp
Task T010: Add fallback-message assertions in tests/tst_RuntimeClient.cpp
Task T011: Add stream termination assertions in tests/tst_RuntimeClient.cpp
```

## Parallel Example: User Story 2

```text
Task T017: Add operation-context assertions in tests/tst_RuntimeClient.cpp
Task T019: Add cancellation assertions in tests/tst_RuntimeClient.cpp
Task T020: Add searchable/retention assertions in tests/tst_CentralizedLoggingContract.cpp
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 setup checks.
2. Complete Phase 2 shared failure-record mapping and emission.
3. Complete Phase 3 unary and stream failure reporting.
4. Run the US1 independent test and the focused quickstart commands.
5. Stop for validation/demo: handled gRPC failures must now appear in LogPanel's existing centralized stream.

### Incremental Delivery

1. Add the shared reporting boundary without changing protobuf or UI contracts.
2. Deliver US1 for visible unary/stream failures and closed-panel retention.
3. Deliver US2 for operation diagnosis, retry-attempt visibility, deduplication, fallback, and cancellation behavior.
4. Run cross-cutting compatibility and broader regression tests.

## Notes

- Every task uses the required `- [ ] T###` checklist format; `[P]` appears only on tasks identified as parallelizable and `[US1]`/`[US2]` appears on user-story tasks.
- Existing `LogSessionStore` already assigns sequence numbers and retains at most 10,000 records; do not duplicate that logic in `RuntimeClient`.
- Application-level `ControlResponse.success=false` failures are not transport gRPC failures and remain outside this feature unless a test proves the current scope was misread.

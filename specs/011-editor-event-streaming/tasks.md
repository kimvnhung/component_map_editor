---

description: "Task list for replacing Editor runtime polling with unified Core event streaming"
---

# Tasks: Replace Editor Polling with Runtime Event Streaming

**Input**: Design documents from `/specs/011-editor-event-streaming/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/unified-runtime-events.md](contracts/unified-runtime-events.md), [quickstart.md](quickstart.md)

**Tests**: Test tasks are included because the feature specification and plan require protobuf contract, runtime integration, reconnect, ordering, QML, and no-polling validation.

**Organization**: Tasks are grouped by user story so each increment can be implemented and tested independently after the shared foundation is complete.

## Path Conventions

- Protocol contracts: `proto/runtime/`
- Editor runtime client and manager: `component_map_editor/services/` and `component_map_editor/`
- Core gRPC server: `component_map_runtime/include/` and `component_map_runtime/src/`
- Tests: `tests/`
- Runtime-aware QML: `component_map_editor/ui/qml/`

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish the implementation baseline and identify every runtime observation path before changing the transport.

- [X] T001 Record the current generated-protobuf, gRPC, Editor, Core, and focused-test build targets in `specs/011-editor-event-streaming/quickstart.md`
- [X] T002 [P] Inventory runtime observation polling and explicit refresh call sites in `component_map_editor/componentmapeditormanager.cpp`, `component_map_editor/ui/qml/ExecutionPanel.qml`, `component_map_editor/ui/qml/panels/RuntimeOverviewPanel.qml`, `component_map_editor/ui/qml/panels/ComponentStatusPanel.qml`, `component_map_editor/ui/qml/panels/EventHistoryPanel.qml`, and `component_map_editor/ui/qml/panels/RejectionPanel.qml`
- [X] T003 [P] Add the initial unified-stream test target declarations and test registration points in `tests/CMakeLists.txt`
- [X] T004 Build the existing runtime and QML contract targets and record the compatibility baseline in `specs/011-editor-event-streaming/quickstart.md`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Define the additive stream contract and shared lifecycle primitives required by all user stories.

**CRITICAL**: Complete this phase before implementing any user story.

- [X] T005 Define versioned subscription, snapshot, event envelope, event discriminator, typed payload, and diagnostic messages in `proto/runtime/event.proto` while preserving `PublishEvent` and `SubscribeRuntimeLogs`
- [X] T006 Add `SubscribeRuntimeEvents` as an additive server-streaming RPC in `proto/runtime/event.proto` and regenerate the generated protobuf/gRPC sources through `proto/runtime/CMakeLists.txt`
- [X] T007 [P] Add protobuf contract tests for field compatibility, supported contract negotiation, snapshot-first envelope shape, and typed event payloads in `tests/tst_Phase1ProtoContracts.cpp`
- [X] T008 [P] Define the C++ event envelope, snapshot, lifecycle-state, ordering cursor, bounded-buffer, and callback types used by the Editor stream in `component_map_editor/services/RuntimeClient.h`
- [X] T009 Define RuntimeClient unified-stream start, cancellation, callback, retry, and negotiated-version APIs in `component_map_editor/services/RuntimeClient.h`
- [X] T010 Implement the shared stream state, cancellation synchronization, bounded callback handoff, and reconnect policy storage in `component_map_editor/services/RuntimeClient.cpp`
- [X] T011 [P] Add manager-facing stream lifecycle, snapshot/event, connection-state, and diagnostic signals/properties to `component_map_editor/componentmapeditormanager.h`
- [X] T012 Implement manager-side shared runtime model containers, sequence/deduplication cursor, and Qt-thread event application helpers in `component_map_editor/componentmapeditormanager.cpp`

**Checkpoint**: The additive contract compiles, shared stream types exist, and Editor/Core lifecycle ownership is defined without changing runtime command RPCs.

---

## Phase 3: User Story 1 - Receive real-time runtime updates without polling (Priority: P1) 🎯 MVP

**Goal**: Core publishes one unified stream and the Editor routes runtime status, component status, execution events, logs, and rejections to a shared model without periodic polling.

**Independent Test**: Start a Core test server, subscribe one Editor manager, publish each supported update type, and verify each update reaches the corresponding shared model/panel without a timer-driven query.

### Tests for User Story 1

- [X] T013 [P] [US1] Add Core unified-stream integration tests for snapshot delivery and runtime-status, component-status, execution-event, log, and rejection publication in `tests/tst_RuntimeProcessPhase5.cpp`
- [X] T014 [P] [US1] Add RuntimeClient stream-reader tests for one subscription, callback delivery, cancellation, and typed envelope decoding in `tests/tst_RuntimeClient.cpp`
- [X] T015 [P] [US1] Add Editor manager/QML contract assertions for shared signal/model updates from streamed events in `tests/tst_EditorQmlModuleContract.cpp`

### Implementation for User Story 1

- [X] T016 [US1] Add Core unified-event subscriber storage, monotonic stream-sequence assignment, bounded queues, and subscriber wake-up helpers in `component_map_runtime/include/component_map_runtime/RuntimeGrpcServer.h`
- [X] T017 [US1] Implement Core unified-event publication and bounded subscriber queue behavior in `component_map_runtime/src/RuntimeGrpcServer.cpp`
- [X] T018 [US1] Implement `EventService::SubscribeRuntimeEvents` with negotiated contract validation, snapshot-first delivery, ordered envelopes, cancellation, and subscriber cleanup in `component_map_runtime/src/RuntimeGrpcServer.cpp`
- [X] T019 [US1] Implement RuntimeClient's cancellable synchronous gRPC reader and typed callback conversion for `SubscribeRuntimeEvents` in `component_map_editor/services/RuntimeClient.cpp`
- [X] T020 [US1] Start exactly one unified subscription from the manager and marshal RuntimeClient callbacks onto the manager's Qt thread in `component_map_editor/componentmapeditormanager.cpp`
- [X] T021 [US1] Apply streamed runtime status, component status, execution history, logs, and rejections to the manager's shared observable model and emit the corresponding Qt notifications in `component_map_editor/componentmapeditormanager.cpp`
- [X] T022 [US1] Replace ExecutionPanel's runtime polling reads with manager-provided shared properties/signals in `component_map_editor/ui/qml/ExecutionPanel.qml`
- [X] T023 [US1] Update runtime-aware panel bindings to consume shared streamed state instead of initiating real-time query loops in `component_map_editor/ui/qml/panels/RuntimeOverviewPanel.qml`, `component_map_editor/ui/qml/panels/ComponentStatusPanel.qml`, `component_map_editor/ui/qml/panels/EventHistoryPanel.qml`, and `component_map_editor/ui/qml/panels/RejectionPanel.qml`

**Checkpoint**: User Story 1 is independently usable: one stream supplies all real-time observations and the open panels update without periodic observation polling.

---

## Phase 4: User Story 2 - Maintain a consistent editor snapshot across connection changes (Priority: P1)

**Goal**: Initial connections and reconnects establish a complete authoritative snapshot before live events, while stale, duplicate, malformed, and unknown events cannot corrupt the last valid model.

**Independent Test**: Interrupt the stream, change Core state, reconnect, and verify snapshot-first application, ordered newer-event handling, bounded retry, and visible connection diagnostics.

### Tests for User Story 2

- [X] T024 [P] [US2] Add snapshot-first reconnect and stream-lifecycle integration tests in `tests/tst_RuntimeProcessPhase5.cpp`
- [X] T025 [P] [US2] Add RuntimeClient retry, cancellation, address-change, and unsupported-contract-version tests in `tests/tst_RuntimeClient.cpp`
- [X] T026 [P] [US2] Add manager ordering, duplicate/stale filtering, malformed/unknown event, and degraded-state tests in `tests/tst_EditorQmlModuleContract.cpp`

### Implementation for User Story 2

- [X] T027 [US2] Implement authoritative Core snapshot construction containing runtime status, active graph, bounded component statuses, event history, logs, and rejections in `component_map_runtime/src/RuntimeGrpcServer.cpp`
- [X] T028 [US2] Enforce snapshot-first and monotonically increasing sequence semantics for initial and replacement subscriptions in `component_map_runtime/src/RuntimeGrpcServer.cpp`
- [X] T029 [US2] Implement RuntimeClient bounded exponential reconnect, stream termination reporting, and fresh-snapshot subscription in `component_map_editor/services/RuntimeClient.cpp`
- [X] T030 [US2] Implement atomic snapshot replacement, sequence filtering, event-identity deduplication, malformed/unknown-event diagnostics, and degraded-state transitions in `component_map_editor/componentmapeditormanager.cpp`
- [X] T031 [US2] Expose Disconnected, Connecting, Synchronizing, Live, Degraded, and Stopping states and actionable stream diagnostics through QML-facing properties in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T032 [US2] Render stream synchronization, reconnect, compatibility, overflow, and degraded diagnostics without reintroducing polling in `component_map_editor/ui/qml/panels/RuntimeOverviewPanel.qml` and `component_map_editor/ui/qml/ExecutionPanel.qml`

**Checkpoint**: User Stories 1 and 2 are independently testable; reconnect always establishes a fresh complete baseline before applying newer live events.

---

## Phase 5: User Story 3 - Remove editor polling loops while preserving explicit refresh (Priority: P2)

**Goal**: Remove runtime observation timers and per-panel loops, keep deliberate user Refresh actions, and ensure the Editor owns one stream for all runtime-aware panels.

**Independent Test**: Open at least five runtime-aware panels, observe requests for ten minutes, invoke explicit Refresh once, and verify exactly one shared stream plus one snapshot request and no periodic observation queries.

### Tests for User Story 3

- [X] T033 [P] [US3] Add no-polling and one-shared-subscription assertions for five runtime-aware panels in `tests/tst_EditorQmlModuleContract.cpp`
- [X] T034 [P] [US3] Add explicit-refresh request-count and model-update tests in `tests/tst_RuntimeClient.cpp` and `tests/tst_EditorQmlModuleContract.cpp`
- [X] T035 [P] [US3] Add runtime address-change, manager-destruction, and stream-reader cleanup tests in `tests/tst_RuntimeProcessPhase5.cpp`

### Implementation for User Story 3

- [X] T036 [US3] Remove `m_runtimePollTimer`, timer startup, timer teardown, and interval-driven refresh behavior while preserving explicit `refreshRuntimeStatus()` compatibility in `component_map_editor/componentmapeditormanager.h` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T037 [US3] Make explicit `Refresh` request one full snapshot and apply it to the existing shared model without creating a second subscription in `component_map_editor/componentmapeditormanager.cpp`
- [X] T038 [US3] Remove the ExecutionPanel polling Timer and retain only event-driven bindings plus explicit user actions in `component_map_editor/ui/qml/ExecutionPanel.qml`
- [X] T039 [US3] Remove runtime observation loops from reusable panels while preserving explicit Refresh actions in `component_map_editor/ui/qml/panels/RuntimeOverviewPanel.qml`, `component_map_editor/ui/qml/panels/ComponentStatusPanel.qml`, `component_map_editor/ui/qml/panels/EventHistoryPanel.qml`, and `component_map_editor/ui/qml/panels/RejectionPanel.qml`
- [X] T040 [US3] Cancel and join the old unified reader before runtime address replacement or manager destruction in `component_map_editor/services/RuntimeClient.cpp` and `component_map_editor/componentmapeditormanager.cpp`
- [X] T041 [US3] Preserve unrelated presentation, debounce, deferred-rendering, animation, and file-watching timers in `customize_example/qml/Main.qml` and other non-runtime-observation QML files

**Checkpoint**: All runtime-aware panels share one subscription, explicit Refresh remains available, and no runtime observation polling loop remains.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Validate compatibility, responsiveness, bounded resource behavior, documentation, and the complete feature workflow.

- [X] T042 [P] Add stream contract, backward-compatibility, and unsupported-version diagnostics coverage to `tests/tst_Phase1ProtoContracts.cpp` and `tests/tst_RuntimeClient.cpp`
- [X] T043 [P] Add bounded queue, coalescing, dropped-event diagnostic, and responsiveness coverage to `tests/tst_RuntimeProcessPhase5.cpp`
- [X] T044 [P] Update public runtime client and manager API comments for unified-stream ownership, lifecycle, explicit Refresh, and compatibility behavior in `component_map_editor/services/RuntimeClient.h` and `component_map_editor/componentmapeditormanager.h`
- [X] T045 Build the Editor, Core, generated protobuf, and focused test targets with `cmake --build build/Desktop_Qt_6_9_1_Debug -j2` and fix integration regressions in the affected source and build files
- [X] T046 Run the focused Runtime, EditorQml, and CustomizeExample test suite from `specs/011-editor-event-streaming/quickstart.md` and record the result in `specs/011-editor-event-streaming/quickstart.md`
- [X] T047 Execute every end-to-end scenario in `specs/011-editor-event-streaming/quickstart.md`, including ten-minute idle no-polling, reconnect snapshot-first ordering, malformed/stale-event handling, explicit Refresh, cancellation, and unsupported-version diagnostics
- [X] T048 Review the final diff against `specs/011-editor-event-streaming/spec.md`, `specs/011-editor-event-streaming/plan.md`, and `specs/011-editor-event-streaming/contracts/unified-runtime-events.md` and document any intentionally preserved polling/query behavior in `specs/011-editor-event-streaming/quickstart.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: No implementation dependency; baseline and inventory can begin immediately.
- **Phase 2 (Foundational)**: Depends on Phase 1 baseline; blocks all user-story implementation.
- **Phase 3 (US1)**: Depends on Phase 2; delivers the MVP event path.
- **Phase 4 (US2)**: Depends on the US1 stream and shared model; adds snapshot consistency and resilience.
- **Phase 5 (US3)**: Depends on US1 manager bindings and US2 lifecycle behavior; removes remaining observation loops while preserving Refresh.
- **Phase 6 (Polish)**: Depends on all desired user stories being complete.

### User Story Dependencies

- **US1 (P1)**: Starts after Phase 2. This is the MVP slice and establishes the unified stream.
- **US2 (P1)**: Starts after US1's stream and model interfaces exist; it extends the same lifecycle and event-application code.
- **US3 (P2)**: Starts after US1's QML bindings and US2 cancellation/snapshot behavior exist; it removes legacy polling safely.

### Parallel Opportunities

- Phase 1: T002 and T003 can run in parallel; T004 follows the baseline inventory.
- Phase 2: T007, T008, and T011 can run in parallel. T009/T010 depend on the shared types and generated protobuf contract.
- US1: T013-T015 can run in parallel before implementation. Core server work T016-T018 can proceed independently of Editor work T019-T023 after T006, with integration at T020.
- US2: T024-T026 can run in parallel. Core snapshot work T027-T028 and Editor resilience work T029-T032 can proceed in parallel after US1 interfaces are stable.
- US3: T033-T035 can run in parallel. QML cleanup T038-T039 can proceed in parallel with manager cleanup T036-T037 after shared model bindings are available.
- Polish: T042-T044 can run in parallel before T045-T048.

---

## Parallel Example: User Story 1

```text
# Write the independent tests together:
Task: T013 Core unified-stream integration tests in tests/tst_RuntimeProcessPhase5.cpp
Task: T014 RuntimeClient stream-reader tests in tests/tst_RuntimeClient.cpp
Task: T015 Editor/QML streamed-model contract tests in tests/tst_EditorQmlModuleContract.cpp

# Implement Core and Editor sides concurrently after the protobuf contract exists:
Task: T016-T018 Core subscriber and server-stream implementation
Task: T019 RuntimeClient reader implementation
Task: T022-T023 QML event-driven bindings

# Integrate only after both sides expose the agreed envelope:
Task: T020-T021 Manager subscription and shared model routing
```

## Parallel Example: User Story 2

```text
Task: T024 Snapshot/reconnect Core integration tests in tests/tst_RuntimeProcessPhase5.cpp
Task: T025 RuntimeClient retry and cancellation tests in tests/tst_RuntimeClient.cpp
Task: T026 Manager ordering and malformed-event tests in tests/tst_EditorQmlModuleContract.cpp
```

## Parallel Example: User Story 3

```text
Task: T033 No-polling/shared-subscription QML contract tests in tests/tst_EditorQmlModuleContract.cpp
Task: T034 Explicit-refresh request-count tests in tests/tst_RuntimeClient.cpp and tests/tst_EditorQmlModuleContract.cpp
Task: T035 Destruction/address-change cleanup tests in tests/tst_RuntimeProcessPhase5.cpp
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 baseline and inventory.
2. Complete Phase 2 additive protobuf contract and shared lifecycle foundation.
3. Complete Phase 3 Core stream, RuntimeClient reader, manager routing, and event-driven panel bindings.
4. Run the independent US1 tests and verify each event type arrives without a polling request.
5. Stop for MVP validation before adding reconnect resilience or removing every remaining legacy observation path.

### Incremental Delivery

1. Phase 1 + Phase 2: establish a compatible foundation.
2. US1: deliver real-time updates through one stream.
3. US2: add snapshot-first reconnect, ordering, deduplication, diagnostics, and bounded retry.
4. US3: remove manager and QML polling loops while retaining explicit Refresh.
5. Polish: run compatibility, performance, resource-bound, and quickstart validation.

### Definition of Done

- All tasks are marked complete in this file.
- One unified subscription serves all runtime-aware panels per runtime connection.
- Core sends a complete snapshot before live events on initial connect and reconnect.
- No runtime observation polling loop remains; unrelated local timers remain unchanged.
- Explicit Refresh and existing request/response commands continue to work.
- Focused tests and quickstart scenarios pass, including cancellation, compatibility, ordering, malformed-event, and bounded-buffer cases.

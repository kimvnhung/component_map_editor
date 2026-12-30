# Feature Specification: Replace Editor Polling with Runtime Event Streaming

**Feature Branch**: `dev-with-speckit`

**Created**: 2026-12-30

**Status**: Draft

**Input**: User description: "Thay đổi toàn bộ cơ chế looping trên editor, các tính năng yêu cầu cập nhật real time cần được thay thế bằng luồng sự kiện streaming giữa editor và core"

## Clarifications

### Session 2026-12-30

- Q: Bạn muốn Core cung cấp một stream hợp nhất cho tất cả runtime updates, hay giữ nhiều stream riêng theo từng nhóm dữ liệu? → A: Một stream hợp nhất cho status, component status, execution events, logs và rejections.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Receive real-time runtime updates without polling (Priority: P1)

As an editor user, I want runtime status and execution updates to arrive automatically from Core, so that the editor reflects current runtime state without repeatedly querying the runtime on a timer.

**Why this priority**: Polling creates unnecessary traffic, delayed updates, and duplicated refresh logic. Event streaming is the required communication model for real-time editor behavior.

**Independent Test**: Connect the editor to a running Core, change runtime state and emit runtime events, and verify that the editor receives and displays each update without a periodic polling loop.

**Acceptance Scenarios**:

1. **Given** the editor is connected to Core, **When** Core publishes a runtime status update, **Then** the editor updates the runtime overview from the received event without issuing a periodic status query.
2. **Given** Core publishes an execution event, log, rejection, or component-status update, **When** the editor receives it, **Then** the corresponding editor model and panel update without a manual refresh action.
3. **Given** no runtime event has been published, **When** the configured observation period elapses, **Then** the editor sends no periodic polling request solely to keep the UI current.

---

### User Story 2 - Maintain a consistent editor snapshot across connection changes (Priority: P1)

As an editor user, I want the editor to recover a complete current runtime view after a connection loss or reconnect, so that streaming updates do not leave stale or partial information in the panels.

**Why this priority**: A streaming-only UI must handle disconnects and reconnects explicitly. A complete snapshot establishes a reliable baseline before new events are applied.

**Independent Test**: Disconnect the editor from Core, change runtime state while disconnected, reconnect, and verify that the editor receives a full current snapshot followed by new events.

**Acceptance Scenarios**:

1. **Given** the editor reconnects to Core, **When** the connection is established, **Then** Core provides a full runtime snapshot before subsequent live events are applied.
2. **Given** the stream terminates unexpectedly, **When** the editor detects the termination, **Then** it exposes a disconnected state and attempts reconnection according to the configured retry policy without starting a polling loop.
3. **Given** events arrive after a snapshot, **When** the editor processes them, **Then** updates are applied in stream order and stale events do not overwrite newer state.

---

### User Story 3 - Remove editor polling loops while preserving explicit refresh (Priority: P2)

As an integrating application developer, I want real-time panels to use one shared event subscription instead of independent timers, while retaining explicit refresh actions for diagnostic or user-requested recovery.

**Why this priority**: Removing duplicated loops reduces load and makes the event flow consistent across reusable Editor modules without removing deliberate user controls.

**Independent Test**: Load all runtime-aware Editor panels and inspect runtime requests while events are streamed; verify no panel starts a periodic loop, while a user-selected Refresh still performs an explicit snapshot request.

**Acceptance Scenarios**:

1. **Given** multiple runtime-aware panels are open, **When** the editor connects, **Then** they consume updates from the shared subscription rather than creating separate polling loops.
2. **Given** a user selects Refresh, **When** the action is invoked, **Then** the editor requests one explicit full snapshot and updates all dependent panels from that snapshot.
3. **Given** the editor is destroyed or the runtime address changes, **When** the subscription is no longer needed, **Then** the stream is cancelled and no background stream operation remains attached to the old runtime.

### Edge Cases

- The stream is interrupted while events are being processed.
- Events arrive out of order, are duplicated, or contain an unknown event type.
- A snapshot and a live event overlap during reconnect.
- The runtime address changes while a subscription is active.
- Core is reachable but does not support the negotiated event-stream contract version.
- A high event rate exceeds the UI's immediate processing capacity.
- A component, event, or rejection referenced by an update no longer exists in the current graph.
- The editor has no runtime connection when a panel is opened.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Core MUST expose one versioned server-streaming subscription per runtime connection that delivers runtime status, component status, execution events, runtime logs, and rejection updates required by real-time Editor panels.
- **FR-002**: The unified streaming contract MUST include runtime status, component status, execution events, runtime logs, and rejection updates, each with an event identity, event type, occurrence time, and ordering sequence or equivalent freshness marker.
- **FR-003**: Editor MUST maintain exactly one shared unified runtime event subscription per runtime connection and MUST route received updates to the appropriate observable models and QML panels.
- **FR-004**: Editor MUST NOT use periodic polling loops to keep runtime status, component status, event history, runtime logs, or rejections current.
- **FR-005**: Editor MUST request and apply a full runtime snapshot when a connection is first established or re-established, before applying subsequent live events.
- **FR-006**: Core MUST provide a complete snapshot containing the current runtime status, active graph information, component statuses, and current observable event/log/rejection state required by the Editor.
- **FR-007**: Editor MUST detect stream termination, expose connection state, cancel obsolete subscriptions, and retry connection according to a bounded, configurable retry policy without falling back to periodic polling.
- **FR-008**: Editor MUST apply streamed updates in order and MUST reject or safely ignore duplicate, stale, malformed, or unknown events without corrupting the current snapshot.
- **FR-009**: Existing explicit user actions such as Refresh MUST remain available and MUST request at most one explicit snapshot per invocation.
- **FR-010**: Runtime-aware reusable QML modules MUST consume shared Editor models/signals and MUST NOT create independent runtime polling timers.
- **FR-011**: The streaming contract MUST support capability/version negotiation and return an actionable diagnostic when Core and Editor cannot agree on a supported contract version.
- **FR-012**: Stream processing MUST remain responsive under the agreed event-rate target and MUST apply backpressure, coalescing, or bounded buffering without unbounded memory growth.
- **FR-013**: The change MUST preserve the existing Core/Editor boundary: Core remains authoritative for runtime state and execution observations, while Editor presents and routes received state.
- **FR-014**: Existing request/response commands MUST remain available for user actions such as deploy, activate, start, stop, publish, and explicit refresh; streaming replaces only real-time observation polling.

### Key Entities *(include if feature involves data)*

- **Unified runtime event stream**: One versioned ordered stream of live status, component status, execution event, log, and rejection updates from Core to one Editor runtime connection.
- **Runtime snapshot**: A complete point-in-time representation used as the baseline on initial connection and reconnect.
- **Runtime event**: An update with identity, type, sequence/freshness information, timestamp, payload, and optional diagnostic.
- **Editor runtime model**: The shared observable state consumed by RuntimeOverview, Execution, component-status, history, log, and rejection panels.
- **Stream subscription**: The single lifecycle-bound unified stream connection between one Editor manager and one Core runtime, including negotiation, cancellation, and retry state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: During a 10-minute idle observation period, runtime-aware Editor panels issue zero periodic polling requests for real-time updates.
- **SC-002**: At least 95% of runtime updates are visible in the corresponding Editor panel within 500 milliseconds of Core publishing them under the agreed normal event rate.
- **SC-003**: After reconnect, 100% of test runs apply a complete snapshot before applying post-reconnect live events, with no stale state visible after synchronization completes.
- **SC-004**: Opening five runtime-aware panels creates exactly one shared subscription and no more than one active stream per runtime connection.
- **SC-005**: Duplicate, stale, malformed, and unknown events in the resilience test set never corrupt the editor's last valid snapshot.
- **SC-006**: Under the agreed event-rate target, the editor remains responsive and bounded buffering prevents unbounded memory growth.
- **SC-007**: Existing explicit Refresh, deploy, start, stop, and other user commands continue to work with their current success and failure diagnostics.

## Assumptions

- Core and Editor continue to communicate through the existing local runtime communication boundary, with a backward-compatible versioned contract extension.
- Server-streaming is the canonical mechanism for real-time observations; request/response operations remain the mechanism for commands and explicit snapshots.
- The existing runtime log stream can be unified with the shared observation subscription or adapted behind the same Editor subscription lifecycle.
- A full snapshot is available from Core and is authoritative for reconnect recovery.
- The initial scope covers runtime-aware Editor polling loops, not unrelated UI timers used for transient presentation effects, debouncing, animation, or local file watching.
- Authentication remains unchanged from the current local-runtime scope unless a later security decision requires otherwise.
- Event retention and snapshot payload limits will use bounded defaults appropriate for the current desktop editor; historical replay is not required for reconnect.

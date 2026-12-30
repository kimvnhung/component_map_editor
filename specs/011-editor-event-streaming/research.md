# Research: Replace Editor Polling with Runtime Event Streaming

## Decision 1: Use one unified server stream per Editor–Core connection

- **Decision**: Extend the versioned runtime event contract with one server-streaming subscription carrying a discriminated runtime update envelope. The envelope covers runtime status, component status, execution events, logs, and rejections.
- **Rationale**: The clarification selected one unified stream. A single ordered sequence gives the Editor one lifecycle, one reconnect policy, one deduplication cursor, and deterministic snapshot-to-event ordering. The repository already has a log-only stream in `RuntimeEvents`; the new contract should supersede that as the shared observation path while preserving command RPCs.
- **Alternatives considered**: Separate streams per data type were rejected because they require independent reconnects and make cross-type ordering ambiguous. Keeping only the existing log stream was rejected because it cannot carry status, component, event, and rejection updates.

## Decision 2: Use snapshot-then-live ordering for initial connection and reconnect

- **Decision**: Add a streaming request that negotiates supported contract versions and requests a subscription. Core sends exactly one complete snapshot message first, then live update messages with a monotonically increasing stream sequence. The Editor replaces its observable runtime model from the snapshot, sets the last sequence, and applies only subsequent newer events.
- **Rationale**: The constitution explicitly requires a full snapshot after reconnect followed by new events; replaying historical events is not required. A single stream sequence makes duplicate and stale filtering deterministic.
- **Alternatives considered**: Client-side fan-out of independent query calls was rejected because it recreates polling-like synchronization and can produce inconsistent cross-panel state. Event replay was rejected for the initial scope because reconnect recovery only requires the current snapshot.

## Decision 3: Keep commands request/response and make refresh explicit

- **Decision**: Deploy, activate, start, stop, publish, and explicit Refresh remain request/response operations. Refresh requests one full snapshot through the existing query/control boundary and updates the same shared runtime model; it does not create a second stream.
- **Rationale**: Commands have clear completion/error responses and are not observations. This preserves compatibility and avoids using the event stream as a command channel.
- **Alternatives considered**: Converting all commands to a bidirectional stream was rejected as unnecessary scope and a larger compatibility change.

## Decision 4: Centralize stream ownership in RuntimeClient/EditorManager

- **Decision**: `RuntimeClient` owns one cancellable reader thread and stream lifecycle; `ComponentMapEditorManager` owns the shared observable model and forwards queued Qt signals to QML. Callbacks from the reader must not mutate QML-facing state directly from the gRPC thread.
- **Rationale**: Existing log subscription already demonstrates a reader thread, but the unified stream needs safe cancellation, reconnect, address-change handling, and ordered model updates. Central ownership prevents each panel from creating its own stream.
- **Alternatives considered**: Letting each QML panel subscribe independently was rejected because it violates the one-stream requirement and duplicates buffering/reconnect behavior.

## Decision 5: Bounded buffering and bounded reconnect backoff

- **Decision**: Use a bounded event queue with an explicit overflow policy: coalesce replaceable state updates by key where possible, retain newest state, and expose a diagnostic when non-coalescible events are dropped. Reconnect uses configurable bounded exponential backoff with a maximum delay and no periodic status polling fallback.
- **Rationale**: The feature requires responsiveness and no unbounded memory growth. State updates are naturally coalescible, while logs/history/rejections need bounded retention already represented by the existing panel limits.
- **Alternatives considered**: Unlimited buffering was rejected because a disconnected/high-rate runtime could exhaust memory. Immediate synchronous delivery was rejected because it can block the gRPC reader and UI thread.

## Decision 6: Preserve unrelated local timers

- **Decision**: Remove only runtime observation loops: `ExecutionPanel` polling and manager runtime poll timer. Keep timers used for transient UI effects, one-shot deferred rendering, debounce, animation, or file watching unless a separate requirement identifies them as runtime observation loops.
- **Rationale**: The specification scope targets real-time runtime updates, not every use of `QTimer` in the application. This avoids breaking local UI behavior unrelated to Core observation.
- **Alternatives considered**: Removing every timer was rejected because it would include presentation-only behavior and local file watcher workflows that do not poll Core.

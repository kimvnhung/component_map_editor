# Research: Show gRPC Errors in LogPanel

## Decision 1: Report failures at the RuntimeClient boundary

- **Decision**: Add a centralized, context-aware reporting path around `RuntimeClient`'s shared gRPC status handling, while preserving each existing method's `QString *error` behavior.
- **Rationale**: Unary Editor-to-Core methods already converge on `checkRpc`, so this covers the broadest surface without duplicating logging in every caller. The client boundary has the authoritative `grpc::StatusCode` and status message.
- **Alternatives considered**:
  - Log only in `ComponentMapEditorManager` callers: rejected because it misses direct RuntimeClient users and requires repetitive handling at every call site.
  - Change every protobuf response to carry transport errors: rejected because transport status is already available locally and this would unnecessarily change compatible contracts.

## Decision 2: Use the existing centralized log sink and LogSessionStore

- **Decision**: Emit gRPC failure records through the existing `base_log` sink so `ComponentMapEditorManager` stores them in `LogSessionStore` and exposes them through the existing `logRecords` property.
- **Rationale**: LogPanel already supports the required level filtering, keyword search, reverse chronological order, unknown-level fallback, and 10,000-record retention. Reusing this path also ensures failures remain available while the panel is closed.
- **Alternatives considered**:
  - Add a gRPC-specific list or QML model: rejected because it duplicates existing session logging and would diverge in filtering/retention behavior.
  - Add a new protobuf log event for client transport failures: rejected because the failure is observed in the Editor client and is not a Core-generated runtime record.

## Decision 3: Treat unary failures and non-cancelled stream termination as loggable failures

- **Decision**: Report handled non-OK unary RPC statuses and non-cancelled failures returned by streaming `Finish()`. Preserve existing reconnect behavior for the runtime event stream.
- **Rationale**: These are the two places where the Editor receives a handled gRPC failure. The runtime event stream currently synthesizes a diagnostic envelope, but that diagnostic does not enter the centralized log stream; the runtime log stream currently discards its final status.
- **Alternatives considered**:
  - Log only unary calls: rejected because event/log stream failures are part of Editor-to-Core communication and can silently stop or reconnect.
  - Log intentional cancellation: rejected because normal shutdown would create misleading errors.

## Decision 4: Preserve status and operation context in existing LogRecord fields

- **Decision**: Use source `editor` for client-observed failures, level `error`, a gRPC-specific code/context containing the operation and numeric status, and the original status message as the user-facing message. Use `gRPC request failed` when the status message and operation context are empty.
- **Rationale**: Existing `LogRecord` already exposes `source`, `code`, `context`, and `message`; LogSessionStore searches all of these fields. This makes failures identifiable without changing the protobuf schema or LogPanel UI.
- **Alternatives considered**:
  - Use source `gRPC`: rejected because the clarified requirement requires `Editor` or `Core` as the system source.
  - Flatten all details into `message`: rejected because it weakens structured filtering and loses the existing field semantics.

## Decision 5: Deduplicate only repeated handling of one failure, not retry attempts

- **Decision**: Keep one report per distinct failed attempt. Suppress only a repeated report caused by handling the same failure callback/event more than once; intentional cancellation is never reported.
- **Rationale**: Retry attempts are diagnostically meaningful and must remain visible, while the same callback should not create duplicate records. The deduplication key must be local to the reporting boundary and must not collapse separate attempts that share a status code or message.
- **Alternatives considered**:
  - Time-window aggregation: rejected because it can hide retry storms and changes the required one-record-per-attempt behavior.
  - Keep only the final retry failure: rejected because intermediate failures are useful for diagnosis.

## Decision 6: No protobuf contract change

- **Decision**: Do not modify `proto/runtime/event.proto` for this feature.
- **Rationale**: Existing `RuntimeLogRecord` is already sufficient for Core-generated logs, while Editor-side gRPC transport status is available directly from `grpc::Status`. Avoiding a schema change minimizes compatibility and regeneration risk.
- **Alternatives considered**:
  - Add a transport-error oneof to `RuntimeEventEnvelope`: rejected because the Core did not observe the Editor-side transport failure and the existing Editor log sink is the correct destination.

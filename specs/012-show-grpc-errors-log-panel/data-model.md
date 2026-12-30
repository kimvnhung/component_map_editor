# Data Model: gRPC Failure Logging

## gRPC Failure Record

A client-observed, handled failure from Editor-to-Core gRPC communication represented in the existing centralized `LogRecord` shape.

| Field | Source/meaning | Required behavior |
|---|---|---|
| `sequence` | Assigned by the session store | Monotonically assigned for stable ordering; the incoming value is not trusted by the store |
| `timestamp_ms` | Failure observation time | Used with sequence for newest-first ordering |
| `level` | Failure severity | Always `error` for a handled gRPC failure |
| `source` | Observing system | `editor`; the record may include Core operation context but is emitted by the Editor client |
| `code` | Structured failure category | Identifies gRPC and preserves the numeric status code when available |
| `context` | Operation/request context | Names the RPC or stream operation and includes gRPC status context when available |
| `message` | User-facing detail | Original gRPC status message when non-empty after trimming whitespace; otherwise `gRPC request failed` |

## Record lifecycle

1. **Observed**: `RuntimeClient` receives a non-OK unary status or a non-cancelled streaming `Finish()` status.
2. **Normalized**: The status code, operation context, source, level, and fallback message are mapped into a `LogRecord`.
3. **Emitted**: The record is sent through the existing `base_log` sink.
4. **Retained**: `ComponentMapEditorManager` appends it to the session `LogSessionStore`, even if LogPanel is closed or the current filter hides it.
5. **Displayed**: LogPanel displays it through the existing ordering, filtering, and keyword-search behavior.
6. **Evicted**: If the session exceeds 10,000 records, the oldest records are removed according to existing store behavior.

## Failure and deduplication rules

- Each distinct failed unary attempt or failed stream attempt produces one record.
- A repeated handling of the same failure callback/event must not produce a second record.
- Separate retry attempts must remain separate records, even when they have the same status code and message.
- Intentional subscription cancellation during shutdown or explicit stop is not a user-visible failure record.
- Missing status messages and missing operation context must not produce an empty message; use `gRPC request failed`.
- An unrecognized status code remains searchable and displayable through the existing `code`/`context` fields and must not be dropped.

## Relationships

- `RuntimeClient` observes `Runtime Operation` failures and emits `gRPC Failure Record` values.
- `ComponentMapEditorManager` owns the session collection of `LogRecord` values.
- `LogPanel` reads the manager's filtered session records; it does not own or transform the failure lifecycle.

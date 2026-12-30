# Data Model: Centralized Logging

## Log Record

A normalized, session-visible record from Core or Editor.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `sequence` | unsigned 64-bit integer | yes | Monotonic within the Editor session; final tie-breaker for newest-first ordering. |
| `timestamp` | signed 64-bit milliseconds | yes | Event creation time; records sort descending by timestamp, then descending by sequence. |
| `level` | enum/string category | yes | Canonical categories: trace, debug, info, warning, error, critical. Unknown input maps to `unknown`/fallback display without dropping the record. |
| `source` | enum/string | yes | `core` or `editor`; source is included in keyword matching. |
| `code` | string | no | Producer tag/code; exposed as displayed context where present. |
| `context` | string | no | Display/filter context such as tag or source location. |
| `message` | string | yes | May be empty/whitespace; UI must render safely. Included in keyword matching. |

### Validation and normalization

- Missing source defaults to the producer's known source; invalid source is normalized to a safe fallback and retained.
- Unknown levels are retained and displayed with the fallback label rather than rejected.
- `message`, `code`, and `context` are treated as safe display strings; empty values do not invalidate the record.
- The searchable text is the case-folded concatenation of `message`, `source`, and displayed `context` (including `code` if it is part of that displayed context).
- Records are inserted into the combined session store once. The store retains at most 10,000 records and removes the oldest record first when full, without user notification.

## Log Filter

Session UI state used by `LogPanel`.

| Field | Type | Rules |
|---|---|---|
| `levels` | set of canonical level values | Empty means all levels; non-empty means OR within levels. |
| `keyword` | string | Case-insensitive match against Log Record message, source, and displayed context. |

A record is visible iff it matches the selected-level predicate AND the keyword predicate. Filter state is preserved while switching inspector tabs during the current session.

## Log Session Store

An in-memory aggregate owned by Editor for one application session.

- Accepts Editor records from the structured `base_log` sink.
- Accepts Core records only from the active post-connect stream.
- Drops Core records emitted before a new connection/reconnection because no historical backfill is requested.
- Assigns/retains a stable sequence and publishes incremental changes to the QML read model.
- Does not persist the combined stream across application restarts.

## Runtime Log Stream

A Core-to-Editor stream lifecycle:

1. Editor establishes a runtime connection.
2. Editor starts a stream for new Core records.
3. Core sends records created after stream establishment.
4. On disconnect, already accepted records remain in the store and the stream ends.
5. On reconnect, Editor starts a new stream; no pre-reconnection historical records are requested.

## Relationships

- One `Log Session Store` contains up to 10,000 `Log Record` instances.
- One `Log Filter` selects a view over the store; it does not mutate records.
- One `Runtime Log Stream` produces Core `Log Record` instances for the active connection epoch.
- Editor `base_log` dispatch produces Editor `Log Record` instances independently of Core availability.

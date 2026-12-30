# Data Model: Unified Runtime Event Streaming

## Runtime Event Stream

One ordered server-streaming channel from Core to one Editor runtime connection.

| Field | Type | Rules |
|---|---|---|
| contract version | string | Must be negotiated and supported by both Core and Editor. |
| stream sequence | unsigned integer | Monotonically increases for messages on one runtime stream. |
| event identity | string | Identifies a snapshot or event; duplicates must be safe to ignore. |
| event type | enum/discriminator | Snapshot, runtime status, component status, execution event, log, rejection, diagnostic, or stream lifecycle update. |
| occurred timestamp | integer timestamp | Captures when Core observed/created the update. |
| payload | typed event payload | Must match the event type; malformed payloads do not mutate the last valid model. |
| diagnostic | optional diagnostic | Explains negotiation, stream, overflow, or event processing failures. |

## Runtime Snapshot

A complete authoritative baseline sent at initial subscription and after reconnect or explicit Refresh.

Contains:

- runtime status, runtime identity, protocol version, and active graph version;
- current component statuses required by the Editor;
- bounded observable event history;
- bounded runtime log records;
- bounded rejection records;
- snapshot sequence/cursor used to order subsequent live events.

A snapshot atomically replaces the shared Editor runtime model. It must be applied before live events with a newer sequence.

## Runtime Event Payloads

- **Runtime status update**: lifecycle status, active graph version, runtime identity, and optional message.
- **Component status update**: component identity, type, status, mailbox depth, state, and optional diagnostic.
- **Execution event**: event identity, target/source component, message type, status, failure details, and occurrence time.
- **Runtime log update**: level, source, code, message, context, timestamp, and sequence.
- **Rejection update**: event identity, idempotency key, target component, route, reason code, mailbox depth, and timestamp.
- **Diagnostic update**: stable code, severity, addressable path, and actionable message.

Unknown event types are ignored with a diagnostic and do not invalidate the current snapshot.

## Editor Runtime Model

The single observable model owned by `ComponentMapEditorManager` and consumed by QML panels.

| State | Meaning | Transition |
|---|---|---|
| Disconnected | No usable stream to Core | Initial state, stream termination, address change, or failed reconnect |
| Connecting | Negotiation/subscription is being established | Disconnected → Connecting |
| Synchronizing | Snapshot is being received/applied | Connecting → Synchronizing |
| Live | Snapshot applied; newer events are accepted | Synchronizing → Live |
| Degraded | Stream is live but diagnostics indicate dropped/coalesced updates | Live → Degraded; returns to Live after a valid snapshot |
| Stopping | Subscription cancellation is in progress | Any connected state → Stopping |

## Stream Subscription

One lifecycle-bound subscription per runtime address.

- **Identity**: runtime address plus negotiated contract version.
- **Owner**: `RuntimeClient`, coordinated by `ComponentMapEditorManager`.
- **Cancellation**: explicit on destruction, address change, or replacement subscription.
- **Retry**: bounded exponential backoff with configurable initial delay, maximum delay, and retry count/continuous bounded policy.
- **Ordering cursor**: last applied stream sequence and event identity deduplication set bounded to the current snapshot window.
- **Buffer**: bounded queue; replaceable state updates may be coalesced by component/runtime key.

## Relationships

- One Editor manager owns one `StreamSubscription` for one runtime address.
- One stream provides many `RuntimeEvent` messages.
- One `RuntimeSnapshot` initializes/replaces one `EditorRuntimeModel`.
- Runtime-aware panels observe the same `EditorRuntimeModel`; they never own a subscription.
- Explicit commands and Refresh update or request the same model but do not create additional streams.

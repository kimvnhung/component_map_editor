# Unified Runtime Events Contract

## Scope

This contract adds one versioned server-streaming observation subscription between Editor and Core. It replaces periodic observation queries, but does not replace request/response command RPCs.

## Subscription

`SubscribeRuntimeEvents(RuntimeEventSubscriptionRequest) returns (stream RuntimeEventEnvelope)`

The request contains:

- `subscriber_id`: stable Editor subscriber identity;
- `supported_contract_versions`: versions the Editor can decode;
- `requested_snapshot`: must be true for initial and reconnect subscriptions;
- optional runtime/graph filters, if supported by the current runtime contract.

Core returns an actionable diagnostic and terminates the stream when no mutually supported contract version exists.

## Envelope requirements

Every envelope contains:

- selected contract version;
- monotonically increasing `stream_sequence` scoped to the runtime stream;
- unique `event_id`;
- `event_type` discriminator;
- `occurred_at_unix_ms`;
- exactly one typed payload or a diagnostic.

The first successful envelope after subscription MUST be a `snapshot`. Subsequent envelopes are live events with a newer sequence.

## Event types

The unified stream MUST support:

- `snapshot`: complete runtime status, active graph, component statuses, bounded event history, logs, and rejections;
- `runtime_status`: lifecycle state and active graph changes;
- `component_status`: component state and mailbox changes;
- `execution_event`: execution lifecycle, success, failure, and observation events;
- `runtime_log`: structured runtime log record;
- `rejection`: rejected event/route information;
- `diagnostic`: stream or observation issue with stable code and actionable message.

## Ordering and recovery

- Core MUST send messages in stream sequence order.
- Editor MUST ignore duplicate or stale sequences and safely ignore unknown/malformed payloads.
- Editor MUST apply the snapshot atomically before live events.
- Reconnect MUST create a new subscription and request a fresh snapshot; historical replay is not required.
- Stream cancellation MUST stop the reader and release the old runtime subscription before a replacement address/subscription is installed.

## Backpressure and retention

- Core and Editor MUST use bounded buffering.
- Replaceable status updates MAY be coalesced by runtime/component key.
- Non-coalescible event loss MUST emit a diagnostic and mark the Editor model degraded until a fresh snapshot is applied.
- Snapshot histories, logs, and rejections remain bounded by explicit limits.

## Compatibility

- Existing command/query RPCs remain unchanged.
- Existing log-only subscription may be retained temporarily for backward compatibility, but the Editor MUST use the unified subscription for runtime-aware panels once the negotiated contract is supported.
- Protobuf package/version changes MUST preserve backward compatibility within supported versions and include contract tests.

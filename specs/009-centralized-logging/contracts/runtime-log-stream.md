# Runtime Log Stream Contract

## Compatibility

This is an additive `cme.runtime.v1` contract change. Existing `RuntimeQuery.ListRuntimeLogs` and `RuntimeLogItem` remain available for existing clients. New clients use the server-streaming log RPC. The generated contract must remain compatible with clients that do not implement the new RPC.

## Messages

The implementation should add a structured log message in the versioned runtime protobuf package with these logical fields:

- `timestamp_ms`: event creation time in milliseconds.
- `level`: canonical level string or enum value.
- `source`: `core` for this stream's producer.
- `code`: producer code/tag.
- `message`: human-readable message.
- `context`: displayed context suitable for filtering.
- `sequence`: monotonically increasing Core sequence for stable ordering/deduplication within the active runtime process.

The server must preserve unknown levels as data; the Editor maps them to its fallback display label.

## RPC behavior

Add a server-streaming RPC on the existing runtime event service, for example:

```text
SubscribeRuntimeLogs(LogSubscriptionRequest) returns (stream RuntimeLogItem)
```

The request identifies the subscription start for the current connection. It does not request historical rows. The server emits only records created after the subscription is accepted. A stream terminates when the runtime shuts down or the client cancels/disconnects.

The Editor must:

- start a new subscription after each successful connection or reconnection;
- append only records received from the active subscription;
- keep records already accepted when the stream disconnects;
- not call the historical query to backfill pre-reconnection Core logs;
- continue accepting local Editor records while the stream is unavailable.

## Failure behavior

- A stream setup or transport failure must not clear the existing session store.
- The Editor exposes the existing runtime status/error mechanism for connection failure; logging the failure must avoid recursive capture.
- Malformed or unknown level values do not terminate the whole log view; the record is normalized and retained where transport decoding permits.

## Editor QML contract

`LogPanel.qml` consumes the centralized session read model and exposes:

- records ordered newest-first;
- selected level set;
- keyword text;
- empty-state presentation;
- filter state preserved while the panel's containing tab changes.

`ExecutionPanel.qml` no longer exposes or renders the centralized log list. Existing execution status, deployment, component status, event history, and rejection presentation remain available.

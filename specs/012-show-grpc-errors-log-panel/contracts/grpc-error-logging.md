# gRPC Error Logging Contract

## Scope

This is an additive observability contract for handled Editor-to-Core gRPC failures. It does not change the protobuf service methods or response messages.

## Emission contract

For every distinct failed gRPC attempt observed by the Editor client:

- Emit exactly one centralized `LogRecord` with level `error`.
- Set the system source to `editor`.
- Preserve the numeric gRPC status in the structured `code` and/or context representation.
- Include a stable operation name in `context` when known (for example, a control, query, publish, or stream operation).
- Preserve the original status message in `message` when non-blank.
- Use `gRPC request failed` whenever the status message is empty or contains only whitespace; preserve the operation in `context`.

## Stream contract

- A non-cancelled non-OK `Finish()` from a runtime event or runtime log stream is a failed attempt and emits one record.
- A deliberate cancellation used by `stopRuntimeEventSubscription`, `stopRuntimeLogSubscription`, or client shutdown does not emit a failure record.
- Existing event-stream reconnect and snapshot behavior remains unchanged.
- Existing synthetic runtime diagnostic events may continue to update runtime state, but they must not create a second centralized gRPC record for the same stream termination.

## Compatibility

- Existing `RuntimeClient` return values and caller-facing `QString *error` messages remain available.
- Existing protobuf files and generated service interfaces are unchanged.
- Existing `LogRecord`, `LogSessionStore`, manager QML properties, filters, retention, and ordering remain compatible.
- Consumers that ignore the new centralized records continue to work.

## Validation

The contract is validated by the scenarios in [quickstart.md](../quickstart.md), including unary failure, stream failure/reconnect, empty-message fallback, cancellation exclusion, retry-attempt retention, filtering, and records collected while LogPanel is closed.

# Core Runtime Public Contract

## Audience

Editor clients and integrating applications that control or observe the independent Core runtime.

## Services

The current protobuf contract is in `proto/runtime/` and consists of:

- `RuntimeControl`: deploy, activate, start, stop, and status query.
- `RuntimeQuery`: catalog, component status, event history, runtime logs, rejections, and discovery lifecycle query.
- `RuntimeEvents`: publish runtime events and receive accepted/duplicate/error results.

## Boundary rules

- The runtime is independently operable and may run in a separate process.
- The initial transport is gRPC over loopback Local TCP without authentication.
- Protobuf packages are versioned.
- Unsupported contract versions cause connection rejection with an actionable diagnostic.
- Core is authoritative for validation before execution.

## Observable state

Core exposes lifecycle status, runtime identity, graph version, protocol version, catalog information, diagnostics, component status, logs, event/rejection observations, and a full snapshot suitable for reconnect.

## Validation and failure behavior

Core MUST prevent execution when graph validation, package/dependency resolution, schema/mapping compatibility, or contract negotiation fails. Responses identify success/failure and expose an error code/message or diagnostic information. A failed catalog update MUST preserve the last valid catalog.

## Version policy

The reference identifies currently supported versions only. It does not promise compatibility with older Editor/Core versions. Compatibility is checked when Editor connects to Core; the clarified feature does not require a repeated compatibility handshake before every later runtime operation.

## Open decisions

Discovery source, external schema/version rules, catalog/execution threading, removed catalog component behavior, and payload/duplicate output-key rules remain open and must not be inferred from this contract.

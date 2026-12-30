# Implementation Plan: Show gRPC Errors in LogPanel

**Branch**: `012-show-grpc-errors-log-panel` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/012-show-grpc-errors-log-panel/spec.md`

## Summary

Make handled Editor-to-Core gRPC failures visible in the existing centralized session log stream. The implementation will report unary RPC failures from the shared `RuntimeClient` error path, report non-cancelled streaming failures, normalize missing status messages to `gRPC request failed`, and preserve operation/source/status context in the existing `LogRecord` fields. An additive structured-record emission helper in `base_log` dispatches through existing sinks. The existing `LogSessionStore` and `LogPanel` remain the single storage and presentation path; no second log model or domain-specific behavior is introduced.

## Technical Context

**Language/Version**: C++17 with Qt 6 and QML

**Primary Dependencies**: gRPC C++/Protocol Buffers, Qt 6, existing `base_log` centralized logging sink, CMake

**Storage**: In-memory, session-scoped `LogSessionStore` capped at 10,000 records; no durable storage

**Testing**: Qt Test contract/unit tests, existing in-process gRPC fixtures, CMake/CTest

**Target Platform**: Qt 6 desktop application and independently runnable Core runtime on the project's supported desktop platforms; initial transport remains loopback TCP

**Project Type**: Embeddable Qt/C++/QML editor and separate Core runtime library/process

**Performance Goals**: Preserve current centralized logging behavior and LogPanel usability with up to 10,000 records; reporting a handled gRPC failure must not block the RPC caller or stream reader beyond existing logging overhead

**Constraints**: Keep existing public RuntimeClient method signatures and protobuf contracts compatible; do not log intentional subscription cancellation as an error; produce one record for each distinct failed attempt while avoiding duplicate handling of the same failure callback; keep Core and Editor domain-neutral

**Scale/Scope**: All handled Editor-to-Core unary RPCs and runtime event/log stream termination failures; current-session records only; no unhandled process crashes, unrelated transport-library logs, retry-policy changes, or durable logging

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Core/Editor boundary**: PASS. The change is generic runtime observability in the Editor client and existing Core communication contract; it adds no domain process or workflow behavior.
- **Independent runtime and protobuf/gRPC communication**: PASS. Existing `RuntimeService`/runtime event contracts remain in use; no transport boundary is bypassed.
- **Observable runtime and reconnect**: PASS. Stream reconnect behavior is preserved. Non-cancelled failures become visible while intentional shutdown remains quiet.
- **Compatible public contracts**: PASS. Existing `RuntimeClient` signatures and protobuf fields remain compatible. Any new helper/callback is internal or additive, and tests cover the existing contract.
- **Required testing and documentation**: PASS. The plan includes focused RuntimeClient, centralized logging, and integration-level validation; contract impact is documented in [contracts/grpc-error-logging.md](contracts/grpc-error-logging.md).
- **Open architecture decisions**: PASS. No unresolved discovery, schema, threading, package, or payload decision is introduced by this feature.

## Phase 0: Outline & Research

Research completed against the current repository:

- Existing centralized logging already provides the required session store, filtering, ordering, retention, and QML presentation.
- `RuntimeClient::checkRpc` is the common unary gRPC status failure path; it currently only fills the caller error string.
- Runtime event stream `Finish()` failures are converted to diagnostic envelopes but are not sent through centralized logging; runtime log stream `Finish()` status is currently ignored.
- `ComponentMapEditorManager` owns the centralized log sink and directly handles runtime diagnostic events, making it the appropriate integration boundary for records produced by the client.
- Existing protobuf `RuntimeLogRecord` already has timestamp, level, source, code, message, context, and sequence. No protobuf change is needed because transport status is available at the Editor client boundary.
- Existing `tst_RuntimeClient` has in-process gRPC service fixtures and `tst_CentralizedLoggingContract` covers the target store behavior.

The resulting decisions and alternatives are recorded in [research.md](research.md).

## Phase 1: Design & Contracts

### Design outputs

- [data-model.md](data-model.md) defines the gRPC failure record mapping and deduplication/retention rules.
- [contracts/grpc-error-logging.md](contracts/grpc-error-logging.md) documents the additive observable contract and compatibility guarantees.
- [quickstart.md](quickstart.md) defines runnable validation scenarios for unary failures, stream failures, fallback text, filtering, retention, and intentional cancellation.

### Implementation structure

```text
component_map_editor/
├── services/
│   ├── RuntimeClient.h/.cpp          # Report handled unary and stream gRPC failures
│   └── ...
├── models/
│   └── LogSessionStore.h/.cpp        # Existing generic session storage/filtering
├── componentmapeditormanager.h/.cpp  # Existing log sink and runtime event integration
└── ui/qml/panels/
    └── LogPanel.qml                  # Existing presentation; no new data path

base_log/
└── include/base_log.h                 # Existing LogRecord/log sink contract

proto/runtime/
└── event.proto                       # Existing compatible runtime log/event contract

tests/
├── tst_RuntimeClient.cpp              # Unary and stream failure integration tests
└── tst_CentralizedLoggingContract.cpp # gRPC-shaped record/store contract tests
```

**Structure Decision**: Extend the existing RuntimeClient-to-base_log-to-LogSessionStore path. Do not add a new protobuf message, storage model, panel, or domain-specific adapter.

## Post-Design Constitution Check

- **Boundaries**: PASS. Core remains responsible for runtime execution; Editor observes failures through the existing communication boundary.
- **Contracts**: PASS. No breaking protobuf or public API change is required. Existing `LogRecord` fields carry source, status code, operation context, and message.
- **Observability/reconnect**: PASS. Non-cancelled stream failures are logged once per failed attempt and reconnect behavior remains unchanged; intentional cancellation is excluded.
- **Testing**: PASS. The design includes focused unit/contract tests and end-to-end validation against an in-process gRPC server.
- **Domain neutrality**: PASS. All behavior is generic to gRPC runtime communication.

## Complexity Tracking

No constitution violations. No complexity exception is required.

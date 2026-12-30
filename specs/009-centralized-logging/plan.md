# Implementation Plan: Centralized Logging and Log Panel

**Branch**: `009-centralized-logging` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/009-centralized-logging/spec.md`

## Summary

Centralize structured logs from the Core runtime and Editor into a bounded Editor-session store, expose Core records through an additive versioned gRPC server-streaming contract, and present the combined stream in a dedicated reusable `LogPanel`. The Log tab provides newest-first display, level multi-filtering, case-insensitive keyword search over message/source/displayed context, an empty state, and a 10,000-record oldest-first retention policy. The existing Execution panel keeps execution controls/status and loses its duplicate log presentation.

## Technical Context

**Language/Version**: C++17, Qt 6.5+ / QML, Protocol Buffers and gRPC

**Primary Dependencies**: Qt Core/Quick/QuickControls2, existing `base_log`/fmt logging library, protobuf, gRPC, SQLite runtime persistence, QtTest/CTest

**Storage**: In-memory combined Editor session store capped at 10,000 records; existing SQLite runtime persistence remains for the legacy runtime query path and is not used for Core history backfill after reconnect

**Testing**: QtTest unit/QML/contract/integration tests through CMake and CTest; existing base_log test target extended for capture semantics

**Target Platform**: Qt desktop application with an independently runnable Core runtime process communicating over loopback gRPC

**Project Type**: Embeddable C++/Qt/QML library plus runtime process and `customize_example` desktop application

**Performance Goals**: Retain and interact with 10,000 combined records; opening LogPanel and changing filters should complete within 1 second under supported test conditions; ingestion must not stop at the retention limit

**Constraints**: New protobuf/C++/QML contracts are additive and backward-compatible; Core and Editor remain domain-neutral; only post-connect Core records are accepted after each connection/reconnection; retention is session-only and oldest-first without user notification; avoid recursive logging from the collector or connection error path

**Scale/Scope**: One Editor session, up to 10,000 retained combined records, two sources (Core and Editor), six canonical levels plus unknown-level fallback, one inspector Log tab

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Core/Editor boundaries — PASS**: Core emits generic structured runtime log records; Editor owns aggregation and QML presentation. No domain-specific process behavior is added.
- **III. Independent runtime and protobuf/gRPC — PASS**: Core-to-Editor logging uses the existing versioned protobuf/gRPC boundary and a server-streaming runtime event RPC over the established transport.
- **IV. Observable runtime/reconnect — PASS**: The stream starts after connection/reconnection, emits new records only, preserves already accepted Editor records, and does not replay historical Core events, matching the clarified requirement.
- **V. Compatible public contracts — PASS**: Existing query APIs remain; new messages/RPCs are additive and require protobuf, RuntimeClient, QML, and integration contract tests. Compatibility impact is documented in [contracts/runtime-log-stream.md](contracts/runtime-log-stream.md).
- **Development workflow — PASS**: Affected library boundaries, public contracts, data model, compatibility, and focused test layers are identified.

No constitution violations require complexity justification.

## Phase 0: Research

Research is complete in [research.md](research.md). It resolves the main unknowns: capture boundary, Core transport, session retention ownership, LogPanel cutover, and compatibility strategy.

## Phase 1: Design and Contracts

- [data-model.md](data-model.md) defines normalized records, filters, session store, and reconnect lifecycle.
- [contracts/runtime-log-stream.md](contracts/runtime-log-stream.md) defines the additive runtime stream and QML boundary behavior.
- [quickstart.md](quickstart.md) defines focused and end-to-end validation scenarios.

### Planned implementation areas

- `base_log/include/base_log.h`, `base_log/src/base_log.cpp`, and `base_log/CMakeLists.txt`: structured record type, sink/subscriber API, timestamp/level normalization, and thread-safe dispatch integration while preserving console output.
- `proto/runtime/event.proto` or the versioned runtime event contract: additive log subscription messages and server-streaming RPC; `proto/runtime/CMakeLists.txt` generation list.
- `component_map_runtime/include/component_map_runtime/RuntimeGrpcServer.h`, `component_map_runtime/src/RuntimeGrpcServer.cpp`, and runtime logging producers/persistence integration: publish new Core records to active subscribers without historical replay.
- `component_map_editor/services/RuntimeClient.h/.cpp`: subscription lifecycle, connection/reconnection handling, and normalized Core record delivery.
- New Editor log store/model files and `component_map_editor/componentmapeditormanager.h/.cpp`: combine local and Core records, enforce 10,000 retention, expose QML updates, and isolate collector errors from recursive capture.
- `component_map_editor/ui/qml/panels/LogPanel.qml`, `ExecutionPanel.qml`, `component_map_editor/CMakeLists.txt`, and `customize_example/qml/Main.qml`: dedicated panel/tab, filtering, empty state, newest-first rendering, and Execution panel cutover.
- `tests/`, `base_log/tests/`, and test CMake registration: unit, protobuf/client, QML contract, reconnect, retention, and integration coverage.

## Post-Design Constitution Re-check

- **I. Core/Editor boundaries — PASS**: The design separates Core publication from Editor collection/presentation and keeps the shared record generic.
- **III. Independent runtime and protobuf/gRPC — PASS**: The stream is additive to the unified runtime contract and preserves the existing loopback transport.
- **IV. Observable runtime/reconnect — PASS**: New stream epochs begin after successful connection; no historical Core replay is requested; accepted records survive disconnect.
- **V. Compatible public contracts — PASS**: Existing `ListRuntimeLogs` remains, new contract compatibility and migration behavior are documented, and test artifacts cover the boundary.
- **Testing and quality gates — PASS**: Quickstart scenarios map to unit, QML, contract, and integration validation, including the 10,000-record and reconnect requirements.

## Project Structure

### Documentation (this feature)

```text
specs/009-centralized-logging/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── runtime-log-stream.md
└── tasks.md              # created by /speckit-tasks
```

### Source Code (repository root)

```text
base_log/
├── include/base_log.h
├── src/base_log.cpp
└── tests/test.cpp

proto/runtime/
├── event.proto
├── query.proto
└── CMakeLists.txt

component_map_runtime/
├── include/component_map_runtime/RuntimeGrpcServer.h
├── include/component_map_runtime/RuntimePersistence.h
├── src/RuntimeGrpcServer.cpp
├── src/RuntimePersistence.cpp
└── src/RuntimeCore.cpp

component_map_editor/
├── componentmapeditormanager.h/.cpp
├── services/RuntimeClient.h/.cpp
├── models/                 # centralized session model if model-based implementation is selected
├── ui/qml/ExecutionPanel.qml
├── ui/qml/panels/LogPanel.qml
└── CMakeLists.txt

customize_example/qml/Main.qml

tests/
├── CMakeLists.txt
├── tst_RuntimeClient.cpp
├── tst_RuntimeProcessPhase5.cpp
├── tst_EditorQmlModuleContract.cpp
└── tst_Phase6CutoverReadiness.cpp
```

**Structure Decision**: Extend the existing base logging library and runtime/editor library boundaries; add the public runtime contract in `proto/runtime`, a reusable Editor-side session model/manager surface, and a reusable QML `LogPanel`. The example owns the inspector tab arrangement. Tests remain in the existing base_log and top-level QtTest targets.

## Complexity Tracking

No constitution violations. No complexity exception is required.

# Implementation Plan: Replace Editor Polling with Runtime Event Streaming

**Branch**: `011-editor-event-streaming` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from [spec.md](spec.md)

## Summary

Replace runtime observation polling in the Editor with one unified, versioned server-streaming subscription per Editor–Core runtime connection. Core will send a snapshot first and then ordered typed events for runtime status, component status, execution events, logs, and rejections. RuntimeClient will own the cancellable stream reader; ComponentMapEditorManager will apply snapshots/events to one shared observable model and expose Qt signals to all runtime-aware QML panels. Request/response RPCs remain for commands and explicit Refresh. Unrelated UI-only timers are out of scope.

## Technical Context

**Language/Version**: C++17 with Qt 6/QML

**Primary Dependencies**: gRPC C++ synchronous server-streaming, Protocol Buffers, Qt QObject/signals, existing RuntimeClient, ComponentMapEditorManager, RuntimeGrpcServer, RuntimeService and query/control contracts

**Storage**: Existing runtime persistence and bounded runtime histories; no new persistent storage required

**Testing**: Qt Test/CTest, protobuf/gRPC contract tests, RuntimeClient integration tests, RuntimeGrpcServer tests, QML module contract tests, customize-example integration tests

**Target Platform**: Desktop Qt 6 Editor and separate Core runtime communicating over loopback TCP gRPC

**Project Type**: Embeddable Qt C++/QML Editor and Core runtime libraries

**Performance Goals**: At least 95% of events visible in the Editor within 500 ms under the agreed normal event rate; zero periodic observation polling during a 10-minute idle period; one stream for five or more runtime-aware panels

**Constraints**: One unified stream per runtime connection; snapshot must precede live events; bounded buffering and reconnect backoff; no unbounded memory growth; commands remain request/response; protobuf compatibility must be preserved within supported versions; Core remains authoritative

**Scale/Scope**: All Editor runtime-observation loops: manager runtime polling, ExecutionPanel polling, and panel refreshes currently used to keep real-time status/history/rejections/component status current. Local UI timers, animation, debounce, deferred rendering, and file watching are excluded.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Explicit Core/Editor boundary**: PASS. Core publishes authoritative runtime observations; Editor owns presentation models and routing only. QML consumes shared signals/models and does not execute domain processes.
- **Independent runtime and communication**: PASS. The design uses versioned protobuf/gRPC server streaming over loopback and supports separate-process Core operation.
- **Observable runtime and reconnect**: PASS. The design requires snapshot-first initial/reconnect synchronization, stream lifecycle state, ordered events, and actionable diagnostics.
- **Runtime-authoritative validation**: PASS. Deploy/start/stop and other commands remain existing request/response operations; streaming does not bypass Core validation.
- **Compatible public contracts**: PASS with documented additive contract change. The new stream is versioned and additive; existing command/query operations remain available. Contract and integration tests are required.
- **Generic/domain-neutral implementation**: PASS. Event envelope and shared runtime model are generic; domain handlers remain application-owned.
- **Quality gates**: PASS. Protobuf compatibility, stream lifecycle, reconnect, event ordering, QML model routing, and customize-example tests are included in design artifacts.

No constitution violations require justification.

## Project Structure

### Documentation (this feature)

```text
specs/011-editor-event-streaming/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── unified-runtime-events.md
└── tasks.md              # Created by /speckit-tasks
```

### Source Code (repository root)

```text
proto/runtime/
├── event.proto                 # Add unified subscription/envelope messages
├── control.proto               # Preserve command/status RPCs
└── query.proto                 # Preserve explicit query/snapshot compatibility

component_map_runtime/
├── include/component_map_runtime/RuntimeGrpcServer.h
└── src/RuntimeGrpcServer.cpp  # Publish snapshots/events and serve one stream

component_map_editor/
├── componentmapeditormanager.h
├── componentmapeditormanager.cpp  # Shared observable model and stream lifecycle
├── services/RuntimeClient.h
├── services/RuntimeClient.cpp      # Cancellable reader and event callbacks
└── ui/qml/
    ├── ExecutionPanel.qml
    └── panels/                       # Consume manager signals/model; no polling

tests/
├── tst_RuntimeClient.cpp
├── tst_RuntimeProcessPhase5.cpp
├── tst_EditorQmlModuleContract.cpp
├── tst_CustomizeExampleAuthoring.cpp
└── CMakeLists.txt
```

**Structure Decision**: Extend the existing runtime event protobuf and gRPC service, centralize stream ownership in RuntimeClient/ComponentMapEditorManager, and remove only runtime observation loops from QML/manager. Reuse current command/query contracts and test targets; do not create per-panel streams or a new transport.

## Phase 0: Research Summary

Research is complete in [research.md](research.md). Decisions are:

1. One unified stream carries all observation types.
2. Core sends a full snapshot first, then ordered live events with a monotonic sequence.
3. Commands and explicit Refresh remain request/response.
4. RuntimeClient owns one cancellable reader; EditorManager applies updates on the Qt thread.
5. Buffers and reconnect backoff are bounded.
6. Only runtime observation timers are removed; unrelated local timers remain.

## Phase 1: Design Summary

- [data-model.md](data-model.md) defines stream envelope, snapshot, shared Editor model, lifecycle states, ordering, deduplication, and bounded buffering.
- [contracts/unified-runtime-events.md](contracts/unified-runtime-events.md) defines the additive protobuf/gRPC behavior, snapshot-first ordering, event types, cancellation, and compatibility rules.
- [quickstart.md](quickstart.md) defines build, focused tests, and end-to-end validation scenarios.

### Planned implementation slices

1. Add versioned unified event envelope, snapshot, subscription request, and server-streaming RPC to `proto/runtime/event.proto`.
2. Add Core-side snapshot construction, event publication, bounded subscriber queues, sequence assignment, and stream lifecycle handling.
3. Add RuntimeClient unified stream reader with cancellation, callback delivery, negotiated version, bounded reconnect behavior, and legacy log subscription retirement/adaptation.
4. Add shared EditorManager runtime model/signals for snapshot and typed events; remove the manager QTimer used for polling.
5. Update ExecutionPanel and runtime-aware QML panels to consume shared model updates; retain explicit Refresh only.
6. Add contract, integration, reconnect, ordering, deduplication, malformed-event, cancellation, and no-polling tests.

## Post-Design Constitution Check

- **Core/Editor boundary**: PASS — Core emits generic observations; Editor presents them through shared models/signals.
- **Graph integrity and schema-driven editing**: PASS — no graph mutation or schema editing behavior changes.
- **gRPC/protobuf communication**: PASS — additive versioned server-streaming contract; request/response commands remain unchanged.
- **Observable runtime/reconnect**: PASS — snapshot-first reconnect and ordered event application are explicit.
- **Public compatibility**: PASS — contract compatibility is documented; existing APIs remain available unless a deprecation is separately approved.
- **Testing**: PASS — contract, runtime integration, QML, reconnect, and example tests are planned.

No unresolved design clarification blocks implementation.

## Complexity Tracking

No constitution violations.

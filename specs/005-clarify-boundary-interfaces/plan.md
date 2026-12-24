# Implementation Plan: Clarify Editor-Core-Example Interfaces

**Branch**: `005-clarify-boundary-interfaces` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from [specs/005-clarify-boundary-interfaces/spec.md](spec.md)

## Summary

Create a canonical, discoverable interface reference for the Editor library, independent Core runtime, and `customize_example`. The design documents existing public C++/QML and protobuf boundaries, Core-authoritative validation, connection-time contract rejection, reconnect snapshot behavior, and the Core-dependent example path. It adds contract-oriented documentation and focused validation guidance without introducing a parallel integration gateway or settling constitutionally open architecture decisions.

## Technical Context

**Language/Version**: C++17, Qt 6.5+, QML; Markdown documentation; protobuf 3 / gRPC contracts

**Primary Dependencies**: Qt 6 Core/Quick/QuickControls2, CMake 3.21+, Protobuf, gRPC, SQLite3; existing project libraries and test fixtures

**Storage**: Existing runtime persistence and package/catalog mechanisms; no new storage introduced by this feature

**Testing**: CMake/CTest, Qt Test contract tests, protobuf compatibility tests, focused integration/manual example validation

**Target Platform**: Embeddable Qt 6 desktop applications on the project’s supported platforms; Core may run in a separate local process

**Project Type**: Embeddable C++/QML library with an independent runtime process and integration example

**Performance Goals**: Documentation and contract lookup must let a new integrator identify owner, inputs, outputs, and failure behavior for each primary workflow in under 10 minutes; no new runtime performance target is introduced

**Constraints**: Preserve Editor/Core separation; QML must use published mutation APIs; Core is authoritative for execution validation; initial transport remains loopback Local TCP gRPC without authentication; current supported versions only; incompatible versions reject connection with actionable diagnostics; `customize_example` requires Core for its primary runtime demonstration

**Scale/Scope**: One canonical project documentation entry point, three contract references, one data model, one quickstart, and focused documentation/contract/integration updates across existing Editor, Core, protobuf, and example surfaces

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Explicit Core Runtime and Editor Boundaries**: PASS. The plan documents separate Editor authoring and Core execution responsibilities; it does not move execution into Editor.
- **II. Graph Integrity and Schema-Driven Editing**: PASS. The plan preserves controller/facade mutation, schema-driven properties, diagnostics, and Graph Component interface constraints.
- **III. Independent Runtime and Protobuf/gRPC Communication**: PASS. The plan references the unified runtime boundary through existing versioned protobuf/gRPC services and does not add an alternate transport.
- **IV. Observable Runtime and Reconnect**: PASS. Contracts cover lifecycle/status, diagnostics, catalog/observations, full reconnect snapshot, Core-authoritative validation, and failed resolution behavior.
- **V. Compatible Public Contracts and Integration**: PASS. The plan documents C++, QML, protobuf, catalog/package contracts, compatibility impact, contract tests, and the buildable `customize_example` path.
- **Product and technical constraints**: PASS. The project remains an embeddable Qt 6/C++/QML library independent of Qt Widgets; open architecture topics remain explicitly open.
- **Quality gates**: PASS. The quickstart identifies focused unit, contract, integration, build, disconnected-state, reconnect, and version-mismatch validation.

No constitution violations require complexity tracking.

## Phase 0: Research Summary

Research is recorded in [research.md](research.md). Key decisions:

1. Use a dedicated canonical documentation entry point linked from the root README.
2. Document existing `ComponentMapEditorFacade`, `ComponentMapEditorManager`, QML module, and runtime protobuf services rather than adding a parallel gateway.
3. Fail closed on connection-version mismatch and keep Core authoritative for execution acceptance.
4. Make the connected Core path the example’s primary runtime demonstration while showing a clear disconnected state.
5. Preserve constitutionally unresolved architecture decisions as open topics.

## Phase 1: Design Artifacts

- [data-model.md](data-model.md): Editor contract, Core contract, integration application, example role, runtime state transitions, and open decisions.
- [contracts/editor-contract.md](contracts/editor-contract.md): application-facing Editor C++/QML contract and failure rules.
- [contracts/core-runtime-contract.md](contracts/core-runtime-contract.md): current runtime protobuf service boundary, observable state, and validation/version behavior.
- [contracts/example-integration-contract.md](contracts/example-integration-contract.md): example startup, customization, connected/disconnected behavior, and evidence.
- [quickstart.md](quickstart.md): build, test, connected/disconnected runtime, reconnect, and mismatch validation scenarios.

## Project Structure

### Documentation (this feature)

```text
specs/005-clarify-boundary-interfaces/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
└── contracts/
    ├── editor-contract.md
    ├── core-runtime-contract.md
    └── example-integration-contract.md
```

### Source Code and Existing Contract Surface

```text
component_map_editor/
├── EditorFacade.h/.cpp
├── componentmapeditormanager.h/.cpp
├── models/                  # Graph and domain models
├── services/                # Controller, validation, export, RuntimeClient
├── ui/qml/                  # Published QML modules
└── extensions/contracts/    # Provider and extension contracts

component_map_runtime/
├── include/
└── src/

proto/
├── *.proto
└── runtime/
    ├── control.proto
    ├── query.proto
    └── event.proto

customize_example/
├── main.cpp
├── qml/
└── src/extensions/

tests/
├── tst_EditorFacadeContract.cpp
├── tst_CustomizeExampleAuthoring.cpp
└── other contract/integration tests
```

**Structure Decision**: Keep implementation in the existing Editor, Core runtime, protobuf, example, and tests directories. Add the canonical design/contract artifacts under this feature directory; implementation tasks may later add a project-level documentation page and root README link as specified by FR-001.

## Post-Design Constitution Check

- Editor remains the authoring/presentation boundary and Core remains the execution/validation authority.
- Runtime communication remains versioned protobuf/gRPC with control, query, and event responsibilities separated.
- Reconnect, diagnostics, catalog/package resolution, and compatibility behavior are described without inventing unresolved architecture decisions.
- `customize_example` remains a buildable integration demonstration and is explicitly Core-dependent for the primary runtime flow.
- All affected contracts and validation evidence are identified for `/speckit-tasks`.

**Result: PASS.**

## Complexity Tracking

No violations. No additional architectural layer is introduced.

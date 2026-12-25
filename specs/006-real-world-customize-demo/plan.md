# Implementation Plan: Real-World Customize Example Demonstration

**Branch**: `006-real-world-customize-demo` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/006-real-world-customize-demo/spec.md`

## Summary

Extend the existing `customize_example` to demonstrate a deterministic included-record pipeline (ingest, transform, validate, export) using the public Editor facade, schema-driven editing, graph persistence, and a running Core for authoritative runtime validation, deployment, and observation. The feature also requires portable versioned Graph Component export/import and catalog publication. Research found no existing package contract/service for those capabilities; ordinary graph JSON persistence, component descriptors, and nested deployment graphs do not fulfill them. Planning and implementation must add the missing public package boundary and corresponding tests, or obtain an explicitly approved specification scope change before claiming completion.

## Technical Context

**Language/Version**: C++17; Qt 6.5+ with Qt Quick/QML

**Primary Dependencies**: Qt6 Core/Quick/QuickControls2, SQLite3, gRPC, Protobuf; existing project editor/runtime modules

**Storage**: Existing graph JSON file persistence; runtime SQLite persistence; Graph Component package-store format/storage is not implemented or selected and remains an explicit design decision

**Testing**: Qt Test targets registered with CTest; facade/authoring, QML, persistence, protobuf/compatibility, runtime client/catalog/deployment/nested-graph, and integration checks

**Target Platform**: Qt 6 desktop application and independently operable Core runtime; initial runtime transport is loopback Local TCP

**Project Type**: Embeddable Qt/C++/QML editor library, Core runtime, and integration example

**Performance Goals**: No new throughput/latency target is established by this demo specification; pipeline uses a small deterministic included record set suitable for repeatable manual and automated checks

**Constraints**: Preserve Editor/Core ownership, public mutation path, schema-based configuration, advisory-vs-authoritative validation distinction, loopback runtime boundary, immutable versioned package requirements, and all constitutionally open decisions. Do not claim package features based on graph JSON or descriptor catalog. Core is required for full runtime demonstration.

**Scale/Scope**: One `customize_example` pipeline, included sample records, representative positive/negative authoring and runtime paths, and reusable-component package integration; no external data source or production-scale throughput target

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Explicit Core Runtime and Editor Boundaries — PASS**: Authoring remains in Editor; Core owns runtime validation/deployment/execution. QML uses public facade/controller APIs.
- **II. Graph Integrity and Schema-Driven Editing — PASS WITH REQUIRED WORK**: Plan preserves schema-based editing and graph invariants. Package requirements include snapshot immutability, stable public interfaces, compatible explicit mappings, and cycle rejection. Existing package implementation is absent and must be planned as new public capability.
- **III. Independent Runtime and Protobuf/gRPC Communication — PASS**: Runtime checks use existing versioned protobuf/gRPC boundary and loopback model; no silent transport change is proposed.
- **IV. Observable Runtime and Reconnect — PASS WITH REQUIRED WORK**: Connected/disconnected status and authoritative Core decisions are demonstrated. Package resolution, version pinning, latest notification, and nested diagnostics require implementation/evidence where not already supported; no claim of current support.
- **V. Compatible Public Contracts and Integration — PASS WITH REQUIRED WORK**: Existing example remains the integration surface. Portable package import/export and validated catalog publication require a new public package contract, validation, and tests; graph JSON is not an acceptable substitute.
- **Development quality gates — PASS WITH REQUIRED WORK**: Plan includes focused authoring, QML, persistence, package, runtime, and integration coverage. Exact current Core startup invocation must be verified and documented before claiming a complete quickstart.

**Gate result**: PASS to research/design. The identified implementation gaps are not grounds to weaken the specification; they are required work. No constitutional divergence is proposed. Open decisions remain open.

## Research Summary

See [research.md](research.md). Key findings:

- Reuse the existing `customize_example` public integration and editor/runtime contracts.
- Use included deterministic records and Core-owned execution.
- Keep graph JSON persistence distinct from portable Graph Component packages.
- Existing catalog descriptors and nested graph compilation do not implement portable package export/import/publication.
- Runtime startup is not documented as a concrete supported quickstart command; verify before documenting it.
- Preserve architecture decisions explicitly marked open by the constitution.

## Phase 1 Design

- [Data model](data-model.md) defines workflow, record, package, catalog, diagnostic, and deployment concepts and validation rules.
- [Example integration contract](contracts/example-integration-contract.md) records current reusable surfaces and requirements for the missing package contract.
- [Quickstart](quickstart.md) defines build, automated, connected runtime, disconnected, and future package validation paths without presenting unavailable support as complete.
- Public package format/store choices remain open; downstream planning must resolve only what is necessary and in accordance with constitution governance.

## Project Structure

### Documentation (this feature)

```text
specs/006-real-world-customize-demo/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── example-integration-contract.md
└── tasks.md                         # created by /speckit-tasks
```

### Source Code (repository root)

```text
customize_example/
├── main.cpp                         # public facade/manager setup
├── qml/Main.qml                     # example interaction and runtime presentation
├── src/extensions/providers/        # example type/policy/schema/validation providers
├── src/extensions/factory_pack/     # existing factory providers/executors
└── docs/                            # workflow and usage documentation

component_map_editor/
├── EditorFacade.h/.cpp              # public authoring facade
├── componentmapeditormanager.h/.cpp # runtime/catalog integration facade
├── services/                        # controller, validation, persistence, runtime client
└── ui/qml/                          # public editor modules and panels

component_map_runtime/
├── include/component_map_runtime/   # catalog, deployment, runtime public interfaces
└── src/                             # Core implementation

proto/
├── *.proto                          # graph/component/deployment contracts
└── runtime/*.proto                  # Core control/query/event contracts

tests/
├── tst_CustomizeExampleAuthoring.cpp
├── tst_EditorFacadeContract.cpp
├── tst_EditorQmlModuleContract.cpp
├── tst_RuntimeClient.cpp
├── tst_RuntimeNestedGraphPhase6.cpp
└── ...                              # focused CTest contracts and integrations
```

**Structure Decision**: Keep feature work in the existing `customize_example`, editor/runtime/proto modules only where a demonstrated public capability is missing, and `tests/`. Feature artifacts live under `specs/006-real-world-customize-demo/`. No second application or private example-only runtime gateway is introduced.

## Complexity Tracking

No constitution violations are proposed. The Graph Component package surface is a material new capability required by the spec, not an exception to the constitution. Its physical encoding and package-store technology remain unselected at this stage.

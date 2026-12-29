# Implementation Plan: Closed-Loop Order Fulfillment Workflow Example

**Branch**: `007-closed-loop-workflow` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/007-closed-loop-workflow/spec.md`

## Summary

Extend `customize_example` with a deterministic order-fulfillment workflow that runs in Core, is authored through the existing Editor facade/controller, and visibly models two bounded recovery loops: inventory exception → inventory recovery → inventory check, and delivery exception → delivery retry → shipment. Add a versioned order payload, runtime handlers/state transitions, provider-backed stage descriptors and schemas, deterministic fixtures, QML demonstration controls/summary, persistence and invalid-loop validation, and focused editor/runtime integration tests. Preserve the existing runtime transport and editor public contracts.

## Technical Context

**Language/Version**: C++17, Qt 6.5+ / QML, Protocol Buffers 3; repository root and example already use these conventions.

**Primary Dependencies**: Existing `component_map_editor` facade/controller/schema/provider APIs; `component_map_runtime` `RuntimeHandlerRegistry`, `RuntimeHandler`, `DeploymentManager`, `RuntimeCore`, persistence and gRPC service; Protobuf/gRPC; Qt Test/CTest; SQLite-backed runtime persistence where existing runtime tests require it.

**Storage**: Deterministic JSON fixtures under `customize_example/src/fixtures/`; versioned order payload for runtime events; existing graph JSON persistence for authoring; existing runtime persistence for state/recovery where applicable. No new external service or live inventory/carrier storage.

**Testing**: Qt Test executables registered in `tests/CMakeLists.txt`, CTest, focused facade/provider tests, runtime handler/core tests, deployment/route contract tests, and QML source/contract checks following existing conventions.

**Target Platform**: Linux/desktop Qt application and independently runnable loopback Core runtime; must remain compatible with the repository's supported Qt 6 build configurations.

**Project Type**: Embeddable Qt/C++/QML library plus `customize_example` integration application and independently runnable Core runtime.

**Performance Goals**: Deterministic fixture batches complete within existing test timeouts; no external-service latency; the example must not introduce unbounded retry or execution loops.

**Constraints**: Offline and repeatable; no credentials or live carrier/inventory dependencies; Editor does not execute orders; Core is authoritative for runtime validation/execution; stable order identity and duplicate protection; finite delivery retry limit; invalid exception loops rejected before execution; existing public transport/editor contracts remain compatible.

**Scale/Scope**: Example-scale deterministic batches and a small fixed set of order stages/fixtures. This feature does not add a production warehouse/carrier integration, portable Graph Component package behavior, catalog publication, or a new general-purpose retry platform.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Editor/Core boundary — PASS**: authoring and QML controls use existing facade/controller/manager; order execution and state transitions remain Core-owned runtime handlers.
- **II. Graph integrity/schema editing — PASS**: new stages have explicit descriptors and schema-backed properties; loop connections use published graph mutation APIs; invalid/missing loops return diagnostics before execution.
- **III. Runtime transport — PASS**: reuse the existing versioned RuntimeService/gRPC contract and event path; no new transport is proposed. The order payload is a versioned feature contract carried through existing runtime events.
- **IV. Observable runtime/reconnect — PASS**: runtime results, counts, statuses, reasons, and failures remain observable through existing manager/runtime APIs; invalid graphs cannot start.
- **V. Compatible public contracts — PASS**: additions are example-facing and documented in `contracts/`; existing editor/runtime transport contracts remain unchanged; focused contract/integration tests are required.
- **Open architecture decisions — PRESERVED**: this plan does not settle discovery source, general schema versioning, catalog threading/removal, or generic duplicate output-key policy. It uses existing example registration patterns only.

## Project Structure

### Documentation (this feature)

```text
specs/007-closed-loop-workflow/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── order-fulfillment-contract.md
│   └── editor-integration-contract.md
└── tasks.md                         # created by /speckit-tasks
```

### Source Code (repository root)

```text
proto/
└── order_fulfillment.proto                       # versioned order payload contract

component_map_runtime/
├── include/component_map_runtime/
│   └── OrderFulfillmentExtension.h                # runtime extension-pack declaration
└── src/
    └── OrderFulfillmentExtension.cpp              # handlers, transitions, outputs, diagnostics

customize_example/
├── src/fixtures/
│   └── sample_orders.json                         # deterministic inventory/delivery cases
├── src/extensions/manifests/
│   ├── manifest.customize.workflow.json           # extend example capability metadata
│   └── rules.customize.workflow.json              # extend applicable example rules
├── src/extensions/providers/
│   ├── customizecomponenttypeprovider.{h,cpp}     # order stage descriptors
│   ├── customizepropertyschemaprovider.{h,cpp}    # order stage properties
│   ├── customizeconnectionpolicyprovider.{h,cpp}  # compatible forward/loop routes
│   └── validators/workflowvalidationprovider.{h,cpp} # loop diagnostics
├── qml/Main.qml                                   # load/run/summary/diagnostic walkthrough
├── docs/REAL_WORLD_ORDER_FULFILLMENT.md           # feature quickstart and boundaries
└── CMakeLists.txt                                 # fixtures/manifest/definitions wiring

tests/
├── tst_CustomizeExampleAuthoring.cpp              # stages, graph loops, schemas, persistence
├── tst_OrderFulfillmentRuntime.cpp                # handler state machine and deterministic outcomes
├── tst_RuntimeCorePhase3.cpp                      # extend only if shared runtime routing coverage is needed
├── tst_RuntimeExtensionPhase4.cpp                 # extension registration/descriptor contract
├── tst_RuntimePersistencePhase4.cpp               # interrupted/recovered state where applicable
├── tst_RuntimeRouteContractPhase5.cpp              # payload/output-key/loop route checks
└── CMakeLists.txt                                 # targets and CTest registration
```

**Structure Decision**: Extend the existing example, runtime extension, protobuf, fixture, and test locations. Reuse existing tests when the assertion is genuinely shared; add a focused order runtime test rather than overloading unrelated generic tests. Keep runtime execution source out of the example app target according to the existing CMake boundary.

## Implementation Phases

### Phase 0 — Contract and runtime design

1. Finalize the order payload schema and compatibility/version rules from [contracts/order-fulfillment-contract.md](contracts/order-fulfillment-contract.md).
2. Map each order stage to its component descriptor, input/output ports, output keys, and schema-backed properties.
3. Define deterministic fixture cases for happy path, unavailable stock, inventory recovery, first-delivery failure, successful delivery retry, repeated failure, and retry limit.
4. Define loop validation diagnostics and pre-execution acceptance behavior without changing generic transport contracts.

### Phase 1 — Core execution and authoring integration

1. Add the versioned order payload and deterministic fixture loading.
2. Add a Core runtime extension pack with handlers/state transitions, stable order identity, exception history, bounded retry, duplicate retry protection, and structured failures.
3. Register order component descriptors and schemas through the existing example extension/provider path.
4. Build the default graph through the existing facade/controller APIs, including both explicit recovery loops and output-key selections.
5. Add QML controls/summary/diagnostic presentation that distinguishes editor advisory validation from Core execution results.
6. Wire fixture/manifests/compile definitions and runtime registration into the existing CMake targets without moving execution semantics into the editor app.

### Phase 2 — Verification and documentation

1. Add focused authoring, persistence, runtime handler, route, extension registration, and recovery tests.
2. Add invalid-loop pre-execution checks and verify no execution success is reported for an invalid graph.
3. Run the quickstart against the configured Qt build and record any environment-specific limitations.
4. Update the order-specific documentation and preserve the existing sample-record documentation/behavior.

## Re-evaluation After Phase 1 Design

- **Boundary**: remains compliant; QML authors and observes, Core executes.
- **Contracts**: the order payload and example component descriptors are new documented contracts; existing RuntimeService/editor contracts remain unchanged and require compatibility regression tests.
- **Graph integrity**: both exception loops are explicit, typed, persisted, and validated before execution.
- **Observability**: order status, outcome counts, exception reasons, retry count/history, and runtime failures are exposed through existing observation paths or a narrowly scoped example-facing summary contract.
- **Scope**: no live integrations, package publication, catalog redesign, or generic retry framework is introduced.

## Complexity Tracking

No constitution violations identified; no complexity exception is required.

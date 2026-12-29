# Implementation Plan: Closed-Loop Order Fulfillment Workflow Example

**Branch**: `007-closed-loop-workflow` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/007-closed-loop-workflow/spec.md`

## Summary

Complete the existing `customize_example` order-fulfillment integration: its example-owned runtime extension already provides the versioned payload, handlers, stage registration, and deterministic fixture foundation, while the Editor-facing providers and QML walkthrough need to be completed and hardened. Preserve the two bounded recovery loops—inventory exception → inventory recovery → inventory check, and delivery exception → delivery retry → shipment—along with explicit resubmission, duplicate protection, persistence, and invalid-loop validation. Keep all order-specific behavior in `customize_example`; preserve the generic runtime transport and editor public contracts.

## Technical Context

**Language/Version**: C++17, Qt 6.5+ / QML, Protocol Buffers 3; repository root and example already use these conventions.

**Primary Dependencies**: Existing `component_map_editor` facade/controller/schema/provider APIs; example-owned runtime extension under `customize_example/runtime`; `component_map_runtime` generic `RuntimeHandlerRegistry`/`RuntimeHandler`/`DeploymentManager`; Protobuf/gRPC; Qt Test/CTest; SQLite-backed runtime persistence where existing runtime tests require it.

**Storage**: Deterministic JSON fixtures under `customize_example/src/fixtures/`; existing versioned order payload in `proto/order_fulfillment.proto`; existing graph JSON persistence for authoring; existing runtime persistence for state/recovery where applicable. No new external service or live inventory/carrier storage.

**Testing**: Existing Qt Test executables registered in `tests/CMakeLists.txt`, CTest, focused facade/provider tests, `tst_OrderFulfillmentRuntime`, deployment/route contract tests, and QML source/contract checks following existing conventions.

**Target Platform**: Linux/desktop Qt application and independently runnable loopback Core runtime; compatible with the repository's supported Qt 6 build configurations.

**Project Type**: Embeddable Qt/C++/QML library plus `customize_example` integration application and independently runnable example-owned runtime extension executable.

**Performance Goals**: Deterministic fixture batches complete within existing test timeouts; no external-service latency; no unbounded retry or execution loops.

**Constraints**: Offline and repeatable; no credentials or live carrier/inventory dependencies; Editor does not execute orders; Core is authoritative for runtime validation/execution; stable order identity and duplicate protection; finite delivery retry limit of two total attempts; invalid exception loops rejected before execution; existing public transport/editor contracts remain compatible.

**Scale/Scope**: Example-scale deterministic batches and a small fixed set of order stages/fixtures. This feature does not add a production warehouse/carrier integration, portable Graph Component package behavior, catalog publication, or a new general-purpose retry platform.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Editor/Core boundary — PASS**: authoring and QML controls use existing facade/controller/manager; order execution and state transitions remain in the example-owned runtime extension, invoked through generic Core contracts.
- **II. Graph integrity/schema editing — PASS**: existing order stages use explicit descriptors and schema-backed properties; loop connections use published graph mutation APIs; invalid/missing loops return diagnostics before execution.
- **III. Runtime transport — PASS**: reuse the existing versioned RuntimeService/gRPC contract and event path; no new transport is proposed. The existing versioned order payload remains an example-facing feature contract carried through existing runtime events.
- **IV. Observable runtime/reconnect — PASS**: runtime results, counts, statuses, reasons, and failures remain observable through existing manager/runtime APIs; invalid graphs cannot start.
- **V. Compatible public contracts — PASS**: additions and hardening are example-facing and documented in `contracts/`; existing editor/runtime transport contracts remain unchanged; focused contract/integration tests are required.
- **Open architecture decisions — PRESERVED**: this plan does not settle discovery source, general schema versioning, catalog threading/removal, or generic duplicate output-key policy. It uses existing local provider and runtime registration patterns only for this example.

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
└── order_fulfillment.proto                       # existing versioned order payload contract

customize_example/
├── runtime/extensions/include/component_map_runtime/
│   └── OrderFulfillmentExtension.h                # example-owned runtime extension declaration
├── runtime/extensions/src/
│   └── OrderFulfillmentExtension.cpp              # handlers, transitions, outputs, diagnostics
├── runtime/CMakeLists.txt                         # runtime extension executable wiring
├── src/fixtures/sample_orders.json               # deterministic inventory/delivery cases
├── src/extensions/providers/
│   ├── customizecomponenttypeprovider.{h,cpp}     # existing order stage descriptors
│   ├── customizepropertyschemaprovider.{h,cpp}    # provider aggregation
│   ├── property_schemas/orderpropertyschemaprovider.{h,cpp} # order properties
│   ├── customizeconnectionpolicyprovider.{h,cpp}  # compatible forward/loop routes
│   └── validators/workflowvalidationprovider.{h,cpp} # loop diagnostics
├── qml/Main.qml                                   # load/run/summary/diagnostic walkthrough
├── docs/REAL_WORLD_ORDER_FULFILLMENT.md           # feature quickstart and boundaries
└── CMakeLists.txt                                 # fixtures/manifest/definitions wiring

tests/
├── tst_CustomizeExampleAuthoring.cpp              # stages, graph loops, schemas, persistence
├── tst_OrderFulfillmentRuntime.cpp                # handler state machine and deterministic outcomes
├── tst_ExtensionContractRegistry.cpp              # generic registration regression only
└── CMakeLists.txt                                 # targets and CTest registration
```

**Structure Decision**: Complete the existing example-owned extension/provider/runtime locations. Reuse existing tests when assertions are genuinely shared; keep order-specific assertions in the example authoring/runtime tests. Do not move order execution into the generic `component_map_runtime` library.

## Implementation Phases

### Phase 0 — Contract and runtime design

1. Treat the existing `proto/order_fulfillment.proto` and `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp` as the baseline; document any needed compatibility-preserving additions rather than creating a parallel payload or runtime extension.
2. Map each existing order stage to its component descriptor, input/output ports, output keys, and schema-backed properties; preserve `orders`, `exceptions`, and `delivered` keys.
3. Define deterministic fixture cases for happy path, unavailable stock, inventory recovery, first-delivery failure, successful delivery retry, repeated failure, retry limit, delivered resubmission, terminal-failure resubmission, and interrupted-run explicit resubmission.
4. Define loop validation diagnostics and pre-execution acceptance behavior at the example validation/runtime boundary without changing generic transport contracts.

### Phase 1 — Example runtime and authoring integration

1. Complete or harden the existing example-owned runtime extension with stable order identity, all-or-nothing reservation, exception history, bounded two-attempt delivery behavior, duplicate active-retry protection, explicit resubmission after interruption, and terminal-state rejection.
2. Complete order stage descriptors and defaults in `customizecomponenttypeprovider` and order property schemas in `property_schemas/orderpropertyschemaprovider` through the existing extension-pack registration path.
3. Add order-specific connection compatibility and `ORDER_LOOP_INVALID` checks in the existing example connection-policy/validation providers; keep generic Editor validation domain-neutral.
4. Build the default graph through existing `EditorFacade`/`GraphEditorController` APIs, including both explicit recovery loops and output-key selections; preserve save/reopen behavior.
5. Add QML controls, summary, and diagnostics that distinguish editor advisory validation from authoritative Core execution results and require explicit resubmission for pending orders.
6. Wire only example-owned sources, fixtures, manifests, and compile definitions into the existing CMake targets; keep runtime execution out of the example app target.

### Phase 2 — Verification and documentation

1. Extend `tst_CustomizeExampleAuthoring` for stage discovery, schemas, loop connections, output-key selection, persistence, invalid-loop diagnostics, and delivered/terminal resubmission behavior.
2. Extend `tst_OrderFulfillmentRuntime` for successful fulfillment, all-or-nothing inventory exceptions/recovery, delivery exception/retry, retry limit, duplicate retry, stable identity, explicit interrupted-run resubmission, delivered idempotency, and terminal closure.
3. Preserve generic registration/transport regression coverage in existing tests; do not add order-specific behavior to generic registry tests unless verifying generic coexistence.
4. Run the quickstart against the configured Qt build and record any environment-specific limitations.
5. Update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and preserve existing sample-record documentation/behavior.

## Re-evaluation After Phase 1 Design

- **Boundary**: remains compliant; QML authors and observes, the example-owned runtime extension executes through generic Core APIs.
- **Contracts**: the existing order payload and example component descriptors are documented feature contracts; existing RuntimeService/editor facade/controller contracts remain unchanged and require compatibility regression tests.
- **Graph integrity**: both exception loops are explicit, typed, persisted, and validated before execution.
- **Observability**: order status, outcome counts, exception reasons, retry count/history, and runtime failures are exposed through existing observation paths or a narrowly scoped example-facing summary contract.
- **Scope**: no live integrations, package publication, catalog redesign, generic retry framework, or migration of domain logic into Core/Editor is introduced.

## Complexity Tracking

No constitution violations identified; no complexity exception is required.

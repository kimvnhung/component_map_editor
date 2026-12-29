---

description: "Executable task list for the closed-loop order fulfillment workflow example"
---

# Tasks: Closed-Loop Order Fulfillment Workflow Example

**Input**: Design documents from `/specs/007-closed-loop-workflow/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md)

**Tests**: Test tasks are included because FR-019 explicitly requires automated checks for fulfillment, recovery, retry, persistence, and invalid-loop behavior.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested as an independently valuable increment.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel when it touches a different file and has no dependency on an incomplete task.
- **[Story]**: Maps the task to a user story from [spec.md](spec.md).
- Every task includes the concrete file path it changes or verifies.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Prepare build inputs, fixtures, and registration points without changing existing public transport contracts.

- [X] T001 Add the versioned order payload protobuf source path and generated-source integration to `proto/order_fulfillment.proto` and the root `CMakeLists.txt`, preserving existing protobuf generation conventions.
- [X] T002 [P] Add deterministic order fixture cases for available inventory, unavailable inventory, inventory recovery, failed delivery, successful delivery retry, repeated delivery failure, and retry-limit behavior in `customize_example/src/fixtures/sample_orders.json`.
- [X] T003 [P] Add the order runtime extension header/source entries to `component_map_runtime/CMakeLists.txt` using the existing runtime library source layout.
- [X] T004 [P] Add order fixture compile definitions or copied-runtime paths to `customize_example/CMakeLists.txt` and `tests/CMakeLists.txt` without moving execution providers into the editor application target.
- [ ] T005 [P] Add the order component identifiers, manifest capability entries, and version metadata to `customize_example/src/extensions/providers/customizecomponenttypeprovider.h`, `customize_example/src/extensions/manifests/manifest.customize.workflow.json`, and `customize_example/src/extensions/manifests/rules.customize.workflow.json`.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Establish the shared order contract, state model, runtime registration, and validation primitives required by every user story.

**⚠️ CRITICAL**: No user story implementation can begin until this phase is complete.

- [X] T006 Define the versioned order payload messages, enum values, item lines, destination, retry fields, current status, exception reason, and transition history in `proto/order_fulfillment.proto`; enforce the data-model constraints that `order_id` is stable and non-empty, `items` contains at least one item, and every item has a product identity and positive quantity.
- [ ] T007 [P] Document the order payload compatibility/version behavior and diagnostic codes `ORDER_PAYLOAD_INVALID`, `ORDER_INVALID`, `ORDER_INVENTORY_UNAVAILABLE`, `ORDER_DELIVERY_FAILED`, `ORDER_DUPLICATE_RETRY`, `ORDER_RETRY_LIMIT_REACHED`, and `ORDER_LOOP_INVALID` in `specs/007-closed-loop-workflow/contracts/order-fulfillment-contract.md`.
- [ ] T008 Implement shared order payload encode/decode helpers and validation of schema version, stable identity, destination, non-empty item list, positive quantities, and valid status transitions in `component_map_runtime/src/OrderFulfillmentPayload.cpp` and `component_map_runtime/include/component_map_runtime/OrderFulfillmentPayload.h`.
- [X] T009 Implement the runtime extension-pack declaration and registration metadata for order handlers in `component_map_runtime/include/component_map_runtime/OrderFulfillmentExtension.h` and `component_map_runtime/src/OrderFulfillmentExtension.cpp`, using `RuntimeExtensionPack`, `RuntimeComponentDefinition`, `RuntimeHandlerRegistry`, declared output keys, and the existing `cme.pipeline.v1.RecordBatch` registration pattern as reference.
- [ ] T010 Implement shared order state-transition and duplicate-active-retry guards in `component_map_runtime/src/OrderFulfillmentState.cpp` and `component_map_runtime/include/component_map_runtime/OrderFulfillmentState.h`, including the invariant that an order already in `delivered` cannot emit another delivered outcome.
- [X] T011 Implement provider descriptors and schema registration for all order stages in `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp` and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`, exposing only schema-backed supported properties.
- [ ] T012 Implement connection compatibility and pre-execution loop diagnostics in `customize_example/src/extensions/providers/customizeconnectionpolicyprovider.cpp` and `customize_example/src/extensions/providers/validators/workflowvalidationprovider.cpp`; missing or incompatible inventory and delivery recovery connections must report `ORDER_LOOP_INVALID` and prevent a closed-loop workflow claim.
- [ ] T013 [P] Add foundational contract and validation tests for payload version rejection, required fields, item quantity rules, valid state transitions, duplicate retry guard, delivered idempotency, component descriptors, and invalid loop diagnostics in `tests/tst_OrderFulfillmentContract.cpp` and `tests/tst_CustomizeExampleAuthoring.cpp`.

**Checkpoint**: The order payload, shared state rules, stage descriptors, schema properties, runtime registration, and invalid-loop diagnostics are available for story-specific implementation.

---

## Phase 3: User Story 1 - Fulfill a Customer Order (Priority: P1) 🎯 MVP

**Goal**: Process a valid deterministic order through intake, validation, inventory reservation, packing, shipment, and delivery with visible order and batch outcomes.

**Independent Test**: Run the available-inventory fixture and verify the order reaches `delivered` through all forward stages, with stable identity, item reservation details, and a single delivered outcome.

### Tests for User Story 1

- [X] T014 [P] [US1] Add the happy-path fixture assertions for order intake, destination/item validation, inventory reservation, packing, shipment, delivery, stage history, and final delivered status in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [ ] T015 [P] [US1] Add mixed-batch assertions proving one available order is delivered while unrelated invalid orders receive actionable order-level failures in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [ ] T016 [P] [US1] Add authoring assertions for discovering/creating the order stages and connecting the forward path through the public facade/controller in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 1

- [X] T017 [US1] Implement `order/intake` and `order/inventory-check` runtime handlers in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, loading deterministic fixture orders and validating order identity, destination, non-empty items, positive quantities, and per-item availability before packing.
- [ ] T018 [US1] Implement inventory reservation state and visible per-item reservation results in `component_map_runtime/src/OrderFulfillmentState.cpp`, ensuring an order with any unavailable required item cannot enter `packed`.
- [X] T019 [US1] Implement `order/packing`, `order/shipment`, and `order/delivery` runtime handlers for the normal forward path in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, emitting the documented statuses in order.
- [X] T020 [US1] Register the forward-path order component definitions, input/output ports, output keys, and handler factories in `component_map_runtime/src/OrderFulfillmentExtension.cpp` and `component_map_runtime/src/RuntimeHandlerRegistry.cpp` integration points.
- [X] T021 [US1] Build the default forward order graph through published facade/controller operations in `customize_example/qml/Main.qml`, including intake → inventory-check → packing → shipment → delivery → export without direct graph mutation.
- [ ] T022 [US1] Add order-result parsing and display for order identity, item summary, current status, stage history, delivered count, and exception count in `customize_example/qml/Main.qml`, labeling runtime results as Core-owned.
- [X] T023 [US1] Extend example build/runtime wiring for the forward order extension and deterministic fixture in `component_map_runtime/main.cpp`, `customize_example/main.cpp`, `customize_example/CMakeLists.txt`, and `tests/CMakeLists.txt` while preserving the existing sample-record pipeline.

**Checkpoint**: A valid available-inventory order can be authored, deployed, executed, and observed as delivered independently of recovery features.

---

## Phase 4: User Story 2 - Recover Failed Delivery Through a Closed Loop (Priority: P1)

**Goal**: Route delivery failures through an explicit delivery-exception → delivery-retry → shipment/delivery loop with bounded retries and duplicate protection.

**Independent Test**: Run a fixture whose first delivery fails, submit corrected delivery instructions, and verify one successful delivered outcome; repeat failures until terminal retry-limit status.

### Tests for User Story 2

- [X] T024 [P] [US2] Add delivery-exception and successful delivery-retry integration tests for corrected instructions, stable order identity, preserved history, and exactly one delivered result in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T025 [P] [US2] Add repeated delivery-failure, retry-count, retry-limit, and no-further-retry assertions in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [ ] T026 [P] [US2] Add duplicate active retry and already-delivered idempotency assertions in `tests/tst_OrderFulfillmentRuntime.cpp` and `tests/tst_RuntimeActorSchedulerPhase3.cpp` where actor serialization behavior is exercised.
- [ ] T027 [P] [US2] Add graph authoring/persistence assertions for delivery-exception → delivery-retry → shipment loop and selected output keys in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 2

- [X] T028 [US2] Implement delivery failure classification, actionable reason creation, and `delivery_exception` emission in `component_map_runtime/src/OrderFulfillmentExtension.cpp` using deterministic fixture outcomes.
- [X] T029 [US2] Implement `order/delivery-retry` handler behavior in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, applying corrected delivery instructions, preserving exception history, incrementing retry count, and routing back to shipment/delivery without repeating packing or inventory reservation.
- [ ] T030 [US2] Enforce one active retry per stable order identity and exactly one delivered output in `component_map_runtime/src/OrderFulfillmentState.cpp` and `component_map_runtime/src/OrderFulfillmentExtension.cpp`; emit `ORDER_DUPLICATE_RETRY` and `ORDER_RETRY_LIMIT_REACHED` as structured failures.
- [X] T031 [US2] Add delivery-exception and delivery-retry component definitions, ports, output keys, and factories to `component_map_runtime/src/OrderFulfillmentExtension.cpp` and expose their descriptors through `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp`.
- [ ] T032 [US2] Add the delivery exception loop to the default graph and expose corrected-instruction/retry controls and retry-limit status in `customize_example/qml/Main.qml` through facade/controller and runtime manager APIs.
- [ ] T033 [US2] Update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and `specs/007-closed-loop-workflow/quickstart.md` with the failed-delivery fixture, correction walkthrough, retry-limit behavior, and exact expected outcomes.

**Checkpoint**: Delivery failure recovery is visible, bounded, idempotent, and independently verifiable without requiring inventory recovery.

---

## Phase 5: User Story 3 - Handle Inventory and Fulfillment Exceptions (Priority: P2)

**Goal**: Route unavailable inventory into a distinct exception loop and recover the same order after stock becomes available.

**Independent Test**: Run an unavailable-item fixture, verify the order stops before packing with affected products listed, then apply the fixture stock correction and verify it continues from inventory checking to delivery.

### Tests for User Story 3

- [X] T034 [P] [US3] Add unavailable-inventory assertions proving affected product identities, actionable reason, `inventory_exception` status, and no packing/shipment transition in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T035 [P] [US3] Add inventory recovery assertions proving the same order identity returns to inventory checking after stock correction and then follows the normal path in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [ ] T036 [P] [US3] Add mixed inventory/delivery exception assertions proving the two exception categories and recovery histories remain distinguishable in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [ ] T037 [P] [US3] Add authoring assertions for inventory-exception → inventory-recovery → inventory-check connections and persistence in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 3

- [X] T038 [US3] Implement unavailable-item classification and `inventory_exception` output with affected product identities in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, using `ORDER_INVENTORY_UNAVAILABLE` and preventing packing.
- [X] T039 [US3] Implement `order/inventory-recovery` behavior in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, applying deterministic stock correction and resubmitting the same stable order identity to inventory checking.
- [X] T040 [US3] Add inventory recovery component definitions, ports, output keys, and schema-backed fixture correction properties in `component_map_runtime/src/OrderFulfillmentExtension.cpp`, `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp`, and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`.
- [ ] T041 [US3] Add the inventory exception loop to the default graph and display affected items, recovery action, and current inventory-exception count in `customize_example/qml/Main.qml`.
- [ ] T042 [US3] Update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and `specs/007-closed-loop-workflow/quickstart.md` with unavailable-inventory and stock-recovery scenarios, expected statuses, and the distinction from delivery exceptions.

**Checkpoint**: Both fulfillment exception categories are independently observable, and inventory recovery returns orders to the correct stage without conflating it with delivery retry.

---

## Phase 6: User Story 4 - Author, Inspect, and Reuse the Example (Priority: P2)

**Goal**: Provide a complete editor-facing example that users can discover, inspect, configure, save/reopen, validate, and reuse while keeping runtime execution in Core.

**Independent Test**: Open the example, inspect all stages and loops, edit a schema-backed property, save/reopen the graph, and verify that structure, geometry, properties, and loop connections remain intact.

### Tests for User Story 4

- [ ] T043 [P] [US4] Add palette/discovery, schema-property, forward-connection, exception-loop, and public mutation-path assertions in `tests/tst_CustomizeExampleAuthoring.cpp`.
- [ ] T044 [P] [US4] Add save/reopen assertions for all order stage identities, geometry, supported properties, connection output keys, and both loop structures in `tests/tst_CustomizeExampleAuthoring.cpp`.
- [ ] T045 [P] [US4] Add QML source-contract assertions for order graph loading, runtime summary, diagnostics, disconnected Core behavior, and advisory editor validation in `tests/tst_Phase6CutoverReadiness.cpp`.
- [ ] T046 [P] [US4] Add invalid-loop deployment/validation assertions proving execution is rejected before start and reports `ORDER_LOOP_INVALID` in `tests/tst_DeploymentGraphExporter.cpp` and `tests/tst_RuntimeRouteContractPhase5.cpp`.

### Implementation for User Story 4

- [ ] T047 [US4] Complete order stage descriptors, titles, categories, dimensions, port metadata, output-key metadata, and default properties in `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp` and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`.
- [ ] T048 [US4] Complete connection policy rules for forward and recovery routes and validation diagnostics for disconnected/mismatched loops in `customize_example/src/extensions/providers/customizeconnectionpolicyprovider.cpp` and `customize_example/src/extensions/providers/validators/workflowvalidationprovider.cpp`.
- [ ] T049 [US4] Implement the documented default graph loader, stage selection/configuration, save/reopen controls, and loop diagnostics in `customize_example/qml/Main.qml` using only `editorFacade` and `editorManager` published operations.
- [ ] T050 [US4] Preserve existing sample-record workflow behavior while adding order-specific graph and fixture controls in `customize_example/qml/Main.qml`, `customize_example/src/extensions/manifests/manifest.customize.workflow.json`, and `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md`.
- [ ] T051 [US4] Document the editor/runtime boundary, graph JSON versus package portability, deterministic fixture limitations, supported stage properties, and expected authoring/runtime results in `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md`.

**Checkpoint**: The complete order example is discoverable, schema-driven, persisted, diagnostically validated, and reusable as an editor/runtime integration reference.

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Complete integration verification, documentation, compatibility checks, and quickstart evidence across all stories.

- [X] T052 [P] Add all new order runtime, editor, contract, persistence, and QML test executables/CTest registrations to `tests/CMakeLists.txt` with the repository's existing timeout and dependency conventions.
- [ ] T053 [P] Add runtime registration and extension-pack regression coverage for coexistence of order handlers with the existing record-pipeline and builtin handlers in `tests/tst_RuntimeExtensionPhase4.cpp`.
- [ ] T054 [P] Add persistence/recovery coverage for interrupted order state, exception history, retry count, and resumed current outcome in `tests/tst_RuntimePersistencePhase4.cpp` and `tests/tst_RuntimeCorePhase3.cpp`.
- [X] T055 Run the complete configured build and focused CTest suite from `specs/007-closed-loop-workflow/quickstart.md`, then record actual commands/results and any environment limitations in `specs/007-closed-loop-workflow/quickstart.md`.
- [X] T056 [P] Run `git diff --check` and update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and `specs/007-closed-loop-workflow/quickstart.md` so no unverified rendered or runtime behavior is claimed as passed.
- [ ] T057 Verify compatibility impact and unchanged existing sample pipeline behavior in `tests/tst_CustomizeExampleAuthoring.cpp`, `tests/tst_RuntimeCorePhase3.cpp`, `tests/tst_RuntimeRouteContractPhase5.cpp`, and `specs/007-closed-loop-workflow/contracts/order-fulfillment-contract.md`.

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; T001–T005 can begin immediately, with T002–T005 parallel where their files do not conflict.
- **Foundational (Phase 2)**: Depends on Setup; blocks all user stories. T006 must precede payload helpers and runtime handlers. T008–T012 depend on the payload contract and registration inputs.
- **User Story 1 (Phase 3)**: Depends on Foundational; provides the MVP forward path.
- **User Story 2 (Phase 4)**: Depends on Foundational and reuses US1's order state/output path; it can be developed in parallel with US3 after shared foundational files are stable, but its independent test requires the US1 runtime path.
- **User Story 3 (Phase 5)**: Depends on Foundational and reuses US1's order state/output path; it can be developed in parallel with US2 after shared foundational files are stable.
- **User Story 4 (Phase 6)**: Depends on the stage descriptors and runtime behavior from US1–US3; it integrates all graph paths and should follow the core behavior.
- **Polish (Phase 7)**: Depends on all desired stories and their focused tests being complete.

### User Story Dependencies

- **US1 (P1)**: Foundational only; MVP and first independently demonstrable increment.
- **US2 (P1)**: Foundational + US1's forward order state/output conventions; adds delivery recovery.
- **US3 (P2)**: Foundational + US1's forward order state/output conventions; adds inventory recovery and can proceed in parallel with US2 once shared files are coordinated.
- **US4 (P2)**: Integrates US1, US2, and US3 into the complete authoring/persistence example.

### Parallel Opportunities

- Setup: T002, T003, T004, and T005 can run in parallel after confirming the existing CMake/manifest conventions.
- Foundational: T007, T010, and T013 can run in parallel after T006's payload fields are agreed; T011 and T012 can be split by provider file ownership.
- US1: T014–T016 test scaffolding can run in parallel; runtime handler work and authoring test work can be split by file.
- US2: T024–T027 test additions can run in parallel; delivery handler and UI work can proceed separately after shared state APIs are available.
- US3: T034–T037 test additions can run in parallel; inventory handler/schema/UI work can proceed separately after shared state APIs are available.
- US4: T043–T046 test additions can run in parallel; descriptor, connection policy, QML, and documentation work can be split by file.
- Polish: T052–T054 and T056–T057 can run in parallel where they do not edit the same documentation or CMake files.

## Parallel Example: User Story 1

```text
# After Phase 2, launch these independent test tasks together:
Task: T014 — Add the happy-path runtime assertions in tests/tst_OrderFulfillmentRuntime.cpp
Task: T015 — Add mixed-batch assertions in tests/tst_OrderFulfillmentRuntime.cpp
Task: T016 — Add forward-path authoring assertions in tests/tst_CustomizeExampleAuthoring.cpp

# Then split implementation by boundary:
Task: T017–T020 — Core order handlers and runtime registration in component_map_runtime/
Task: T021–T022 — Example graph loader and result UI in customize_example/qml/Main.qml
Task: T023 — Build/runtime wiring in CMake and application startup files
```

## Parallel Example: User Story 2

```text
# Launch focused verification in parallel:
Task: T024 — Delivery retry success test
Task: T025 — Retry-limit test
Task: T026 — Duplicate retry/idempotency test
Task: T027 — Delivery-loop persistence test

# Implementation split:
Task: T028–T031 — Core delivery exception/retry behavior
Task: T032 — QML delivery recovery controls and summary
Task: T033 — Delivery recovery documentation
```

## Parallel Example: User Story 3

```text
# Launch focused verification in parallel:
Task: T034 — Unavailable inventory test
Task: T035 — Inventory recovery test
Task: T036 — Exception-category separation test
Task: T037 — Inventory-loop authoring/persistence test

# Implementation split:
Task: T038–T040 — Core inventory exception/recovery and descriptors
Task: T041 — QML inventory recovery controls and summary
Task: T042 — Inventory recovery documentation
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 setup.
2. Complete Phase 2 foundational payload, state, descriptors, registration, and loop-validation primitives.
3. Complete Phase 3 US1 forward fulfillment path.
4. Run the US1 independent test with the available-inventory fixture.
5. Stop and validate the MVP before adding exception loops.

### Incremental Delivery

1. Add US1: valid order fulfillment → delivered.
2. Add US2: delivery exception → corrected retry → delivered/terminal failure.
3. Add US3: inventory exception → stock recovery → normal fulfillment.
4. Add US4: complete authoring, persistence, diagnostics, and reusable walkthrough.
5. Run Phase 7 cross-cutting verification and update quickstart evidence.

### Notes

- Every task starts with `- [ ]`, has a sequential `T###` ID, and includes a concrete file path.
- `[P]` is used only for tasks that can be executed independently on different files or test sections.
- Story phases use the required `[US1]`–`[US4]` labels; setup, foundational, and polish tasks intentionally have no story label.
- Runtime execution must remain outside the editor application target; QML only authors, controls, and observes through published APIs.

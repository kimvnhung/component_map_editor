---

description: "Executable task list for the closed-loop order fulfillment workflow example"
---

# Tasks: Closed-Loop Order Fulfillment Workflow Example

**Input**: Design documents from `/specs/007-closed-loop-workflow/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md)

**Tests**: Included because FR-019 requires automated checks for fulfillment, recovery, retry, persistence, invalid-loop diagnostics, registration validation, and runtime resolution.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested as an independently valuable increment.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel when it touches a different file and has no dependency on an incomplete task.
- **[Story]**: Maps the task to a user story from [spec.md](spec.md).
- Every task includes at least one concrete repository or artifact path.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Confirm the existing example-owned integration points and prepare deterministic build/test inputs without changing generic Core or Editor behavior.

- [X] T001 [P] Verify the existing order payload generation and target wiring in `proto/order_fulfillment.proto`, `proto/CMakeLists.txt`, and `CMakeLists.txt`; document only required compatibility-preserving changes.
- [X] T002 [P] Extend `customize_example/src/fixtures/sample_orders.json` with deterministic available, unavailable, inventory-recovery, first-delivery-failure, successful-retry, repeated-failure, delivered-resubmission, terminal-failure, and interrupted-run cases.
- [X] T003 [P] Verify and update example-owned runtime source lists in `customize_example/runtime/CMakeLists.txt` and test source lists in `tests/CMakeLists.txt`; keep order sources outside the generic `component_map_runtime` target.
- [X] T004 [P] Verify manifest capability/version metadata and required order identifiers in `customize_example/src/extensions/manifests/manifest.customize.workflow.json`, `customize_example/src/extensions/manifests/rules.customize.workflow.json`, and `customize_example/src/extensions/providers/customizecomponenttypeprovider.h`.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Establish the example-owned payload/state rules, registration contract, and loop-validation primitives required by every user story.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T005 [P] Document payload compatibility, supported schema version, and diagnostic codes in `specs/007-closed-loop-workflow/contracts/order-fulfillment-contract.md`, including `ORDER_PAYLOAD_INVALID`, `ORDER_INVALID`, `ORDER_INVENTORY_UNAVAILABLE`, `ORDER_DELIVERY_FAILED`, `ORDER_DUPLICATE_RETRY`, `ORDER_RETRY_LIMIT_REACHED`, and `ORDER_LOOP_INVALID`.
- [X] T006 Implement example-owned payload validation helpers in `customize_example/runtime/extensions/src/OrderFulfillmentPayload.cpp` and `customize_example/runtime/extensions/include/component_map_runtime/OrderFulfillmentPayload.h`, enforcing a non-empty stable `order_id`, a non-empty `items` list, product identity, positive quantity, valid destination, schema version, and valid status transitions from `data-model.md`.
- [X] T007 Implement example-owned order state guards in `customize_example/runtime/extensions/src/OrderFulfillmentState.cpp` and `customize_example/runtime/extensions/include/component_map_runtime/OrderFulfillmentState.h`, including all-or-nothing reservation, one active retry per stable identity, no duplicate delivered outcome, explicit pending resubmission, and permanent terminal closure.
- [X] T008 [P] Complete order descriptors and default properties in `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp` and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`, preserving `cme.order.v1.OrderBatch`, `orders`, `exceptions`, and `delivered` output keys.
- [X] T009 [P] Add order-specific connection compatibility and complete-loop validation in `customize_example/src/extensions/providers/customizeconnectionpolicyprovider.cpp` and `customize_example/src/extensions/providers/validators/workflowvalidationprovider.cpp`; require both edges of each recovery loop and report `ORDER_LOOP_INVALID` for missing, unresolved, or incompatible routes.
- [X] T010 Add foundational registration and validation assertions to `tests/tst_CustomizeExampleAuthoring.cpp` and `tests/tst_OrderFulfillmentRuntime.cpp` for payload rejection, required fields, quantity rules, stable transitions, duplicate retry, delivered idempotency, terminal closure, descriptors, and invalid-loop diagnostics.

**Checkpoint**: The example-owned payload/state rules, registered stages, schemas, route compatibility, and pre-execution loop diagnostics are available without modifying generic Core or Editor libraries.

---

## Phase 3: User Story 1 - Fulfill a Customer Order (Priority: P1) 🎯 MVP

**Goal**: Process a valid deterministic order through intake, validation, all-or-nothing inventory reservation, packing, shipment, and delivery with visible order and batch outcomes.

**Independent Test**: Run the available-inventory fixture and verify `received → validated → inventory_reserved → packed → shipped → delivered`, stable identity, per-item reservation, and exactly one delivered outcome.

### Tests for User Story 1

- [X] T011 [P] [US1] Add happy-path runtime assertions for intake, destination/item validation, atomic reservation, packing, shipment, delivery, history, and final status in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T012 [P] [US1] Add mixed-batch assertions proving each order has exactly one current outcome and that invalid orders do not stop unrelated valid orders in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T013 [P] [US1] Add public authoring assertions for discovering, creating, and connecting the forward order path through `EditorFacade`/`GraphEditorController` in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 1

- [X] T014 [US1] Complete `order/intake` and `order/inventory-check` handling in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`, loading fixtures and validating identity, destination, non-empty items, positive quantities, and availability.
- [X] T015 [US1] Implement atomic reservation and visible per-item reservation results in `customize_example/runtime/extensions/src/OrderFulfillmentState.cpp` and the order protobuf fields in `proto/order_fulfillment.proto`; any unavailable item must prevent `packed`.
- [X] T016 [US1] Complete `order/packing`, `order/shipment`, and `order/delivery` forward handlers in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`, emitting documented statuses in order.
- [X] T017 [US1] Verify forward component definitions, ports, output keys, and handler factories in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp` and registration through `customize_example/runtime/main.cpp` without changing `component_map_runtime/src/RuntimeHandlerRegistry.cpp`.
- [X] T018 [US1] Build the default forward graph through published facade/controller operations in `customize_example/qml/Main.qml`, including intake → inventory-check → packing → shipment → delivery → export without direct graph mutation.
- [X] T019 [US1] Add order identity, item summary, status history, delivered count, exception count, and batch outcome presentation to `customize_example/qml/Main.qml`, labeling results as Core-owned runtime observations.

**Checkpoint**: A valid available-inventory order can be authored, deployed, executed, and observed as delivered independently of recovery features.

---

## Phase 4: User Story 2 - Recover Failed Delivery Through a Closed Loop (Priority: P1)

**Goal**: Route delivery failures through delivery exception → delivery retry → shipment/delivery with corrected instructions, duplicate protection, and a two-attempt terminal limit.

**Independent Test**: Run a fixture whose first delivery fails, correct the instruction, verify one successful delivered outcome, then verify a second failure becomes terminal and rejects further resubmission.

### Tests for User Story 2

- [X] T020 [P] [US2] Add delivery-exception and successful-retry assertions for corrected instructions, stable identity, preserved history, and exactly one delivered result in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T021 [P] [US2] Add duplicate active retry, already-delivered resubmission, second-attempt terminal failure, and post-terminal rejection assertions in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T022 [P] [US2] Add delivery-loop authoring, selected output-key, and graph persistence assertions in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 2

- [X] T023 [US2] Complete deterministic delivery failure classification, actionable reason creation, and `delivery_exception` emission in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`.
- [X] T024 [US2] Complete `order/delivery-retry` in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`, applying corrected delivery instructions, preserving history, incrementing retry count, and returning to shipment without repeating packing or reservation.
- [X] T025 [US2] Enforce one active retry, exactly one delivered outcome, maximum two total delivery attempts, already-delivered rejection, and terminal-failure rejection in `customize_example/runtime/extensions/src/OrderFulfillmentState.cpp` and `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`.
- [X] T026 [US2] Add the delivery exception loop and corrected-instruction/retry-limit controls to `customize_example/qml/Main.qml` through published facade/controller and runtime-manager APIs.
- [X] T027 [US2] Update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and `specs/007-closed-loop-workflow/quickstart.md` with failed-delivery, successful-retry, duplicate-retry, terminal-limit, and resubmission outcomes.

**Checkpoint**: Delivery recovery is visible, bounded at two total attempts, idempotent for delivered orders, and permanently closed after terminal failure.

---

## Phase 5: User Story 3 - Handle Inventory and Fulfillment Exceptions (Priority: P2)

**Goal**: Route unavailable inventory into a distinct exception loop and recover the same order after stock becomes available without partial reservation.

**Independent Test**: Run an unavailable-item fixture, verify `inventory_exception` with affected products and no packing, apply stock correction, then verify the same identity continues through reservation to delivery.

### Tests for User Story 3

- [X] T028 [P] [US3] Add unavailable-inventory assertions for affected product identities, actionable reason, `inventory_exception`, no partial reservation, and no packing/shipment transition in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T029 [P] [US3] Add inventory recovery assertions proving the same identity returns to inventory checking after stock correction and then follows the normal path in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T030 [P] [US3] Add mixed inventory/delivery exception assertions proving categories, counts, reasons, and histories remain distinguishable in `tests/tst_OrderFulfillmentRuntime.cpp`.
- [X] T031 [P] [US3] Add inventory-loop authoring and persistence assertions in `tests/tst_CustomizeExampleAuthoring.cpp`.

### Implementation for User Story 3

- [X] T032 [US3] Complete unavailable-item classification and `inventory_exception` output with affected product identities in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`, using `ORDER_INVENTORY_UNAVAILABLE` and preventing packing.
- [X] T033 [US3] Complete `order/inventory-recovery` in `customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp`, applying deterministic stock correction and explicitly resubmitting the same stable identity to inventory checking.
- [X] T034 [US3] Add inventory-recovery schema properties and route metadata in `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp` and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`.
- [X] T035 [US3] Add the inventory exception loop, affected-item display, recovery action, and inventory-exception count to `customize_example/qml/Main.qml`.
- [X] T036 [US3] Update `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md` and `specs/007-closed-loop-workflow/quickstart.md` with unavailable-inventory and stock-recovery scenarios and their distinction from delivery exceptions.

**Checkpoint**: Inventory and delivery exception categories are independently observable, and inventory recovery returns orders to the correct stage without partial reservation.

---

## Phase 6: User Story 4 - Author, Inspect, and Reuse the Example (Priority: P2)

**Goal**: Provide a complete editor-facing example that discovers, configures, validates, saves/reopens, and observes all stages and loops while keeping execution outside the editor.

**Independent Test**: Open the example, inspect all stages and loops, edit a schema-backed property, save/reopen, and verify stage identities, geometry, properties, output keys, connections, and runtime/advisory status separation.

### Tests for User Story 4

- [X] T037 [P] [US4] Add palette/discovery, schema-property, forward-connection, exception-loop, and public mutation-path assertions in `tests/tst_CustomizeExampleAuthoring.cpp`.
- [X] T038 [P] [US4] Add save/reopen assertions for stage identities, geometry, supported properties, connection output keys, and both loop structures in `tests/tst_CustomizeExampleAuthoring.cpp`.
- [X] T039 [P] [US4] Add QML source-contract assertions for graph loading, runtime summary, diagnostics, disconnected Core behavior, and advisory editor validation in `tests/tst_Phase6CutoverReadiness.cpp`.
- [X] T040 [P] [US4] Add invalid-loop deployment/runtime assertions proving execution is rejected before start and reports `ORDER_LOOP_INVALID` in `tests/tst_DeploymentGraphExporter.cpp` and `tests/tst_RuntimeRouteContractPhase5.cpp`.

### Implementation for User Story 4

- [X] T041 [US4] Complete order stage titles, categories, dimensions, port metadata, output-key metadata, and defaults in `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp` and `customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp`.
- [X] T042 [US4] Complete forward/recovery connection policy and diagnostics for missing, unresolved, or mismatched loops in `customize_example/src/extensions/providers/customizeconnectionpolicyprovider.cpp` and `customize_example/src/extensions/providers/validators/workflowvalidationprovider.cpp`.
- [X] T043 [US4] Implement default graph loading, stage selection/configuration, save/reopen controls, and loop diagnostics in `customize_example/qml/Main.qml` using only published `editorFacade` and `editorManager` operations.
- [X] T044 [US4] Preserve existing sample-record workflow behavior while adding order graph and fixture controls in `customize_example/qml/Main.qml`, `customize_example/src/extensions/manifests/manifest.customize.workflow.json`, and `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md`.
- [X] T045 [US4] Document the editor/runtime boundary, graph JSON versus package portability, deterministic fixture limitations, supported properties, and expected authoring/runtime results in `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md`.

**Checkpoint**: The complete order example is discoverable, schema-driven, persisted, diagnostically validated, and reusable as an editor/runtime integration reference.

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Complete integration verification, persistence behavior, compatibility checks, and quickstart evidence.

- [X] T046 [P] Add registration/coexistence regression coverage for order handlers alongside builtin and record-pipeline handlers in `tests/tst_RuntimeExtensionPhase4.cpp` and `customize_example/runtime/main.cpp`.
- [X] T047 [P] Add persistence coverage for interrupted state, completed states, pending states, exception history, retry count, explicit resubmission, and no automatic resume in `tests/tst_RuntimePersistencePhase4.cpp` and `tests/tst_RuntimeCorePhase3.cpp`.
- [X] T048 [P] Verify generic Core and Editor remain domain-neutral and existing sample-record behavior remains unchanged in `tests/tst_CustomizeExampleAuthoring.cpp`, `tests/tst_RuntimeCorePhase3.cpp`, and `tests/tst_RuntimeRouteContractPhase5.cpp`.
- [X] T049 Run the configured build and focused CTest suite from `specs/007-closed-loop-workflow/quickstart.md`; record actual commands, results, and environment limitations in `specs/007-closed-loop-workflow/quickstart.md`.
- [X] T050 Run `git diff --check` and reconcile `customize_example/docs/REAL_WORLD_ORDER_FULFILLMENT.md`, `specs/007-closed-loop-workflow/contracts/`, and `specs/007-closed-loop-workflow/quickstart.md` so no unverified behavior is claimed as complete.

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; T001–T004 can begin immediately.
- **Foundational (Phase 2)**: Depends on Setup and blocks all user stories; T005–T010 establish shared payload, state, registration, and validation rules.
- **User Story 1 (Phase 3)**: Depends on Foundational and is the MVP forward path.
- **User Story 2 (Phase 4)**: Depends on Foundational plus the forward handler conventions from US1; its tests remain independently runnable with the delivery-failure fixture.
- **User Story 3 (Phase 5)**: Depends on Foundational plus the forward handler conventions from US1; can proceed in parallel with US2 after shared files are coordinated.
- **User Story 4 (Phase 6)**: Depends on the stage/runtime behavior from US1–US3 and integrates the complete authoring graph.
- **Polish (Phase 7)**: Depends on all desired stories and their focused tests.

### User Story Dependencies

- **US1 (P1)**: Foundational only; MVP increment.
- **US2 (P1)**: Foundational + US1 forward payload/output conventions.
- **US3 (P2)**: Foundational + US1 forward payload/output conventions; parallel with US2 where files do not conflict.
- **US4 (P2)**: US1 + US2 + US3 integration.

### Parallel Opportunities

- Setup: T001–T004 can run in parallel because they touch different files.
- Foundational: T005, T008, and T009 can run in parallel; T006/T007 establish runtime helpers before handler work.
- US1: T011–T013 test work can run in parallel; runtime work and authoring/QML work can be split by boundary.
- US2: T020–T022 test work can run in parallel; T023–T024 runtime work precedes T025.
- US3: T028–T031 test work can run in parallel; runtime work, provider work, and QML work can be split by file.
- US4: T037–T040 test work can run in parallel; provider, QML, and documentation tasks can be split by file.
- Polish: T046–T048 can run in parallel; T049–T050 follow implementation and documentation changes.

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 Setup.
2. Complete Phase 2 Foundational; this is blocking.
3. Complete Phase 3 User Story 1.
4. Stop and validate the available-order path independently with the focused runtime and authoring tests.
5. Demonstrate the forward path before adding recovery loops.

### Incremental Delivery

1. Setup + Foundational → validated extension boundary and state rules.
2. US1 → forward fulfillment MVP.
3. US2 → bounded delivery recovery and terminal behavior.
4. US3 → inventory exception/recovery loop.
5. US4 → complete editor authoring/persistence walkthrough.
6. Polish → compatibility, persistence, docs, and quickstart evidence.

## Notes

- Every task begins with `- [ ]`, has a sequential ID, and includes a repository or artifact path.
- `[P]` indicates different-file work with no dependency on incomplete tasks.
- Order-specific code remains in `customize_example`; generic `component_map_runtime` and `component_map_editor` remain domain-neutral.
- The two delivery attempts are total attempts: one initial delivery and one retry.
- Pending orders after reopen require explicit operator resubmission; delivered and terminal-failed orders reject resubmission.

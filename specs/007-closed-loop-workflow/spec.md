# Feature Specification: Closed-Loop Order Fulfillment Workflow Example

**Feature Branch**: `007-closed-loop-workflow`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "Triển khai workflow example mới, yêu cầu - Tạo vòng lặp khép kín - Ví dụ gần với các workflow thực tế"; selected example: xử lý đơn hàng.

## Clarifications

### Session 2026-12-29

- Q: What should the maximum number of delivery attempts be before an order becomes terminally failed? → A: 2 attempts.
- Q: When an order contains both available and unavailable items, should the workflow reserve any available items before routing the order to an inventory exception? → A: Reserve nothing unless every item is available; route the whole order to an inventory exception.
- Q: After an interrupted run is reopened, should the workflow automatically resume pending orders, or require the operator to explicitly resubmit them? → A: Require the operator to explicitly resubmit pending orders.
- Q: What should happen if an operator resubmits an order that has already been delivered? → A: Reject the resubmission and report that the order is already delivered.
- Q: Should an order in terminal delivery-failed status be eligible for another manual fulfillment run, or remain permanently closed? → A: Keep the order permanently closed after terminal failure; reject further resubmission.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fulfill a Customer Order (Priority: P1)

As an operations user, they want to process a customer order from receipt through inventory checking, packing, and delivery so they can understand a complete order-fulfillment workflow.

**Why this priority**: The forward order path is the core business value and provides a realistic, easy-to-understand demonstration of connected workflow stages.

**Independent Test**: Submit a deterministic order with available items and follow it through confirmation, stock reservation, packing, shipment, and delivery. Each state transition is visible in the result.

**Acceptance Scenarios**:

1. **Given** a valid order whose items are available, **When** the workflow processes the order, **Then** the order moves through confirmation, stock reservation, packing, shipment, and delivered states in that order.
2. **Given** an order containing multiple items, **When** stock is checked, **Then** the workflow reports the reservation result for each item and does not silently omit an unavailable item.
3. **Given** an order that reaches delivery, **When** the user observes the result, **Then** they can identify the order identity, final status, item summary, and delivery outcome.

---

### User Story 2 - Recover Failed Delivery Through a Closed Loop (Priority: P1)

As a fulfillment operator, they want a failed delivery to return to a rescheduling and retry path so the example demonstrates how real operations recover from delivery exceptions.

**Why this priority**: The delivery-failure loop is the defining behavior of this example and shows a practical closed-loop workflow instead of a one-way happy path.

**Independent Test**: Process an order with an intentionally failed first delivery attempt, provide a corrected delivery instruction, retry the shipment, and verify that it reaches the delivered state.

**Acceptance Scenarios**:

1. **Given** an order whose delivery attempt fails with a clear reason, **When** the failure is recorded, **Then** the order enters a delivery-exception state with the reason and next action visible.
2. **Given** a delivery exception, **When** the operator updates the delivery instruction and submits the order for retry, **Then** the order re-enters the shipment and delivery path without repeating completed packing or stock reservation unnecessarily.
3. **Given** a retried delivery with a valid destination and available delivery attempt, **When** the retry succeeds, **Then** the order reaches delivered exactly once and leaves the active exception queue.
4. **Given** a retry that fails again, **When** the failure is recorded, **Then** the order remains in the exception path with an updated reason and retry count.

---

### User Story 3 - Handle Inventory and Fulfillment Exceptions (Priority: P2)

As an operations user, they want orders that cannot be fulfilled to receive an explicit outcome so they can distinguish inventory problems from delivery problems and take the appropriate action.

**Why this priority**: Real orders can fail before packing as well as during delivery; clear exception routing keeps the example useful beyond the happy path.

**Independent Test**: Submit one order with unavailable inventory and one order with a delivery failure. Verify that each order is routed to its corresponding exception outcome and that the recovery action is different.

**Acceptance Scenarios**:

1. **Given** an order with an unavailable item, **When** inventory checking completes, **Then** the order enters an inventory exception with the missing item and does not proceed to packing.
2. **Given** an inventory exception, **When** stock becomes available and the order is resubmitted, **Then** the order re-enters stock reservation and continues through the fulfillment path.
3. **Given** an order in a delivery exception, **When** the user inspects its status, **Then** the order is not confused with an inventory exception and its delivery retry history remains available.

---

### User Story 4 - Author, Inspect, and Reuse the Example (Priority: P2)

As a developer integrating the editor and runtime libraries, they want to discover the example's registered stages, inspect the forward and recovery connections, run the workflow, and save or reopen the graph so they can adapt the pattern to another fulfillment process.

**Why this priority**: The example must teach the generic registration and integration boundary, not only produce a precomputed order result.

**Independent Test**: Open the example, inspect the order path and exception loops, change a supported configuration, save and reopen the graph, and verify that the workflow remains intact.

**Acceptance Scenarios**:

1. **Given** the example is opened, **When** the user inspects the canvas and palette, **Then** they can identify order intake, inventory check, packing, shipment, delivery, inventory exception, and delivery retry stages supplied by the integrating application.
2. **Given** the user changes a supported workflow configuration, **When** they save and reopen the graph, **Then** stage configuration, geometry, connections, and recovery loops are preserved.
3. **Given** the user selects a stage, **When** they inspect its properties, **Then** the available settings correspond to that stage's registered configuration schema.
4. **Given** the example is executed, **When** the user observes the result, **Then** execution outcomes come from the runtime and are clearly distinguished from editor-side advisory validation.

### Edge Cases

- If an order has no items, the workflow rejects it with an actionable validation reason before inventory checking.
- If only some items are unavailable, the workflow identifies the unavailable items and does not claim that the entire order was packed.
- If a delivery retry is submitted while another retry for the same order is active, only one retry is accepted and the user receives a clear status.
- If delivery retries exceed the documented retry limit, the order enters a terminal delivery-failed state with its attempt history available for inspection.
- If an exception loop is disconnected or incorrectly configured, the workflow reports the configuration problem before execution and does not claim that recovery is available.
- If an order is reopened after an interrupted run, completed fulfillment states remain distinguishable from orders awaiting operator action.
- If an operator resubmits an order that is already delivered, the workflow rejects the resubmission with an already-delivered status and does not create another fulfillment outcome.
- If an operator resubmits an order in terminal delivery-failed status, the workflow rejects the resubmission with a terminal-failure status and does not reopen the order.
- If the example's domain-specific registration is incomplete, duplicated, or invalid, the registration is rejected with an actionable diagnostic and the generic libraries remain usable for other registrations.
- If the runtime cannot resolve a registered order stage or its declared contract, execution is rejected before any order is processed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The integrating application example MUST provide a deterministic order-fulfillment scenario with order intake, inventory checking, packing, shipment, delivery, inventory-exception, and delivery-retry stages.
- **FR-002**: The standard demonstration MUST run without external accounts, credentials, live carrier services, or non-deterministic data sources.
- **FR-003**: The workflow MUST validate order identity, destination, and item contents before fulfillment begins and MUST report invalid orders without stopping unrelated orders.
- **FR-004**: The workflow MUST check each ordered item for availability and MUST route an order with any unavailable item to an inventory-exception outcome before packing; it MUST NOT reserve partial inventory for that order.
- **FR-005**: The workflow MUST reserve all ordered items atomically before the order enters packing, and the result MUST be visible to the user.
- **FR-006**: The workflow MUST route a fulfillable order through packing, shipment, and delivery outcomes in the documented order.
- **FR-007**: Each order MUST retain a stable order identity, current fulfillment status, item summary, and relevant exception reason.
- **FR-008**: The workflow MUST expose a recovery path for inventory exceptions that accepts an updated stock condition and sends the order back through inventory checking.
- **FR-009**: The workflow MUST expose a recovery path for delivery exceptions that accepts corrected delivery instructions and sends the order back through shipment and delivery.
- **FR-010**: A successful recovery MUST produce exactly one final delivered outcome for the order and MUST NOT repeat already completed business steps unless the exception requires them.
- **FR-011**: The workflow MUST retain exception history, retry count, and the latest reason until the order succeeds or reaches a terminal failure state.
- **FR-012**: The workflow MUST define and demonstrate a maximum of two delivery attempts (one initial attempt and one retry) and MUST report when an order reaches that limit.
- **FR-013**: The workflow MUST report order-level and batch-level outcomes that a user can inspect after execution, including delivered, inventory exception, delivery exception, and terminal failure counts.
- **FR-013a**: After an interrupted run is reopened, pending orders MUST remain distinguishable from completed orders and MUST require explicit operator resubmission; the workflow MUST NOT automatically resume them.
- **FR-013b**: The workflow MUST reject resubmission of an order that has already reached delivered status with an actionable already-delivered status and MUST NOT create a duplicate fulfillment outcome.
- **FR-013c**: The workflow MUST permanently close an order after terminal delivery failure and MUST reject further resubmission with an actionable terminal-failure status.
- **FR-014**: The integrating application MUST register the example's domain-specific process definitions, descriptors, schemas, providers, fixtures, and handlers through the published generic registration and integration contracts.
- **FR-015**: The editor integration MUST discover registered stage metadata, render registered configuration schemas, support supported value changes, and represent both the forward fulfillment path and exception loops without requiring domain-specific behavior in the editor library.
- **FR-016**: The example MUST preserve stage configuration, geometry, connections, and exception-loop structure when the graph is saved and reopened through the published persistence contract.
- **FR-017**: Runtime validation MUST detect a missing, unresolved, or invalid exception-loop connection before execution and provide an actionable diagnostic; it MUST NOT present a one-way order flow as a recoverable workflow. Editor-side validation MAY provide earlier advisory feedback but MUST NOT replace runtime acceptance.
- **FR-018**: The example documentation MUST include a repeatable quickstart, sample orders, expected fulfillment outcomes, an inventory-exception walkthrough, a delivery-retry walkthrough, and clear boundaries between editor authoring results and runtime execution results.
- **FR-019**: The example MUST include automated checks for the successful order path, unavailable inventory, successful inventory recovery, failed delivery, successful delivery retry, repeated delivery failure, retry-limit behavior, persistence, invalid-loop diagnostics, registration validation, and runtime resolution of the registered definitions.
- **FR-020**: The feature MUST state its compatibility impact: it adds application/example-owned workflow definitions, schemas, fixtures, handlers, and example-facing contracts without changing existing public runtime transport, generic Core runtime, or generic Editor contracts; any newly exposed contract MUST be documented and tested.
- **FR-021**: The feature MUST keep all order-specific process logic, workflow rules, fixtures, and handlers in the integrating application/example layer; Core and Editor MUST remain domain-neutral and MUST NOT acquire order-fulfillment behavior.
- **FR-022**: The feature MUST leave the constitution's unresolved architecture decisions—component discovery source, general schema format/versioning outside the package contract, catalog loading and execution threading/process model, removed-catalog component behavior, and duplicate output-key policy—explicitly open unless separately approved.

### Key Entities *(include if feature involves data)*

- **Customer Order**: A deterministic example order with stable identity, destination, item lines, and fulfillment status.
- **Order Item**: A product line with product identity, requested quantity, and availability/reservation result.
- **Fulfillment Run**: One execution of an order or order batch, including stage transitions and outcomes.
- **Inventory Exception**: An order that cannot proceed because one or more required items are unavailable, including affected items and recovery state.
- **Delivery Exception**: An order whose delivery attempt failed, including failure reason, corrected delivery instruction, and retry state.
- **Workflow Definition**: The graph stages, configuration, forward connections, exception connections, and persistence state that describe the example.
- **Registered Process Definition**: An application-owned definition with a stable type identity, version, descriptor/schema, input/output contract, and creation/invocation contract used by the generic runtime registration path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A new user can run the documented order-fulfillment example from a clean checkout and identify delivered and exception outcomes in under 10 minutes without external credentials.
- **SC-002**: For the standard deterministic order batch, 100% of orders are accounted for in exactly one current outcome: delivered, awaiting inventory action, awaiting delivery retry, or terminally failed.
- **SC-003**: At least 95% of users following the delivery-exception walkthrough can correct the delivery instruction and observe a successful retry on the first retry attempt.
- **SC-004**: A successful delivery retry produces exactly one delivered outcome for the recovered order and zero duplicate delivered outcomes for any order already delivered.
- **SC-005**: Every inventory and delivery exception shown in the demonstration includes an actionable reason, and 100% of retry-limit failures are visibly distinguishable from orders still awaiting action.
- **SC-006**: The persisted example can be saved and reopened with 100% preservation of its stages, connections, supported configuration values, and exception-loop structure in the automated persistence check.
- **SC-007**: The automated feature checks pass for successful fulfillment, inventory exception/recovery, delivery exception/retry, retry limit, persistence, invalid-loop diagnostics, registration validation, and generic runtime resolution before the example is marked ready.
- **SC-008**: A clean generic Core and Editor build remains usable without importing or linking order-specific example behavior, and existing public transport and editor contract tests remain passing.

## Assumptions

- The target audience is developers and integrators using `customize_example` to learn the generic registration and Editor/Runtime integration pattern.
- The standard scenario uses deterministic synthetic orders, inventory, and delivery results so the example remains repeatable and offline-friendly.
- Delivery failure is simulated by the example data rather than connected to a live carrier service.
- The default delivery retry limit is two total delivery attempts (one initial attempt and one retry); changing it is in scope only if exposed as a supported example configuration.
- An inventory recovery is represented by resubmitting the same stable order identity after the relevant stock becomes available; because reservation is all-or-nothing, recovery does not need to release partial reservations.
- A delivery recovery is represented by resubmitting the same stable order identity with corrected delivery instructions.
- Core runtime remains authoritative for validation, registration resolution, execution, and runtime outcomes. Editor-side validation is advisory, while runtime execution and runtime outcomes remain the source of truth.
- Resubmitting an order after it is delivered is rejected as already delivered and does not start a new fulfillment run.
- An order in terminal delivery-failed status remains permanently closed; further resubmission is rejected and does not start a new fulfillment run.
- Reopening an interrupted run does not automatically resume pending orders; the operator explicitly resubmits them after inspecting their persisted state.
- Domain-specific process definitions and handlers are owned and registered by the integrating application/example; generic Core and Editor facilities are reused without adding order-specific branches.
- Graph persistence is in scope for the example workflow definition; portable Graph Component packaging, catalog publication, and a new discovery mechanism are outside this feature unless separately specified.
- Existing public editor, runtime, protobuf, and registration boundaries remain authoritative. Any example-facing contract addition is versioned/documented according to the applicable existing contract and includes compatibility tests.
- The feature follows the existing project constitution, including focused tests, documented example contracts, generic registration validation, clear separation between authoring and execution, and explicit preservation of unresolved architecture decisions.

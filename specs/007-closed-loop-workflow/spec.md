# Feature Specification: Closed-Loop Order Fulfillment Workflow Example

**Feature Branch**: `007-closed-loop-workflow`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "Triển khai workflow example mới, yêu cầu - Tạo vòng lặp khép kín - Ví dụ gần với các workflow thực tế"; selected example: xử lý đơn hàng.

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

As a developer evaluating the example, they want to discover its stages, inspect the forward and recovery connections, run the workflow, and save or reopen the graph so they can adapt the pattern to another fulfillment process.

**Why this priority**: The example must teach editor and runtime integration, not only produce a precomputed order result.

**Independent Test**: Open the example, inspect the order path and exception loops, change a supported configuration, save and reopen the graph, and verify that the workflow remains intact.

**Acceptance Scenarios**:

1. **Given** the example is opened, **When** the user inspects the canvas and palette, **Then** they can identify order intake, inventory check, packing, shipment, delivery, inventory exception, and delivery retry stages.
2. **Given** the user changes a supported workflow configuration, **When** they save and reopen the graph, **Then** stage configuration, geometry, connections, and recovery loops are preserved.
3. **Given** the user selects a stage, **When** they inspect its properties, **Then** the available settings correspond to that stage's declared configuration.

### Edge Cases

- If an order has no items, the workflow rejects it with an actionable validation reason before inventory checking.
- If only some items are unavailable, the workflow identifies the unavailable items and does not claim that the entire order was packed.
- If a delivery retry is submitted while another retry for the same order is active, only one retry is accepted and the user receives a clear status.
- If delivery retries exceed the documented retry limit, the order enters a terminal delivery-failed state with its attempt history available for inspection.
- If an exception loop is disconnected or incorrectly configured, the workflow reports the configuration problem before execution and does not claim that recovery is available.
- If an order is reopened after an interrupted run, completed fulfillment states remain distinguishable from orders awaiting operator action.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The example MUST provide a deterministic order-fulfillment scenario with order intake, inventory checking, packing, shipment, delivery, inventory-exception, and delivery-retry stages.
- **FR-002**: The standard demonstration MUST run without external accounts, credentials, live carrier services, or non-deterministic data sources.
- **FR-003**: The workflow MUST validate order identity, destination, and item contents before fulfillment begins and MUST report invalid orders without stopping unrelated orders.
- **FR-004**: The workflow MUST check each ordered item for availability and MUST route an order with unavailable items to an inventory-exception outcome before packing.
- **FR-005**: The workflow MUST reserve the available items associated with an order before the order enters packing, and the result MUST be visible to the user.
- **FR-006**: The workflow MUST route a fulfillable order through packing, shipment, and delivery outcomes in the documented order.
- **FR-007**: Each order MUST retain a stable order identity, current fulfillment status, item summary, and relevant exception reason.
- **FR-008**: The workflow MUST expose a recovery path for inventory exceptions that accepts an updated stock condition and sends the order back through inventory checking.
- **FR-009**: The workflow MUST expose a recovery path for delivery exceptions that accepts corrected delivery instructions and sends the order back through shipment and delivery.
- **FR-010**: A successful recovery MUST produce exactly one final delivered outcome for the order and MUST NOT repeat already completed business steps unless the exception requires them.
- **FR-011**: The workflow MUST retain exception history, retry count, and the latest reason until the order succeeds or reaches a terminal failure state.
- **FR-012**: The workflow MUST define and demonstrate a finite delivery retry limit and MUST report when an order reaches that limit.
- **FR-013**: The workflow MUST report order-level and batch-level outcomes that a user can inspect after execution, including delivered, inventory exception, delivery exception, and terminal failure counts.
- **FR-014**: The example MUST allow users to discover and add its stages through the established public editor integration path.
- **FR-015**: The example MUST allow users to inspect stage configuration, edit supported values, and see connections representing both the forward fulfillment path and exception loops.
- **FR-016**: The example MUST preserve stage configuration, geometry, connections, and exception-loop structure when the graph is saved and reopened.
- **FR-017**: The example MUST detect a missing or invalid exception-loop connection before execution and provide an actionable diagnostic; it MUST NOT present a one-way order flow as a recoverable workflow.
- **FR-018**: The example documentation MUST include a repeatable quickstart, sample orders, expected fulfillment outcomes, an inventory-exception walkthrough, a delivery-retry walkthrough, and clear boundaries between editor authoring results and runtime execution results.
- **FR-019**: The example MUST include automated checks for the successful order path, unavailable inventory, successful inventory recovery, failed delivery, successful delivery retry, repeated delivery failure, retry-limit behavior, persistence, and invalid-loop diagnostics.
- **FR-020**: The feature MUST state its compatibility impact: it adds an example workflow and its example-facing component/configuration contracts without changing existing public runtime transport or editor contracts; any newly exposed example contract MUST be documented and tested.

### Key Entities

- **Customer Order**: A deterministic example order with stable identity, destination, item lines, and fulfillment status.
- **Order Item**: A product line with product identity, requested quantity, and availability/reservation result.
- **Fulfillment Run**: One execution of an order or order batch, including stage transitions and outcomes.
- **Inventory Exception**: An order that cannot proceed because one or more required items are unavailable, including affected items and recovery state.
- **Delivery Exception**: An order whose delivery attempt failed, including failure reason, corrected delivery instruction, and retry state.
- **Workflow Definition**: The graph stages, configuration, forward connections, exception connections, and persistence state that describe the example.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A new user can run the documented order-fulfillment example from a clean checkout and identify delivered and exception outcomes in under 10 minutes without external credentials.
- **SC-002**: For the standard deterministic order batch, 100% of orders are accounted for in exactly one current outcome: delivered, awaiting inventory action, awaiting delivery retry, or terminally failed.
- **SC-003**: At least 95% of users following the delivery-exception walkthrough can correct the delivery instruction and observe a successful retry on the first retry attempt.
- **SC-004**: A successful delivery retry produces exactly one delivered outcome for the recovered order and zero duplicate delivered outcomes for any order already delivered.
- **SC-005**: Every inventory and delivery exception shown in the demonstration includes an actionable reason, and 100% of retry-limit failures are visibly distinguishable from orders still awaiting action.
- **SC-006**: The persisted example can be saved and reopened with 100% preservation of its stages, connections, supported configuration values, and exception-loop structure in the automated persistence check.
- **SC-007**: The automated feature checks pass for successful fulfillment, inventory exception/recovery, delivery exception/retry, retry limit, persistence, and invalid-loop diagnostics before the example is marked ready.

## Assumptions

- The target audience is developers and integrators using `customize_example` to learn the editor/runtime integration pattern.
- The standard scenario uses deterministic synthetic orders, inventory, and delivery results so the example remains repeatable and offline-friendly.
- Delivery failure is simulated by the example data rather than connected to a live carrier service.
- The default delivery retry limit is a documented finite value chosen for demonstration; changing it is in scope only if exposed as a supported example configuration.
- An inventory recovery is represented by resubmitting the same stable order identity after the relevant stock becomes available.
- A delivery recovery is represented by resubmitting the same stable order identity with corrected delivery instructions.
- Existing public editor and runtime boundaries remain authoritative. Editor-side validation is advisory, while runtime execution and runtime outcomes remain the source of truth.
- Graph persistence is in scope for the example workflow definition; portable Graph Component packaging and catalog publication are outside this feature unless separately specified.
- The feature follows the existing project constitution, including focused tests, documented example contracts, and clear separation between authoring and execution.

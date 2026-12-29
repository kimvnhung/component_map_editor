# Data Model: Closed-Loop Order Fulfillment Workflow

## CustomerOrder

Represents one customer order moving through fulfillment.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `order_id` | string | yes | Stable, non-empty identity; repeated recovery submissions use the same identity. |
| `destination` | DeliveryAddress | yes | Must contain the fields required by the example's delivery validation. |
| `items` | list<OrderItem> | yes | Must contain at least one item; each item must have a product identity and positive quantity. |
| `status` | OrderStatus | yes | Current lifecycle state. |
| `retry_count` | integer | yes | Non-negative; incremented only for delivery recovery attempts. |
| `last_error` | string | no | Latest actionable inventory or delivery exception reason. |
| `history` | list<TransitionRecord> | yes | Ordered state transitions and reasons. |

## OrderItem

Represents one requested product line.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `product_id` | string | yes | Stable product identity. |
| `quantity` | integer | yes | Greater than zero. |
| `availability` | AvailabilityStatus | yes | Fixture-derived availability result. |
| `reserved_quantity` | integer | yes | Cannot exceed requested quantity; reservation is complete before packing. |

## DeliveryAddress

Represents the destination used by shipment and delivery.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `recipient` | string | yes | Non-empty. |
| `street` | string | yes | Non-empty. |
| `city` | string | yes | Non-empty. |
| `postal_code` | string | yes | Must satisfy the deterministic example validation rule. |
| `delivery_instruction` | string | no | May be corrected during delivery recovery. |

## FulfillmentRun

Represents one execution of an order or deterministic batch.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `run_id` | string | yes | Unique for each execution. |
| `orders` | list<CustomerOrder> | yes | Each order identity is unique within a run. |
| `started_at` | timestamp | yes | Runtime observation value. |
| `completed_at` | timestamp | no | Set when all orders have a terminal/current outcome. |
| `counts` | OutcomeCounts | yes | Counts reconcile with the current order states. |

## ExceptionState

Embedded in `CustomerOrder` history/current status rather than treated as a separate order identity.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `kind` | ExceptionKind | yes | `inventory` or `delivery`. |
| `reason_code` | string | yes | Stable diagnostic category. |
| `reason` | string | yes | Actionable user-facing explanation. |
| `affected_items` | list<string> | only inventory | Identifies unavailable products. |
| `attempt` | integer | yes | Delivery attempts are bounded by the configured limit. |
| `resolution` | string | no | Correction/resubmission details. |

## TransitionRecord

Captures a state transition for diagnosis and demonstration.

| Field | Type | Required | Rules |
|---|---|---:|---|
| `from_status` | OrderStatus | no | Empty for initial intake. |
| `to_status` | OrderStatus | yes | Must be a valid transition. |
| `reason` | string | no | Required for exception transitions. |
| `attempt` | integer | yes | Monotonic for delivery retries. |

## Enumerations

### OrderStatus

`received`, `validated`, `inventory_reserved`, `inventory_exception`, `packed`, `shipped`, `delivery_exception`, `delivered`, `delivery_failed_terminal`, `invalid`.

### AvailabilityStatus

`available`, `unavailable`, `reserved`.

### ExceptionKind

`inventory`, `delivery`.

## State transitions

### Normal path

`received → validated → inventory_reserved → packed → shipped → delivered`

### Inventory recovery loop

`received/validated → inventory_exception → validated → inventory_reserved`

The loop may re-enter only after the fixture indicates the missing stock is available. An order with invalid identity/destination/items remains `invalid` and cannot enter inventory checking.

### Delivery recovery loop

`shipped → delivery_exception → shipped → delivered`

The corrected delivery instruction must pass destination validation. A failed retry increments `retry_count`; when the finite retry limit is reached, the order transitions to `delivery_failed_terminal`.

## Invariants

- Every current order has exactly one status and exactly one current outcome category.
- An order with an inventory exception never enters `packed` until all required items are reserved.
- A delivery retry does not create a second delivered outcome for an order already marked `delivered`.
- A retry submission for an order with an active retry is rejected as a duplicate operation.
- Exception reasons are preserved in history; the latest reason is available on the current order.
- A closed-loop workflow definition must contain valid exception connections before runtime execution is accepted.

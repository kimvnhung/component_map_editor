# Order Fulfillment Example Contract

This contract defines the feature-facing integration surface. It extends `customize_example`; it does not replace the existing Editor/Core transport or general graph contracts.

## 1. Component types

The example registers these provider-backed component types through the existing extension path:

| Type | Role | Input | Outputs |
|---|---|---|---|
| `order/intake` | Load deterministic order fixture | none or trigger | `orders` |
| `order/inventory-check` | Validate items and reserve available stock | `orders` | `orders`, `inventory-exceptions` |
| `order/packing` | Pack a fully reserved order | `orders` | `orders` |
| `order/shipment` | Create a shipment attempt | `orders` | `orders` |
| `order/delivery` | Produce delivered or delivery-exception outcome | `orders` | `delivered`, `delivery-exceptions` |
| `order/inventory-recovery` | Apply fixture stock correction and resubmit | `inventory-exceptions` | `orders` |
| `order/delivery-retry` | Apply corrected delivery instruction and resubmit | `delivery-exceptions` | `orders` |
| `order/export` | Present terminal/current outcomes | order outcomes | `delivered`, `exceptions` |

Exact descriptor fields and property schemas must follow the existing component provider contract and remain versioned/documented.

## 2. Payload contract

The order payload is a versioned message contract owned by the Core runtime boundary. It must represent the entities in [data-model.md](../data-model.md), including:

- schema version;
- stable order identity;
- destination and delivery instruction;
- item lines with quantity, availability, and reservation result;
- current status;
- retry count;
- latest exception reason;
- transition/exception history.

The supported payload schema version is `1`. The payload must reject an unsupported batch or order schema version with `ORDER_PAYLOAD_INVALID` and a structured runtime failure. Required order fields are a stable non-empty `order_id`, a non-empty item list, product identity, positive quantity, complete destination, and per-item reservation results that never exceed requested quantity. Valid transitions are `received → validated → inventory_reserved → packed → shipped → delivered`, `validated → inventory_exception → validated`, and `shipped → delivery_exception → shipped`; terminal delivery failure closes the order. The implementation may choose the concrete protobuf message names and file organization during tasks, but it must not reuse an unrelated record payload in a way that loses order semantics.

## 3. Runtime behavior

- Runtime handlers own order state transitions and outcome emission.
- Editor validation may identify missing stages, ports, and loop connections, but Core remains authoritative before execution.
- Inventory exceptions emit an exception outcome that can connect to inventory recovery.
- Delivery exceptions emit an exception outcome that can connect to delivery retry.
- Recovery handlers preserve the stable order identity and history.
- Duplicate active retry submissions are rejected with an actionable diagnostic.
- Delivery retry count is bounded by the configured finite limit.
- An order already delivered cannot emit another delivered outcome.
- Runtime observations expose current counts and per-order status/reason data sufficient for the example UI and tests.

## 4. Authoring and persistence behavior

- QML discovers and creates stages through `EditorFacade`/`GraphEditorController`.
- Supported stage properties are exposed through schema providers.
- Connections, including both recovery loops, are created and mutated through published controller/facade APIs and remain undoable where existing APIs support undo.
- Save/reopen preserves stage identities, properties, geometry, connection output keys, and recovery-loop connections.
- Graph JSON persistence is not portable Graph Component package export.

## 5. Diagnostics

Required diagnostic categories include:

| Code | Meaning |
|---|---|
| `ORDER_PAYLOAD_INVALID` | Payload missing required data or unsupported schema version. |
| `ORDER_INVALID` | Order identity, destination, or item contents are invalid. |
| `ORDER_INVENTORY_UNAVAILABLE` | One or more required products are unavailable. |
| `ORDER_DELIVERY_FAILED` | Delivery attempt failed with an actionable reason. |
| `ORDER_DUPLICATE_RETRY` | A retry for the same order is already active. |
| `ORDER_RETRY_LIMIT_REACHED` | Delivery retry limit has been reached. |
| `ORDER_LOOP_INVALID` | Required inventory or delivery recovery connection is missing/incompatible. |

Diagnostics must identify the order where applicable and must distinguish editor advisory validation from Core execution failure.

## 6. Compatibility impact

This feature adds example-only component types, schemas, deterministic fixtures, runtime handlers, and an order payload contract. It must preserve existing `RuntimeService`, editor facade/controller, graph persistence, and current pipeline contracts. Existing sample-record behavior must remain covered by its current tests and must not be silently changed by the order example.

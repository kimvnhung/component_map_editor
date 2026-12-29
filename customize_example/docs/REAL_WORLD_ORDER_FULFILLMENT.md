# Closed-Loop Order Fulfillment Walkthrough

This example demonstrates a deterministic order workflow with two explicit recovery loops. It is an integration example, not a live warehouse or carrier integration.

## Forward path

```text
order/intake → order/inventory-check → order/packing → order/shipment → order/delivery → order/export
```

A valid order with available items is validated, reserved, packed, shipped, and delivered. The runtime result includes the stable order identity, item reservation result, current status, and transition history.

## Recovery loops

```text
inventory exception → inventory recovery → inventory check
 delivery exception → delivery retry → shipment → delivery
```

Inventory and delivery failures are separate outcomes. Inventory recovery applies a deterministic stock correction. Delivery retry applies corrected delivery instructions and is bounded by the documented retry limit.

## Fixtures

The deterministic fixture is [sample_orders.json](../src/fixtures/sample_orders.json):

- `O-1001`: available inventory, delivered.
- `O-1002`: unavailable inventory, inventory exception until stock correction.
- `O-1003`: first delivery attempt fails; corrected instruction can retry delivery.
- `O-1004`: repeated delivery failure used for retry-limit behavior.

## Boundary

Graph authoring and validation remain in the Editor. Order execution, state transitions, exception history, and runtime outcomes belong to Core. Editor validation is advisory and is not Core acceptance. Graph JSON save/reopen is authoring persistence and is not portable Graph Component package export.

## Verification

Build the example and focused runtime test:

```bash
cmake --build build/Desktop_Qt_6_9_1_Debug \
  --target cme_runtime_core customize_example_app tst_CustomizeExampleAuthoring tst_OrderFulfillmentRuntime \
  --parallel 4
ctest --test-dir build/Desktop_Qt_6_9_1_Debug --output-on-failure \
  -R 'tst_OrderFulfillmentRuntime|tst_CustomizeExampleAuthoring'
```

The focused runtime test verifies the available-order path, invalid-order diagnostics, inventory exception routing and recovery, successful delivery retry, duplicate retry protection, delivered/terminal resubmission rejection, and terminal retry-limit behavior. The editor test verifies the QML source contract and public facade path. Graph JSON save/reopen is authoring persistence only; it is not portable package export. Runtime state after interruption remains pending and requires explicit operator resubmission. The deterministic fixture does not claim live inventory or carrier integration.

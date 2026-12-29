# Quickstart: Closed-Loop Order Fulfillment Example

This guide validates the order-fulfillment example end to end. The feature contract is in [contracts/order-fulfillment-contract.md](contracts/order-fulfillment-contract.md), the editor boundary is in [contracts/editor-integration-contract.md](contracts/editor-integration-contract.md), and the entities/state transitions are in [data-model.md](data-model.md).

## Prerequisites

- Qt 6.5 or newer with the project's required QML modules
- CMake 3.21 or newer
- C++17 compiler
- Protobuf, gRPC, SQLite3, and other repository dependencies
- Core runtime built and running for deployment/execution checks

## Configure and build

From the repository root:

```bash
cmake -S . -B build/closed-loop-order \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6 \
  -DCME_BUILD_EXAMPLES=ON \
  -DCME_BUILD_TESTS=ON \
  -DCME_BUILD_RUNTIME=ON
cmake --build build/closed-loop-order
```

The build must include `customize_example_app`, the Core runtime server, and the focused order/example test targets. In the repository's Qt Desktop debug build, the targets are `cme_runtime_core`, `customize_example_app`, `tst_CustomizeExampleAuthoring`, and `tst_OrderFulfillmentRuntime`.

## Run focused automated validation

```bash
ctest --test-dir build/closed-loop-order --output-on-failure \
  -R 'tst_CustomizeExampleAuthoring|tst_OrderFulfillment|tst_Runtime.*'
```

The focused checks must cover the deterministic fixture cases for available, unavailable, inventory recovery, first-delivery failure, successful retry, repeated failure, delivered resubmission, terminal failure, and interrupted pending state.

The focused checks must cover:

1. A fully available order reaches `delivered` through intake, inventory reservation, packing, shipment, and delivery.
2. An order with unavailable inventory enters `inventory_exception` and does not reach packing.
3. Making inventory available and resubmitting the same order returns it to inventory checking and then continues to delivery.
4. A simulated delivery failure enters `delivery_exception` with a reason and attempt count.
5. Corrected delivery instructions allow one successful delivery retry.
6. Repeated delivery failure increments history and reaches the terminal retry limit.
7. Duplicate active retry submission is rejected; a delivered order cannot produce a duplicate delivered result.
8. Save/reopen preserves the complete graph and both exception loops.
9. Removing or misconfiguring a loop produces `ORDER_LOOP_INVALID` before execution.

## Run the example

1. Start the Core runtime using the repository's supported runtime-server command and loopback address.
2. Start `customize_example_app` from the configured build.
3. Confirm that the palette contains the order stages listed in [order-fulfillment-contract.md](contracts/order-fulfillment-contract.md).
4. Load or create the default order graph through the example's public facade/controller path.
5. Confirm the canvas shows the forward path and both recovery loops:
   - inventory exception → inventory recovery → inventory check;
   - delivery exception → delivery retry → shipment.
6. Run the deterministic available-order fixture. Expected result: the order is delivered and the output includes its identity, item summary, and stage history.
7. Run the unavailable-inventory fixture. Expected result: the order is in inventory exception with affected product identities and does not appear as packed or shipped.
8. Apply the documented stock correction and retry. Expected result: the same order identity continues through reservation, packing, shipment, and delivery.
9. Run the failed-delivery fixture. Expected result: the order is in delivery exception with a reason and retry count.
10. Correct the delivery instruction and retry. Expected result: exactly one delivered outcome for that order, with the prior exception retained in history.
11. Repeat failed delivery until the documented retry limit. Expected result: terminal delivery failure is visible and no further retry is accepted.
12. Save and reopen the graph. Expected result: stage properties, geometry, forward connections, and both loops are preserved.
13. Remove one loop connection and attempt execution. Expected result: actionable `ORDER_LOOP_INVALID` diagnostic and no runtime success claim.

## Verification record

Validated on 2026-12-29 using the existing Conan-backed configuration in `build/workflow-boundary-example`:

```bash
cmake --build build/workflow-boundary-example --target customize_example_runtime customize_example_app tst_CustomizeExampleAuthoring tst_OrderFulfillmentRuntime -j2
ctest --test-dir build/workflow-boundary-example --output-on-failure
```

Result: 44/44 configured tests passed, including the order runtime, authoring, QML cutover, persistence, route, and generic boundary tests. `git diff --check` also passed. A fresh configure using only the system CMake package lookup was not available because this environment lacks `protobufConfig.cmake`; the existing Conan-backed build was used instead.

## Boundary reminders

- Editor validation is advisory; Core runtime acceptance and execution outcomes are authoritative.
- Graph JSON save/reopen is authoring persistence, not portable Graph Component package export.
- Inventory and delivery are deterministic fixture simulations; this quickstart does not claim integration with a live warehouse or carrier.
- Any rendered UI limitation or unverified interaction must be recorded here rather than claimed as passed.

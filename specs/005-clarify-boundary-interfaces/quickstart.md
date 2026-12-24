# Quickstart: Validate Editor–Core–Example Interfaces

This guide validates the public boundary without relying on private implementation details.

## Prerequisites

- Qt 6.5 or newer
- CMake 3.21 or newer
- C++17 compiler
- Protobuf and gRPC packages discoverable by CMake
- Project dependencies, including SQLite3

See the contract references:

- [Editor contract](contracts/editor-contract.md)
- [Core runtime contract](contracts/core-runtime-contract.md)
- [Example integration contract](contracts/example-integration-contract.md)
- [Boundary data model](data-model.md)

## Configure and build libraries, example, and tests

```bash
cmake -S . -B build/interface-contracts \
  -DCMAKE_PREFIX_PATH=/path/to/Qt6 \
  -DCME_BUILD_EXAMPLES=ON \
  -DCME_BUILD_TESTS=ON \
  -DCME_BUILD_RUNTIME=ON
cmake --build build/interface-contracts
```

Expected result: editor, runtime, protobuf, `customize_example`, and test targets build successfully.

## Run focused contract tests

```bash
ctest --test-dir build/interface-contracts --output-on-failure
```

At minimum, verify the tests covering:

- `tst_EditorFacadeContract`
- `tst_CustomizeExampleAuthoring`
- runtime client/control/query contract tests
- protobuf or compatibility contract tests

Expected result: authoring uses the facade/controller, schema metadata is available to QML, and runtime contract failures expose actionable diagnostics.

## Validate the example integration

1. Start the Core runtime target from the build directory using the project’s supported runtime startup command.
2. Start `customize_example`.
3. Confirm that the QML application exposes the Editor facade and runtime manager.
4. Create or modify a representative graph through the UI.
5. Confirm that catalog/runtime status is observable and that Core, not Editor-only validation, determines execution acceptance.
6. Stop or make Core unavailable.
7. Use a runtime control in the example and confirm a visible disconnected/error state.
8. Reconnect Core and confirm that the current full snapshot is obtained before new updates are consumed.

Expected result: the connected path demonstrates Editor-to-Core communication; the unavailable path fails clearly without implying that Editor can execute a graph independently.

## Validate contract-version behavior

Use the supported contract test fixture or a controlled client/runtime configuration with an unsupported protocol version. Attempt to connect Editor to Core.

Expected result: connection is rejected with an actionable diagnostic. The integration does not silently downgrade, automatically convert, or continue with reduced behavior.

## Review open decisions

Before implementation approval, confirm that documentation and tests do not silently settle these constitutionally open topics:

- component discovery source;
- schema format/versioning outside Graph Component package contracts;
- catalog-loading and execution threading/process model;
- behavior when a catalog component is removed;
- payload contract and duplicate output-key rules.

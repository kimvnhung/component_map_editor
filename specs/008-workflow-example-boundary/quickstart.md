# Quickstart: Validate the Workflow Example Boundary

This guide validates ownership, dependency direction, generic registration, and preserved example behavior. Run all build checks from fresh build directories.

## Prerequisites

- Qt 6.5 or newer
- CMake 3.21 or newer
- C++17 compiler
- Protobuf, gRPC, SQLite3, and project dependencies

## 1. Clean library-only build

```bash
rm -rf build/workflow-boundary-libraries
cmake -S . -B build/workflow-boundary-libraries \
  -DCME_BUILD_EXAMPLES=OFF \
  -DCME_BUILD_TESTS=ON \
  -DCME_BUILD_RUNTIME=OFF
cmake --build build/workflow-boundary-libraries
ctest --test-dir build/workflow-boundary-libraries --output-on-failure
```

Expected result: generic Core and Editor libraries and their generic tests build without workflow sample providers, handlers, fixtures, manifests, or order/pipeline definitions.

## 2. Check target ownership and dependencies

Inspect the source manifests and link dependencies:

```bash
grep -nE 'sample_pack|Workflow|OrderFulfillment|RecordPipeline|BuiltinFactory|order_fulfillment|pipeline_record|customize_example' \
  component_map_editor/CMakeLists.txt component_map_runtime/CMakeLists.txt
cmake --build build/workflow-boundary-libraries --target help
```

Expected result: the library manifests contain no forbidden workflow/example entries. A boundary-check script/test should fail if any classified application-owned path is reintroduced.

Inspect the generated graph in a build configured with examples:

```bash
cmake -S . -B build/workflow-boundary-example \
  -DCME_BUILD_EXAMPLES=ON \
  -DCME_BUILD_TESTS=ON \
  -DCME_BUILD_RUNTIME=ON
cmake --graphviz=build/workflow-boundary-example/dependencies.dot \
  build/workflow-boundary-example
```

Expected result: example targets depend on Core/Editor; Core/Editor do not depend on `customize_example` or example-only targets.

## 3. Build and test the example

```bash
cmake --build build/workflow-boundary-example --target customize_example_app
cmake --build build/workflow-boundary-example --target <example-runtime-target>
ctest --test-dir build/workflow-boundary-example --output-on-failure
```

Expected result: moved providers, manifests, fixtures, domain protobufs, and runtime handlers compile and link through example-owned targets. Focused authoring and order/pipeline runtime tests pass.

## 4. Generic registration proof

Run the generic registration contract tests from the library-only build. The test must register a non-workflow component/process with:

- a stable identity and version;
- descriptor and input/output contracts;
- an application-owned factory/handler;
- a runtime context/emitter lifecycle;
- generic Editor metadata/schema/validation providers.

Expected result: registration, duplicate/incomplete validation, handler creation, output emission, and diagnostics work without linking workflow-example implementations.

See [generic-registration.md](contracts/generic-registration.md) for the contract and [data-model.md](data-model.md) for entities and ownership.

## 5. Migration validation

Search consumers of moved implementation headers:

```bash
grep -RInE 'SampleExtensionPack|Sample[A-Za-z]+Provider|BuiltinFactoryExtension|RecordPipelineExtension|OrderFulfillmentExtension' \
  --exclude-dir=build .
```

Expected result: only example-owned sources/tests include moved implementation headers, or the consumer has an explicit migration note to generic public contracts.

## 6. Acceptance checklist

- [ ] Clean library-only build succeeds.
- [ ] No workflow/example artifacts appear in Core or Editor target manifests.
- [ ] Dependency graph has one-way application-to-library direction.
- [ ] Generic registration tests pass without example implementation linkage.
- [ ] Example authoring, validation, persistence, runtime, diagnostics, and observation tests pass.
- [ ] Migration notes cover moved implementation headers and protobuf ownership.

# Implementation Plan: Move Workflow Example Sources Out of Core and Editor Libraries

**Branch**: `008-workflow-example-boundary` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/008-workflow-example-boundary/spec.md`

## Summary

Relocate workflow-example implementations from `cme_editor_core` and `cme_runtime_core` into the `customize_example` application boundary while preserving behavior through the existing generic Editor and runtime registration contracts. Remove sample providers, workflow validators, example runtime extensions, and example-only protobuf dependencies from generic library target manifests. Add an example-owned runtime composition for moved handlers, split domain protobuf ownership where required, migrate affected tests, and add clean-build/dependency-boundary verification.

## Technical Context

**Language/Version**: C++17; Qt 6.5+ / QML

**Primary Dependencies**: CMake 3.21+, Qt Core/Quick, Protobuf, gRPC, SQLite3, existing `cme_editor_core`, `cme_editor_ui_module`, and `cme_runtime_core` targets

**Storage**: Existing SQLite runtime persistence and graph component package store; example JSON fixtures remain application-owned

**Testing**: CTest, Qt Test, existing Editor/Core contract tests, example authoring tests, runtime extension tests, clean-build and CMake dependency/source-manifest checks

**Target Platform**: Desktop platforms supported by the existing Qt/CMake project; runtime may run as a separate background process over loopback gRPC

**Project Type**: Embeddable C++/Qt/QML libraries with example desktop application and optional runtime executable

**Performance Goals**: No intentional runtime performance change; preserve current authoring and runtime behavior while removing example code from generic library builds

**Constraints**: Core and Editor must remain domain-neutral; no Qt Widgets dependency; generic runtime server must not hard-code example handlers; clean builds must not rely on stale generated or cached artifacts; public generic contracts and protobuf compatibility must be stated and tested for any change

**Scale/Scope**: One repository-wide ownership refactor covering sample Editor pack, workflow validators, factory/pipeline/order runtime extensions, domain protobuf target ownership, example manifests/fixtures, build wiring, and affected tests/docs

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle / gate | Status | Evidence / plan |
|---|---|---|
| I. Explicit Core Runtime and Editor Boundaries | PASS | Core/Editor retain generic registries, lifecycle, validation, orchestration, and authoring infrastructure; workflow/business implementations move to application-owned targets. |
| II. Graph Integrity and Schema-Driven Editing | PASS | Existing provider and schema contracts remain unchanged; moved providers continue to drive authoring and validation through registration. |
| III. Independent Runtime and Protobuf/gRPC Communication | PASS | Runtime remains independently executable; generic server stays domain-neutral and example runtime composition registers domain handlers. Domain protobuf ownership is made explicit without redesigning wire contracts. |
| IV. Observable Runtime and Reconnect | PASS | Runtime service, deployment, persistence, diagnostics, catalog, and transport infrastructure remain in Core; example handlers use the existing lifecycle and diagnostic paths. |
| V. Compatible Public Contracts and Integration | PASS | Existing generic registration contracts are retained; moved implementation headers are treated as application-owned with migration notes and focused integration tests. |
| Library/application boundary | PASS | No Core/Editor target may depend on `customize_example`, example manifests, fixtures, workflow identifiers, or domain-only protobufs. |
| Quality gates | PASS | Plan includes generic registration tests, example integration tests, clean library-only build, dependency graph scan, source inventory, and migration documentation. |

No constitution violation requires a complexity exception. An example-owned runtime composition is necessary because the GUI example and independently launched runtime server are separate processes; a generic plugin/discovery system is explicitly out of scope.

## Project Structure

### Documentation (this feature)

```text
specs/008-workflow-example-boundary/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── library-boundary.md
│   ├── generic-registration.md
│   └── example-integration.md
└── tasks.md                    # created later by /speckit-tasks
```

### Source Code (repository root)

```text
component_map_editor/
├── CMakeLists.txt              # remove sample_pack from cme_editor_core manifests
├── extensions/contracts/       # retain generic public Editor contracts
├── extensions/runtime/         # retain generic registries/loaders/adapters
└── extensions/sample_pack/     # relocate implementation to example ownership

component_map_runtime/
├── CMakeLists.txt              # retain generic runtime sources only
├── main.cpp                    # generic server no longer registers example packs
├── include/component_map_runtime/ # retain generic runtime headers
└── src/                        # retain generic runtime sources

customize_example/
├── CMakeLists.txt              # own moved providers and example runtime composition
├── main.cpp                    # register application-owned Editor providers
├── src/extensions/             # own sample/workflow providers and manifests
├── src/fixtures/                # own example data
└── runtime/ or extensions/runtime/ # own moved runtime handlers and registration entry point

proto/
├── CMakeLists.txt              # separate generic and example/domain protobuf inputs
├── runtime/                    # retain generic runtime protobufs
├── order_fulfillment.proto     # move to explicit example/domain target
└── pipeline_record.proto       # move to explicit example/domain target

tests/
├── generic contract tests      # link only generic libraries and test doubles
├── example integration tests   # link example-owned providers/handlers explicitly
└── boundary checks              # reject forbidden source paths/identifiers in library targets
```

**Structure Decision**: Keep reusable contracts/infrastructure in the existing Core and Editor libraries. Place domain implementations under `customize_example` or an explicitly named example-owned extension/runtime target. Use a separate example runtime executable/composition rather than contaminating the generic runtime server or relying on GUI-process linkage.

## Implementation Phases

### Phase 0: Inventory and classification

1. Record every candidate source, generated contract, manifest, fixture, rule file, example document, and test include.
2. Classify `component_map_editor/extensions/sample_pack/**` as application-owned; retain only `extensions/contracts/**` and domain-neutral `extensions/runtime/**` in `cme_editor_core`.
3. Classify `BuiltinFactoryExtension`, `RecordPipelineExtension`, and `OrderFulfillmentExtension` as application-owned; retain registry, handler, context, engine, catalog, persistence, deployment, and transport infrastructure in `cme_runtime_core`.
4. Confirm direct consumers of moved headers with repository-wide search and document migration impact.
5. Confirm whether `order_fulfillment.proto` and `pipeline_record.proto` are included by the generic proto target and define the target split accordingly.

### Phase 1: Move Editor example ownership

1. Relocate sample provider and built-in workflow validation sources under `customize_example` or a dedicated example Editor extension target.
2. Move sample workflow manifests and update example manifest copying/packaging.
3. Remove all moved headers/sources from `component_map_editor/CMakeLists.txt`.
4. Update include paths and example registration so providers are created and registered through `IComponentTypeProvider`, `IPropertySchemaProvider`, `IConnectionPolicyProvider`, `IValidationProvider`, action, execution-semantics, extension-pack, and registry contracts.
5. Ensure no generic Editor source contains sample workflow identifiers or references example-only headers.

### Phase 2: Move runtime example ownership

1. Relocate factory, record-pipeline, and order fulfillment headers/sources to an example-owned runtime extension target.
2. Split domain protobuf generation/ownership from generic protobufs and link moved handlers to the explicit domain target.
3. Remove moved runtime files from `component_map_runtime/CMakeLists.txt` and remove their includes/registrations from the generic `component_map_runtime/main.cpp`.
4. Add an example-owned runtime executable or registration composition that links `cme_runtime_core`, domain protobufs, and moved extension sources, then registers packs before catalog/server startup.
5. Preserve the generic runtime server as a domain-neutral executable with only generic infrastructure and registration entry points.

### Phase 3: Migrate tests and dependencies

1. Move or retarget sample-pack, factory, pipeline, and order-specific tests to example-owned test targets.
2. Keep generic contract tests linked only to Core/Editor libraries and local generic doubles; replace accidental sample implementation dependencies where tests are intended to validate generic behavior.
3. Add a generic registration test covering descriptor completeness, duplicate rejection, handler creation, context/emitter lifecycle, output, and diagnostics.
4. Add a boundary test/script that fails when forbidden sample paths, domain identifiers, fixtures, or implementation headers appear in Core/Editor target manifests or link dependencies.
5. Verify focused example authoring, validation, persistence, runtime execution, diagnostics, and observation tests still pass.

### Phase 4: Documentation and clean verification

1. Publish the source ownership inventory and dependency direction in feature documentation and example migration notes.
2. Document compatibility impact for direct consumers of moved implementation headers and domain protobufs.
3. Run the clean library-only and example-enabled procedures in [quickstart.md](quickstart.md).
4. Inspect the generated dependency graph for one-way application-to-library dependencies.
5. Re-run constitution checks and record that generic registration works without modifying Core or Editor sources.

## Files and target changes

### Remove from generic Editor target

- `component_map_editor/extensions/sample_pack/SampleActionProvider.{h,cpp}`
- `SampleComponentTypeProvider.{h,cpp}`
- `SampleConnectionPolicyProvider.{h,cpp}`
- `SampleExecutionSemanticsProvider.{h,cpp}`
- `SampleExtensionPack.{h,cpp}`
- `SamplePropertySchemaProvider.{h,cpp}`
- `SampleValidationProvider.{h,cpp}`
- `built_in_validation_providers/WorkflowConnectionValidationProvider.{h,cpp}`
- `WorkflowStructureValidationProvider.{h,cpp}`
- `WorkflowTopologyValidationProvider.{h,cpp}`
- `WorkflowValidationProvider.{h,cpp}`

### Remove from generic runtime target

- `component_map_runtime/include/component_map_runtime/BuiltinFactoryExtension.h` and `src/BuiltinFactoryExtension.cpp`
- `RecordPipelineExtension.{h,cpp}`
- `OrderFulfillmentExtension.{h,cpp}`
- direct example registration from `component_map_runtime/main.cpp`

### Retain in generic libraries

- Editor contracts, builders, registries, loaders, rule infrastructure, template adapters, models, graph services, and QML modules that do not encode workflow behavior.
- Runtime handler/registry/context/emitter contracts, engine, service, deployment, persistence, catalog, package store/resolver, discovery, transport, and generic protobufs.

## Non-goals

- No redesign of generic Editor or runtime registration APIs unless inventory proves an existing contract cannot support the example.
- No new general-purpose plugin/discovery/transport framework.
- No change to workflow user-facing behavior, order business rules, pipeline semantics, or generic protobuf wire semantics.
- No promotion of moved workflow implementation classes to reusable library APIs.
- No unrelated cleanup of existing tests or architecture outside the ownership boundary.

## Complexity Tracking

No constitution violations are introduced. The only additional composition is an example-owned runtime executable/target, required because the current generic runtime server is a separate process from `customize_example_app` and currently hard-codes example registrations. A direct move into the GUI target or a compile flag would not preserve independent runtime startup or the required dependency direction.

## Post-design Constitution Re-check

- Core and Editor remain domain-neutral: **PASS**.
- Generic process/provider registration remains public and independently testable: **PASS**.
- Runtime remains independently operable and observable: **PASS**.
- Domain protobuf ownership and compatibility are explicit: **PASS**.
- Example behavior is tested at application layer: **PASS**.
- Clean-build and dependency-graph evidence is specified: **PASS**.

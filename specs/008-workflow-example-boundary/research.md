# Research: Workflow Example Library Boundary

## Decision 1: Treat the workflow sample pack as application-owned

**Decision**: Move the complete `component_map_editor/extensions/sample_pack/` implementation, including its manifests and built-in workflow validation providers, out of `cme_editor_core`. Place it under `customize_example/src/extensions/` or an explicitly example-owned extension target and register it through the existing public Editor contracts.

**Rationale**: The providers return workflow identifiers such as `sample.workflow`, define workflow-specific component types and schemas, and encode business-oriented validation. The constitution explicitly forbids process, workflow, business logic, fixtures, and example providers in Core or Editor libraries.

**Alternatives considered**:
- Keep the files in `cme_editor_core` behind a build flag: rejected because the library target still owns domain code and a default/dirty build can reintroduce the dependency.
- Keep the pack as a generic reference implementation: rejected because its identifiers, schemas, execution semantics, and validation rules are specific to the sample workflow.
- Move only the provider files while retaining the pack or manifests in the library: rejected because this preserves a reverse ownership dependency and incomplete registration.

## Decision 2: Move built-in runtime extensions to an example-owned runtime composition

**Decision**: Remove `BuiltinFactoryExtension`, `RecordPipelineExtension`, and `OrderFulfillmentExtension` implementation sources from `cme_runtime_core`. Retain only generic runtime contracts and infrastructure in that library. Build the moved extensions in an example-owned runtime extension target and use an example-specific runtime executable/composition to register them.

**Rationale**: The extensions hard-code component IDs, dataset IDs, protobuf payloads, business statuses, retry rules, and example factories. `component_map_runtime/main.cpp` currently registers them directly, so simply moving source files without moving registration would break or contaminate the generic runtime server.

**Alternatives considered**:
- Leave the files in `cme_runtime_core`: rejected by the library boundary requirement.
- Make the generic runtime server discover example handlers implicitly: rejected because it hides application ownership and creates an untracked plugin/transport design.
- Link the GUI example directly to runtime handlers: rejected because the GUI and runtime server are separate processes and the example GUI does not own the background server lifecycle.

## Decision 3: Separate domain protobufs from generic protobufs

**Decision**: Keep generic runtime/editor protobufs in `cme_proto`, and introduce an explicit example/domain protobuf target for `order_fulfillment.proto` and `pipeline_record.proto` if they are currently included by the recursive proto target. Moved runtime extensions link the domain target directly.

**Rationale**: Domain protobufs currently enter the generic dependency surface through the recursive `proto/CMakeLists.txt` collection and public links. That makes the library appear to provide order/pipeline data contracts even when no example is enabled.

**Alternatives considered**:
- Leave all `.proto` files in one target: rejected because Core/Editor then transitively expose example-only generated headers and data contracts.
- Copy generated headers into the example manually: rejected because it duplicates generation and obscures compatibility ownership.
- Redesign the protobuf contracts: rejected; this feature only changes ownership and target boundaries.

## Decision 4: Preserve generic registration contracts as the only integration surface

**Decision**: Use existing generic contracts for both sides of the boundary: `IComponentTypeProvider`, `IPropertySchemaProvider`, `IConnectionPolicyProvider`, `IValidationProvider`, action and execution-semantics providers, extension-pack builders/registry, and runtime `RuntimeExtensionPack`/handler registry/factory/context/emitter contracts.

**Rationale**: These contracts already express the constitution-required integration path. The refactor should remove domain implementations from libraries, not redesign generic APIs or add a second registration/transport mechanism.

**Alternatives considered**:
- Add workflow-specific APIs to Core or Editor: rejected as a direct violation of domain neutrality.
- Add a parallel plugin or transport layer: rejected as unnecessary scope and a compatibility risk.
- Expose implementation classes as new public library APIs: rejected; moved implementation headers remain application-owned unless a consumer needs a generic contract migration.

## Decision 5: Use clean-build and dependency-graph checks as boundary evidence

**Decision**: Verify with a fresh build configured with examples disabled, inspect CMake source manifests and target links, and run a separate example-enabled build for application tests. Add a boundary check that searches library manifests and target properties for classified example paths/names.

**Rationale**: Existing build directories and generated artifacts can make an invalid ownership boundary appear to work. Source-manifest and dependency checks directly prove the invariant.

**Alternatives considered**:
- Rely only on the normal test suite: rejected because tests can compile example sources directly and hide target contamination.
- Rely only on a clean build: rejected because a build can succeed while still listing forbidden sources; manifest checks make the rule explicit.
- Rely on grep without a clean build: rejected because it does not validate linkability and generated dependencies.

## Source inventory and classification

| Artifact group | Current target/path | Classification | Destination/decision |
|---|---|---|---|
| `extensions/sample_pack/Sample*Provider.{h,cpp}` | `cme_editor_core`, `component_map_editor/extensions/sample_pack` | Application-owned workflow providers | `customize_example/src/extensions/sample_pack` or an example-owned editor extension target |
| `extensions/sample_pack/SampleExtensionPack.{h,cpp}` | `cme_editor_core` | Application-owned workflow pack | Same example-owned extension target |
| `extensions/sample_pack/built_in_validation_providers/Workflow*` | `cme_editor_core` | Application-owned workflow validation | Same example-owned extension target |
| `extensions/sample_pack/manifest.sample.workflow*.json` | Sample pack directory | Application-owned manifests | Example manifest directory and packaging |
| `BuiltinFactoryExtension.{h,cpp}` | `cme_runtime_core` and generic runtime server | Example/factory extension | Example-owned runtime extension target |
| `RecordPipelineExtension.{h,cpp}` | `cme_runtime_core` and generic runtime server | Application-owned pipeline handler | Example-owned runtime extension target |
| `OrderFulfillmentExtension.{h,cpp}` | `cme_runtime_core` and generic runtime server | Application-owned order handler | Example-owned runtime extension target |
| `proto/order_fulfillment.proto` | Recursive `cme_proto` input | Application-owned domain contract | Example/domain protobuf target |
| `proto/pipeline_record.proto` | Recursive `cme_proto` input | Application-owned domain contract | Example/domain protobuf target |
| `customize_example/src/extensions/providers/**` | Example target/tests | Application-owned providers | Retain in example; make target ownership explicit |
| `customize_example/src/fixtures/**`, manifests, example docs | Example target/docs | Application-owned assets | Retain under example boundary |
| `extensions/contracts/**`, `extensions/runtime/**` | `cme_editor_core` | Generic infrastructure/contracts | Retain in Editor library |
| Runtime registry, service, engine, catalog, persistence, transport | `cme_runtime_core` | Generic infrastructure/contracts | Retain in Core library |

## Open decision resolved for this plan

The independently launched generic runtime server cannot register example handlers after the move without an application-owned composition. This plan therefore creates or repurposes an example-owned runtime executable/target for the workflow demonstration. The generic `cme_runtime_server` remains domain-neutral and receives only generic registrations; the example runtime process supplies the moved packs. If product requirements later require a generic server to load arbitrary external packs, that is a separate plugin/discovery feature, not part of this refactor.

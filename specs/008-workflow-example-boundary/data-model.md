# Data Model: Ownership and Registration Boundary

This feature changes source ownership and dependency relationships. It does not make order or pipeline business data generic library data.

## Library-generic entities

### Core process definition

- **Identity**: stable component/process type identifier and version.
- **Descriptor**: generic title, category, status, trust, execution mode, ports, and contract version.
- **Contracts**: input/output message types and output keys.
- **Factory/handler binding**: application-supplied factory or handler identifier.
- **Validation**: generic completeness and duplicate checks before registration.

### Runtime handler context

- **Handler**: application-created implementation invoked by the generic runtime.
- **Runtime context**: component identity, properties, state, and structured failure reporting.
- **Emitter**: generic output-event emission facility.
- **Lifecycle result**: output events, persisted state, diagnostics, and failure status.

### Editor component metadata

- **Component type provider**: type identifiers and descriptors used by palette/authoring.
- **Property schema provider**: schema fields, defaults, validation, and presentation metadata.
- **Connection policy provider**: compatible source/target and connection rules.
- **Validation provider**: generic graph diagnostics.
- **Action/execution provider**: application-supplied authoring actions and execution semantics.
- **Extension pack/manifest**: versioned grouping and capability declaration for providers.

## Application-owned entities

### Workflow extension pack

- **Contents**: sample component metadata, connection policy, property schemas, actions, execution semantics, workflow validators, and workflow manifest.
- **Ownership**: `customize_example` or an example-owned extension target.
- **Integration**: registers through generic Editor extension contracts.

### Pipeline runtime extension

- **Contents**: pipeline component definitions, pipeline handler factories, and `RecordBatch` payload behavior.
- **Ownership**: example runtime target.
- **Integration**: registers a `RuntimeExtensionPack` with generic `RuntimeHandlerRegistry`.

### Order fulfillment runtime extension

- **Contents**: order component definitions, order handler factories, status transitions, retry behavior, and order payload handling.
- **Ownership**: example runtime target.
- **Integration**: registers through generic runtime factory/context/emitter contracts.

### Domain protobuf contract

- **Order payload**: `OrderBatch`, `CustomerOrder`, `OrderItem`, status, availability, delivery, and transition records.
- **Pipeline payload**: `RecordBatch` and record-specific messages.
- **Ownership**: application/domain protocol target; not transitively exported by generic Editor/Core libraries.

### Example fixture and manifest

- **Fixtures**: sample orders and records used by the demonstration.
- **Manifests/rules**: example extension declarations and rule files.
- **Documentation**: example-specific workflow and runtime usage guides.

## Source Ownership Inventory

| Artifact | Current path/target | Classification | Destination | Public contract used | Compatibility impact |
|---|---|---|---|---|---|
| Sample providers | `component_map_editor/extensions/sample_pack`, `cme_editor_core` | Application-owned | `customize_example/src/extensions/sample_pack` | Editor provider interfaces and registry | Direct includes become application-owned; generic consumers unaffected |
| Workflow validation providers | `component_map_editor/extensions/sample_pack/built_in_validation_providers`, `cme_editor_core` | Application-owned | Example extension target | `IValidationProvider` | Consumers must use their own provider or example target |
| Sample manifests | `component_map_editor/extensions/sample_pack` | Application-owned | Example manifest packaging | Extension manifest contract | No generic library packaging |
| Factory extension | `component_map_runtime/{include,src}/BuiltinFactoryExtension.*` | Application-owned | Example runtime extension target | Runtime extension pack/registry | Direct header consumers need migration |
| Pipeline extension | `component_map_runtime/{include,src}/RecordPipelineExtension.*` | Application-owned | Example runtime extension target | Runtime handler/factory/context/emitter | Pipeline implementation no longer part of Core |
| Order extension | `component_map_runtime/{include,src}/OrderFulfillmentExtension.*` | Application-owned | Example runtime extension target | Runtime handler/factory/context/emitter | Order implementation and header move out of Core |
| Domain protobufs | `proto/order_fulfillment.proto`, `proto/pipeline_record.proto` | Application-owned | Domain protobuf target | Protobuf wire contract | Generic `cme_proto` surface is narrowed |
| Generic extension contracts | `component_map_editor/extensions/contracts/**` | Library-generic | `cme_editor_core` | Public Editor contracts | Must remain source-compatible |
| Generic extension runtime | `component_map_editor/extensions/runtime/**` | Library-generic | `cme_editor_core` | Registries/loaders/adapters | Must not reference example identifiers |
| Runtime orchestration | `component_map_runtime` generic sources | Library-generic | `cme_runtime_core` | Runtime service/registry/engine | Must remain usable without examples |

## Dependency relationships

```text
customize_example application/editor target ──> cme_editor_ui_module ──> cme_editor_core
customize_example example runtime target ──> cme_runtime_core
customize_example example runtime target ──> example/domain protobuf target
cme_editor_core ──X─> customize_example
cme_runtime_core ──X─> customize_example
cme_editor_core ──X─> example/domain protobuf target
```

## Registration flow

1. The application constructs a generic process descriptor or Editor provider/extension pack.
2. The application registers it through the public registry/builder contract.
3. Core/Editor validate identity, versions, completeness, and duplicates.
4. Core stores generic definitions and creates the application-owned runtime handler when execution begins.
5. Runtime supplies context and emitter; the handler emits generic outputs or structured diagnostics.
6. Editor uses registered metadata, schemas, policies, actions, and validation to drive authoring without workflow identifiers in library code.

## Boundary invariants

- No workflow-specific source, fixture, manifest, domain protobuf, or identifier is listed in Core or Editor library manifests.
- Core and Editor do not link to `customize_example` or example-only targets.
- Generic registration and lifecycle contracts remain usable by a minimal non-workflow application.
- Example tests may compile/link example sources, but generic library contract tests do not obtain behavior by linking the sample implementation.
- The generic runtime server does not silently register example handlers.

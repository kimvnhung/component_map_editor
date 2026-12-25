# Editor–Core–Example Interface Reference

This is the canonical integration reference for embedding the Component Map Editor library, connecting it to the independent Core runtime, and customizing `customize_example`.

- [Editor contract](../specs/005-clarify-boundary-interfaces/contracts/editor-contract.md)
- [Core runtime contract](../specs/005-clarify-boundary-interfaces/contracts/core-runtime-contract.md)
- [Example integration contract](../specs/005-clarify-boundary-interfaces/contracts/example-integration-contract.md)
- [Boundary data model](../specs/005-clarify-boundary-interfaces/data-model.md)

## Ownership at a glance

| Boundary | Owns | Does not own |
|---|---|---|
| Integration application | Configures libraries, registers providers/packs, exposes QML context, presents status and diagnostics | Internal domain mutation or graph execution |
| Editor | Graph authoring, QML presentation, schema-driven property editing, persistence requests, undo/redo, early validation feedback | Final execution acceptance or graph execution |
| Core runtime | Runtime validation, package/catalog resolution, deployment, execution lifecycle, diagnostics, observations, and snapshots | QML presentation and editor interaction state |
| `customize_example` | Demonstrates the public setup and customization path | A second private integration gateway |

## Public contract inventory

### Editor C++ and QML

The application-facing Editor surface is provided by `ComponentMapEditorFacade` and the QML module `ComponentMapEditor`.

- `ComponentMapEditorFacade` exposes `GraphModel`, `TypeRegistry`, `UndoStack`, `GraphEditorController`, `ValidationService`, `PropertySchemaRegistry`, `DynamicOptionsRegistry`, and `ExportService`.
- `GraphEditorController` and the facade are the published mutation path for create, clone, configure, connect, move, resize, and related graph edits.
- QML uses published properties, invokable methods, controllers, and signals. QML MUST NOT directly mutate internal domain state.
- Property panels are schema-driven; they do not hard-code component configuration forms.
- Editor validation is early/advisory feedback. It MUST NOT be presented as the final runtime execution decision.

### Core runtime and protobuf

The current runtime boundary is versioned protobuf over gRPC through the runtime services under `proto/runtime/`:

- `RuntimeControl`: deploy, activate, start, stop, and query lifecycle status.
- `RuntimeQuery`: catalog, component status, event history, logs, rejections, and discovery lifecycle queries.
- `RuntimeEvents`: publish runtime events and receive accepted, duplicate, or error results.

The initial transport is loopback Local TCP without authentication. Core may run in a separate process and remains independently operable.

### Runtime data and failure behavior

| Workflow | Owner | Data exchanged | Failure behavior |
|---|---|---|---|
| Authoring | Editor | Graph model, component descriptors, schemas, mutation results | Published mutation API rejects invalid operation and preserves graph invariants |
| Validation | Core for execution acceptance; Editor for early feedback | Graph snapshot, schemas, mappings, catalog/package context, diagnostics | Invalid graph or incompatible contract prevents execution with actionable diagnostics |
| Persistence | Editor/application | Graph export/import representation | Import/export failure is reported; source graph is not silently replaced |
| Catalog discovery | Core | Catalog request, supported versions, descriptors, catalog diagnostics | Missing/unavailable catalog data is exposed to Editor; failed updates preserve the last valid catalog |
| Runtime connection | Editor/Core boundary | Address, protocol/version metadata, channel status | Unsupported version rejects connection with an actionable diagnostic; no downgrade or conversion |
| Deployment/control | Core | Deployment graph, graph version, activate/start/stop requests, control response | Core rejects unresolved packages, invalid graphs, or failed lifecycle transitions |
| Reconnect | Editor/Core boundary | Connection state followed by a full runtime snapshot | Editor obtains the current snapshot, then consumes new updates; historical replay is not required |
| Observation | Core → Editor | Lifecycle status, diagnostics, component status, logs, events, rejections | Query/event errors remain visible as runtime diagnostics or operation failures |

## Contract version policy

The reference documents the **currently supported** contract versions only. The currently declared identifiers are:

| Contract category | Current identifier |
|---|---|
| Runtime protobuf package | `cme.runtime.v1` |
| Runtime protocol metadata | `1.0` |
| Editor QML module | `ComponentMapEditor` version `1.0` |
| Example QML module | `customize_example` version `1.0` |
| Extension provider contracts | The versioned IID declared by each public provider interface |
| Catalog and Graph Component packages | The version advertised by each catalog/package descriptor; portable Graph Component import/export and publication are not implemented in this example feature |
| C++ facade/manager API | The project release version; no older-version compatibility promise |

It does not promise compatibility with older versions unless separately approved.

Editor/Core compatibility is checked when connecting. Unsupported or incompatible versions MUST reject the connection and expose an actionable diagnostic. The integration MUST NOT silently downgrade, automatically convert, or continue with reduced behavior. This feature does not require a repeated compatibility handshake before every later runtime operation.

## Reconnect and runtime authority

After a connection is re-established, Editor obtains a full runtime snapshot before continuing with new event updates. Historical event replay is not required.

Core is authoritative for validation before execution. Editor may show structural or UI feedback earlier, but execution cannot begin when validation, package/dependency resolution, schema/mapping compatibility, or contract negotiation fails.

## `customize_example` integration path

The primary demonstration requires a running Core process:

1. Create `ComponentMapEditorFacade`.
2. Register component, connection-policy, property-schema, and validation providers.
3. Configure `ComponentMapEditorManagerBuilder` with extension contracts, manifests, and rules.
4. Expose the public `editorFacade` and `editorManager` context properties to QML.
5. Author a representative graph through the facade/controller.
6. Connect to Core and demonstrate catalog/status, deployment/control, and runtime observation.
7. Show Core diagnostics and lifecycle state in the UI.

When Core is unavailable, the example displays a clear disconnected state and operation failure. Editor-only validation is not presented as runtime execution.

## Open architecture decisions

These decisions remain open and must not be silently settled by this reference:

- Component discovery source.
- Component schema format and versioning outside the Graph Component package contract.
- Threading/process model for catalog loading and execution.
- Behavior when a component is removed from the catalog.
- Payload contract and duplicate output-key rules.

## Contract change review

For every public C++, QML, protobuf, catalog, or package contract change:

1. Identify the affected owner and exchanged data in this reference.
2. Classify compatibility impact against the currently supported versions.
3. Add migration guidance when the supported contract changes.
4. Update focused Editor, Core, protobuf, and example contract/integration checks.
5. Re-run the scenarios in [quickstart.md](../specs/005-clarify-boundary-interfaces/quickstart.md).

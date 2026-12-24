# Data Model: Editor–Core–Example Boundary Interfaces

## Editor Contract

The stable application-facing authoring surface provided by `ComponentMapEditorFacade`.

| Field / capability | Description | Validation / ownership |
|---|---|---|
| `graph` | Current graph model used by the Editor UI | Mutated through published controller/facade operations |
| `typeRegistry` | Component type and runtime catalog descriptors available to authoring | Must expose valid identity/version metadata |
| `undoStack` | Undo/redo state for graph authoring | Editor-owned; remains the source of truth for authoring history |
| `controller` | Published graph mutation path for create, clone, connect, move, resize, and related edits | Preserves graph invariants and identifiers |
| `validationService` | Editor-side validation feedback | Early feedback only; not runtime execution acceptance |
| `propertySchemaRegistry` | Schema-driven property metadata | Forms must be generated from schemas, not hard-coded fields |
| `dynamicOptionsRegistry` | Dynamic property options exposed to QML | Values remain contract data, not direct domain mutation |
| `exportService` | Graph persistence/import-export surface | Must preserve graph identity/reference integrity |

## Core Runtime Contract

The independently operable runtime surface exposed through the runtime services.

| Area | Current contract | Required behavior |
|---|---|---|
| Control | `RuntimeControl` | Deploy, activate, start, stop, and query lifecycle status |
| Query | `RuntimeQuery` | Query catalog, component status, event history, logs, rejections, and discovery lifecycle |
| Events | `RuntimeEvents` | Publish runtime events with accepted/duplicate/error result |
| Status | `RuntimeStatus` / `RuntimeStatusResponse` | Expose lifecycle, runtime identity, graph version, protocol version, and diagnostics |
| Catalog | Catalog request/response messages | Negotiate supported contract versions and return catalog diagnostics |
| Snapshot | Full current status/catalog/observation state | Returned after reconnect before new event updates are consumed |

Core owns final validation and must reject invalid graphs, unresolved packages/dependencies, incompatible mappings, or unsupported contract versions with actionable diagnostics.

## Integration Application

The host application configures the Editor facade and runtime manager, registers providers or extension packs, exposes the public QML context properties, starts the QML application, and presents connection/runtime errors. It does not mutate domain state directly or execute graphs itself.

## Customize Example

The example is an integration fixture and demonstration, not a second public library.

- C++ setup registers component, connection-policy, property-schema, and validation providers through the facade.
- `ComponentMapEditorManagerBuilder` configures extension contracts, manifests, and rules for runtime/catalog integration.
- QML receives the documented `editorFacade` and `editorManager` context properties.
- The primary runtime demonstration requires Core; unavailable Core produces a visible disconnected/error state.

## Public Contract Version

The reference records the currently supported C++, QML, protobuf, catalog, and package contract versions. It makes no compatibility promise for older versions unless separately approved. Editor/Core rejects unsupported versions at connection time rather than silently converting or reducing behavior.

## Relationships and State Transitions

```text
Integration Application
  ├── configures/registers → Editor Contract
  ├── exposes → QML modules and context properties
  └── connects → Core Runtime Contract

Editor Contract
  ├── sends authoring/deployment/control requests → Core Runtime Contract
  ├── receives catalog/status/diagnostics/snapshot/events ← Core Runtime Contract
  └── owns authoring history and early UI validation

Core Runtime Contract
  ├── validates and resolves before execution
  ├── transitions: stopped → starting → running → stopping → stopped
  └── transitions to failed with a diagnostic when startup/validation/resolution fails
```

## Explicitly Open Decisions

The following are not modeled as settled contract fields: component discovery source; schema format/versioning outside Graph Component package contracts; threading/process model for catalog loading and execution; behavior when a catalog component is removed; and payload/duplicate output-key rules.

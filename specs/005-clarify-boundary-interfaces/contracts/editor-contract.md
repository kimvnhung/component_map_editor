# Editor Public Contract

## Audience

Qt application integrators embedding the Component Map Editor library and its QML modules.

## Ownership

Editor owns graph authoring, presentation, schema-driven property editing, persistence requests, early validation feedback, and runtime control/observation presentation. Editor does not execute graphs and does not make the final runtime acceptance decision.

## Application-facing C++ surfaces

- `ComponentMapEditorFacade`: stable authoring facade exposing `GraphModel`, `TypeRegistry`, `UndoStack`, `GraphEditorController`, `ValidationService`, schema registries, and `ExportService`.
- `ComponentMapEditorManager`: runtime/catalog integration manager exposing runtime address, connection state, catalog refresh, reconnect, deployment/activation, start/stop, status, logs, events, and rejection observations.
- `ComponentMapEditorManagerBuilder`: application setup for extension contracts, rules, manifests, and pack factories.

## QML rules

- QML uses published properties, invokable methods, controllers, and signals.
- QML MUST NOT directly mutate internal domain state.
- Property forms are driven by published component schemas.
- The public surface is independent of Qt Widgets.

## Failure behavior

- Editor reports provider, persistence, connection, and runtime-operation errors with actionable codes/messages where supplied by the contract.
- Editor-side validation is advisory/early feedback; Core remains authoritative before execution.
- Unsupported Editor/Core protocol versions reject connection with an actionable diagnostic.
- After reconnect, Editor obtains the full runtime snapshot and then consumes new updates; historical replay is not required.

## Compatibility

Document the currently supported contract versions only. Do not promise compatibility with older versions without a separately approved contract change.

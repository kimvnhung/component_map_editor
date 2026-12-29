# Editor Integration Contract

## Existing public boundary

The application continues to expose `ComponentMapEditorFacade` and `ComponentMapEditorManager` to QML. The order example must use the existing public authoring path:

- register component types through the example provider/extension pack;
- create, configure, connect, move, delete, and undo through `GraphEditorController`/facade APIs;
- render properties from schema-provider output;
- save and reopen through graph persistence APIs;
- use runtime manager operations for Core connection, deployment, execution, and observations.

QML must not directly mutate domain objects or implement order execution.

## Required authoring graph

The default demonstration graph must visibly contain:

```text
order/intake
    → order/inventory-check
        → order/packing
            → order/shipment
                → order/delivery
                    → order/export

order/inventory-check --inventory-exceptions→ order/inventory-recovery
order/inventory-recovery → order/inventory-check

order/delivery --delivery-exceptions→ order/delivery-retry
order/delivery-retry → order/shipment
```

The exact layout is an example presentation choice; the stage identities and loop semantics are contract requirements.

## Validation and failure semantics

- Missing recovery connection: editor warning/error identifying the missing loop; runtime deployment/activation rejected with `ORDER_LOOP_INVALID`.
- Incompatible recovery connection: report source/target and required payload/port information.
- Core disconnected: runtime actions fail visibly; the UI must not show an execution success.
- Editor validation success: label as advisory and separate from Core acceptance.

## Persistence acceptance

After save/reopen, automated checks must verify preservation of:

- stage type and stable instance identity;
- supported stage properties;
- component geometry;
- forward and exception connections;
- selected output keys where applicable.

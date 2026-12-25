# Customize Example

See the [canonical Editor–Core–Example interface reference](../docs/editor-core-example-interfaces.md) for the public integration boundary.

## Public integration path

1. The application creates `ComponentMapEditorFacade` and registers component, connection-policy, property-schema, and validation providers.
2. `ComponentMapEditorManagerBuilder` configures extension contracts, manifests, and rules for runtime/catalog integration.
3. The application exposes the public `editorFacade` and `editorManager` context properties to QML.
4. Graph authoring uses the facade/controller; QML does not mutate internal domain state directly.
5. The primary runtime demonstration requires a running Core process for catalog, deployment, lifecycle, and observation operations.
6. If Core is unavailable, the example must show a clear disconnected state and operation failure rather than presenting Editor-only validation as execution.

## Validation

Build with `CME_BUILD_EXAMPLES=ON`, run the example with Core available, exercise one graph edit and one runtime operation, then stop Core and confirm that the runtime controls report a disconnected/error state.

Step-by-step workflow guidelines:
- [REAL_WORLD_PIPELINE.md](docs/REAL_WORLD_PIPELINE.md) — real-world pipeline capability checklist, authoring walkthrough, and current validation boundaries.
- [WORKFLOW_GUIDELINE_NEWTON_QUARTIC.md](WORKFLOW_GUIDELINE_NEWTON_QUARTIC.md)

## Intergrating Step
### Load custom component types
```plantuml
    @startuml
    start

    :App starts;
    :Create ExtensionContractRegistry;
    :Create ExtensionStartupLoader;

    :registerFactory("customize.workflow", ...);

    :Find manifest files in manifestDir;
    if (manifest found and valid?) then (yes)
    :Parse manifest.json;
    :extensionId = manifest["extensionId"];
    if (factory for extensionId exists?) then (yes)
        :Instantiate CustomizeExtensionPack;
        :Call pack->registerAll(registry);
        :registerManifest(manifest);
        :registerComponentTypeProvider, etc.;
        :Providers now available in registry;
    else (no)
        :Log error: No factory for extensionId;
    endif
    else (no)
    :Log error: Manifest missing or invalid;
    endif

    :TypeRegistry rebuilds from registry;
    :Expose registry to QML as context property;
    stop
    @enduml
```
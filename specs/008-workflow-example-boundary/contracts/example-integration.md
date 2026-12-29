# Example Integration Contract

## Editor application

`customize_example_app` owns and registers its workflow providers, extension pack, manifests, rule files, schemas, validation behavior, and fixtures. It links generic Editor modules and uses the published provider/registry contracts. It does not require Core or Editor to know workflow identifiers.

## Runtime application

The workflow example runtime composition owns registration of the moved factory, pipeline, and order extension packs. It links `cme_runtime_core` and the example/domain protobuf target, then registers the packs before catalog publication and server startup.

The generic `cme_runtime_server` remains domain-neutral. It MUST NOT directly include or register example extension headers. An independently launched runtime that needs example handlers must use the example-owned runtime composition; introducing a general plugin/discovery mechanism is outside this feature.

## Required behavior

- The example continues to expose workflow authoring, validation, persistence, runtime execution, diagnostics, and observation behavior.
- Example-only tests link moved implementation sources through the example target rather than relying on their former library membership.
- Example manifests and fixtures are copied/installed only by example targets.
- The application documents any migration for consumers that previously included `Sample*`, `BuiltinFactoryExtension`, `RecordPipelineExtension`, or `OrderFulfillmentExtension` headers.

## Failure handling

If an example provider or runtime pack cannot register, startup fails with an actionable diagnostic. A generic library build remains successful when the example is disabled.

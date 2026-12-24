# Customize Example Integration Contract

## Primary demonstration

The example demonstrates the supported integration path:

1. Create the Qt application and Editor facade.
2. Register component, connection-policy, property-schema, and validation providers.
3. Configure the runtime manager through its builder and extension manifests.
4. Expose `editorFacade` and `editorManager` to the QML module.
5. Perform representative graph authoring through the facade/controller.
6. Connect to a running Core process and demonstrate catalog, validation/deployment, lifecycle control, and runtime observation.
7. Display Core status and diagnostics in the UI.

A running Core process is required for the primary runtime demonstration. If Core is unavailable, the example displays a clear disconnected state and operation failure; it does not present Editor-only validation as runtime execution.

## Customization rules

- QML customization uses published Editor modules and context properties.
- Example code does not access private implementation details to mutate the graph.
- Extension manifests and providers are integration inputs and must fail clearly when missing or invalid.
- The example remains buildable through the project’s supported CMake configuration.

## Verification evidence

The integration is validated by:

- Building `customize_example` with `CME_BUILD_EXAMPLES=ON`.
- Running the example authoring contract test.
- Running Editor facade contract tests.
- Exercising connected and disconnected runtime states.
- Confirming that Core diagnostics, lifecycle state, and observations are visible to the example.

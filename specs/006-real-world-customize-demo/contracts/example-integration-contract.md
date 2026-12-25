# Example Integration and Capability Contract

This feature extends the existing `customize_example` public integration. Existing editor/runtime contracts remain authoritative; this document captures the feature-specific acceptance surface and clearly distinguishes current capabilities from required package additions.

## Integration boundary

1. The application creates `ComponentMapEditorFacade` and registers component-type, connection-policy, property-schema, and validation providers.
2. The application configures `ComponentMapEditorManager` using its builder, extension contracts, manifests, rules, and pack factories.
3. The application exposes `editorFacade` and `editorManager` to the example QML module.
4. Authoring mutations go through published facade/controller/undo APIs. QML must not mutate private domain state.
5. Editor validation is advisory. Core decides whether a graph can deploy/activate/run.
6. Runtime operations and observations require Core. Disconnection or RPC failure is visible and never reported as execution success.

## Existing public surface to reuse

| Capability | Existing contract/source | Required behavior in this feature |
|---|---|---|
| Authoring facade | `component_map_editor/EditorFacade.h` | Register providers; create/clone/remove/configure/connect; access graph, undo, validation, schemas and persistence |
| Mutation and undo | `component_map_editor/services/GraphEditorController.h` | Use controller operations and undoable commands for editing interactions |
| Graph persistence | `component_map_editor/services/ExportService.h` | Save/reopen graph JSON; do not describe it as package export |
| Runtime manager | `component_map_editor/componentmapeditormanager.h` | Connect, refresh catalog/status, deploy/activate, start/stop, and inspect runtime status/events/logs/rejections |
| Runtime transport | `proto/runtime/control.proto`, `query.proto`, `event.proto` | Preserve current versioned service contract and Core ownership |
| Runtime catalog | `component_map_runtime/include/component_map_runtime/ComponentCatalog.h` | Treat existing catalog as descriptor catalog; do not imply package publication exists |
| Nested deployment | `proto/deployment.proto`, `component_map_runtime/include/component_map_runtime/FlattenCompiler.h` | Reuse existing deployment/nested-graph behavior only within its existing contract |

## Current support and gaps

- **Present**: public facade/provider setup, controller/undo path, schema registries, graph JSON import/export controls, editor validation, runtime connection status, deploy/activate controls, and runtime manager query methods.
- **Partially demonstrated**: the existing user-facing scenario is not the included-record data pipeline; current focused authoring test exercises a start/process/stop graph and JSON export.
- **Not established by inspected code**: a complete sample-record execution path in Core; a documented Core startup command; portable Graph Component package import/export/publication; package store/dependency closure and package-specific negative cases. The example CMake currently excludes its execution-semantics providers from `customize_example_app`, and no public record-payload contract was found. These execution providers must remain on the Core side; do not move execution into the Editor/QML to bypass the boundary.
- **Not equivalent**: graph JSON serialization is persistence, and runtime component descriptors/nested graph compilation are not Graph Component portable packages.

## Required Graph Component package contract

The feature's portable package behavior is a required capability, but no existing package schema/service was found in the surveyed source. An implementation must establish a public contract before the example claims this workflow.

The contract must support:

- Exporting a consistent independent graph snapshot without mutating the source graph.
- Stable package identity, immutable version, metadata, definition, and distinct public data-port and configuration-property interfaces.
- Explicit compatible mappings from each public interface to an internal object, with unique public identifiers and validation for missing/incompatible targets.
- Declared dependency closure with missing-dependency and direct/indirect-cycle rejection and actionable cycle-path diagnostics.
- Portable export and import with integrity and dependency validation.
- Publication to a configured catalog/package store only after full validation; failed updates preserve the last valid available package/catalog state.
- Runtime resolution to concrete package versions, authoritative Core validation, recorded resolved versions, and pinning for an active deployment. `latest` notification behavior must follow the constitution where supported.
- Nested diagnostics that retain outer instance identity and an addressable internal path where available.

Physical package encoding, storage technology, and catalog loading/threading are not settled here. Do not silently decide constitutionally open architecture topics.

## Failure and UI semantics

- Missing/invalid sample component configuration: show an actionable validation issue.
- Missing package/dependency, invalid mapping, or cycle: reject import/publication/runtime acceptance and show the relevant package/instance/path.
- Core disconnected: disable or fail runtime commands with visible disconnected/error status; authoring may continue.
- Editor validation success: label only as editor-side/advisory validation, never as Core acceptance.
- Failed package/catalog update: preserve the previously valid state.

## Verification requirements

- Build `customize_example` with examples enabled.
- Exercise facade authoring, schema configuration, output-key connection behavior, undo/redo, and graph save/reopen.
- Exercise one valid and one invalid workflow through Editor validation and Core runtime acceptance.
- With Core running, demonstrate catalog/runtime lifecycle and observations; with Core stopped, demonstrate clear operation failure/disconnection.
- Test package source snapshot immutability, portable export/import, catalog publication, mapping/schema incompatibility, missing dependencies, direct and indirect cycles, `latest` notification where supported, active-version pinning, nested diagnostics, and persistence.
- Existing graph JSON import/export tests do not substitute for package contract tests.

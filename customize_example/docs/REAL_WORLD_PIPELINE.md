# Real-World Pipeline Walkthrough

This guide is the capability checklist for the `customize_example` data-processing scenario. The included records are in [`src/fixtures/sample_records.json`](../src/fixtures/sample_records.json); they are synthetic and deterministic.

## Goal and expected data

The pipeline ingests three records, normalizes names by trimming and uppercasing them, validates that amounts are non-negative, and exports two valid records. `R-1003` is intentionally rejected because its amount is negative. No external data source or credentials are required.

## Authoring interaction walkthrough

This walkthrough covers ordinary editing with the currently registered example component types. It is editor authoring evidence only; record processing still requires the Core boundary described below. Use the fixture as the data targets (`R-1001` and `R-1002` valid, `R-1003` rejected) when naming or configuring the graph.

1. **Discover and add components.** Open the left palette. Confirm example provider-backed types appear (including `pipeline/ingest`, `pipeline/transform`, `pipeline/validate`, and `pipeline/export`). Click **Reload Sample Pipeline** to replace the current graph with the deterministic four-component graph through the public facade/controller APIs, or add types from the palette. Other example types include `start`, `stop`, and math/workflow/control components.
2. **Select and inspect.** Click a component to select it and show its schema-driven properties in the right-hand Properties tab. Click the canvas background to clear selection. Use Ctrl-click or the Ctrl marquee gesture to select multiple components.
3. **Move and resize.** Drag a selected component to move it, including a multi-select group. Drag its resize handle to resize it. Both gestures commit through the controller/undo stack; toolbar Undo restores the previous geometry and Redo reapplies it.
4. **Connect and remove connections.** Drag from a component output arrow to another component to create a compatible connection. Incompatible drags are rejected by the connection policy, and the status label reports the rejection reason. Right-click a connection and choose **Delete**, or right-click a component and choose **Clear Incoming Connections** / **Clear Outgoing Connections**. Undo restores the removed connection; Redo removes it again.
5. **Configure through schemas and choose an output.** With a component selected, edit fields in its schema section (text fields, dropdowns, checkboxes, spin boxes, and dynamic option fields where provided). Edits use the undo stack; Undo/Redo restores the prior value. Select the connection from `pipeline/validate` to `pipeline/export` and use its `records`/`rejects` output-key selector; the selection is applied through `editorFacade.setConnectionOutputKey()` and is preserved by graph JSON persistence. The current selector is specific to the included sample validator, not a general descriptor-driven output menu.
6. **Delete and duplicate.** Right-click a component and choose **Delete** or **Duplicate**. Deleting removes its connections in the same undoable operation; Undo restores the component and its connections. Duplicate creates an offset copy through the controller and keeps existing connections unchanged.
7. **Validate and observe rejection.** Click **Validate**. A passing editor result displays `Editor validation passed (Core acceptance still required)`. Deliberately create an invalid configuration (for example, omit the required start/stop, or attempt an incompatible connection) and confirm the status label shows the actionable validation or rejection message. Editor validation is advisory and is never presented as Core execution.
8. **Save and reopen.** Click **Save** (or **Export JSON**) to write the graph JSON, then **Open File** (or **Import JSON**) to restore it. Confirm component types/properties, geometry, connections, and graph properties return. Graph JSON restores authoring state; it is not a Graph Component package. The **Clear** action uses the undoable public `clearGraph()` operation, so Undo can restore the cleared graph.

For repeatable non-visual checks, run `tst_CustomizeExampleAuthoring` (`editingInteractionsPreserveUndoRedoAndConnections`) and `tst_Phase6CutoverReadiness` (`exampleQmlAuthoringUsesPublishedOperations`). Drag/resize previews route through `GraphEditorController`, then final geometry is committed through undo-aware commands; these checks are source/controller evidence, not rendered gesture evidence.

## Capability checklist

These marks record implemented and automated evidence only; they do not claim all manual acceptance scenarios passed.

- [x] FR-001: Core has a deterministic included-record ingest → transform → validate → export executor path with focused runtime integration coverage; the example UI does not inject/display records.
- [x] FR-002: Discover and add example-provided component types through the public integration path.
- [x] FR-003: Authoring controller tests cover move/delete, connection removal, and undo/redo. Selection and rendered interaction are not included in the evidence.
- [x] FR-004: Schema configuration and output-key mutation are covered by facade tests; the sample selector is not a general descriptor-driven UI and has not been manually driven.
- [x] FR-005: Save and reopen the graph, preserving its authoring state.
- [x] FR-006: Facade validation and Core route/payload rejection have focused test coverage; a complete deliberately invalid pipeline has not been tested through the UI.
- [x] FR-007: Runtime manager operations and connected/disconnected failures have focused automated coverage; a live connected app walkthrough was not performed.
- [x] FR-008: Runtime operations report failures when the service is unreachable in manager tests; the disconnected UI state has not been manually exercised.
- [ ] FR-009: Package contracts, persistence, export/import, and local catalog APIs exist and are tested; the example has no package UI or parent-graph reuse flow and the local package store is not Core's runtime catalog.
- [x] FR-010: Contract tests cover invalid mappings, missing dependencies, and direct/indirect cycle diagnostics; those failure cases are not presented by example UI.
- [x] FR-011: Build, test, and launch instructions are documented in the feature quickstart.
- [x] FR-012: Source-contract tests check public facade/controller authoring paths and Core-owned executor registration; live UI interaction was not visually verified.
- [x] FR-013: This checklist and quickstart explicitly identify unsupported or unverified claims.

## Validation status

The Qt 6.9 configured build compiles the app and Core; all 40 registered CTest tests pass. Offscreen app launch loaded the QML module and stayed running until the smoke-test timeout, but there was no visual/user interaction test. The Qt 6.4 configuration is missing QML runtime modules and is not valid for QML acceptance here. The package API and durable local snapshot store are tested, but full FR-009 example package publication/reuse remains incomplete. The sample-record Core executor is tested independently, but the QML app still does not feed fixture payloads into Core or show exported record values. Keep those claims limited; graph JSON is not package portability, and Editor validation is not Core acceptance.

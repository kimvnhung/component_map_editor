# Real-World Pipeline Walkthrough

This guide is the capability checklist for the `customize_example` data-processing scenario. The included records are in [`src/fixtures/sample_records.json`](../src/fixtures/sample_records.json); they are synthetic and deterministic.

## Goal and expected data

The pipeline ingests three records, normalizes names by trimming and uppercasing them, validates that amounts are non-negative, and exports two valid records. `R-1003` is intentionally rejected because its amount is negative. No external data source or credentials are required.

## Authoring interaction walkthrough

This walkthrough covers ordinary editing with the currently registered example component types. It is editor authoring evidence only; record processing still requires the Core boundary described below. Use the fixture as the data targets (`R-1001` and `R-1002` valid, `R-1003` rejected) when naming or configuring the graph.

1. **Discover and add components.** Open the left palette. Confirm example provider-backed types appear (including `pipeline/ingest`, `pipeline/transform`, `pipeline/validate`, and `pipeline/export`). Click **Reload Sample Pipeline** to replace the current graph with the deterministic ingest → transform → validate graph and valid/rejected export branches through public facade/controller APIs, or add types from the palette. Other example types include `start`, `stop`, and math/workflow/control components.
2. **Select and inspect.** Click a component to select it and show its schema-driven properties in the right-hand Properties tab. Click the canvas background to clear selection. Use Ctrl-click or the Ctrl marquee gesture to select multiple components.
3. **Move and resize.** Drag a selected component to move it, including a multi-select group. Drag its resize handle to resize it. Both gestures commit through the controller/undo stack; toolbar Undo restores the previous geometry and Redo reapplies it.
4. **Connect and remove connections.** Drag from a component output arrow to another component to create a compatible connection. Incompatible drags are rejected by the connection policy, and the status label reports the rejection reason. Right-click a connection and choose **Delete**, or right-click a component and choose **Clear Incoming Connections** / **Clear Outgoing Connections**. Undo restores the removed connection; Redo removes it again.
5. **Configure through schemas and choose an output.** With a component selected, edit fields in its schema section (text fields, dropdowns, checkboxes, spin boxes, and dynamic option fields where provided). Edits use the undo stack; Undo/Redo restores the prior value. Select the connection from `pipeline/validate` to `pipeline/export` and use its `records`/`rejects` output-key selector; the selection is applied through `editorFacade.setConnectionOutputKey()` and is preserved by graph JSON persistence. The current selector is specific to the included sample validator, not a general descriptor-driven output menu.
6. **Delete and duplicate.** Right-click a component and choose **Delete** or **Duplicate**. Deleting removes its connections in the same undoable operation; Undo restores the component and its connections. Duplicate creates an offset copy through the controller and keeps existing connections unchanged.
7. **Validate and observe rejection.** Click **Validate**. A passing editor result displays `Editor validation passed (Core acceptance still required)`. Deliberately create an invalid configuration (for example, omit the required start/stop, or attempt an incompatible connection) and confirm the status label shows the actionable validation or rejection message. Editor validation is advisory and is never presented as Core execution.
8. **Save and reopen.** Click **Save** (or **Export JSON**) to write the graph JSON, then **Open File** (or **Import JSON**) to restore it. Confirm component types/properties, geometry, connections, and graph properties return. Graph JSON restores authoring state; it is not a Graph Component package. The **Clear** action uses the undoable public `clearGraph()` operation, so Undo can restore the cleared graph.

For repeatable non-visual checks, run `tst_CustomizeExampleAuthoring` (`editingInteractionsPreserveUndoRedoAndConnections`) and `tst_Phase6CutoverReadiness` (`exampleQmlAuthoringUsesPublishedOperations`). Drag/resize previews route through `GraphEditorController`, then final geometry is committed through undo-aware commands; these checks are source/controller evidence, not rendered gesture evidence.

## Capability checklist

These marks record implemented and automated evidence only; they do not claim all manual acceptance scenarios passed. **Resolve Package** uses the manager's local resolver and reports its diagnostics/version closure; it is not a Core catalog query or deploy acceptance.

- [x] FR-001: Core has a deterministic included-record ingest → transform → validate → export executor path with focused runtime integration coverage. Live UI acceptance observed connected deploy/start and the Core-produced summary of two accepted and one rejected record; the rendered summary capture is in the session evidence. This does not claim the entire authoring/persistence quickstart is complete.
- [x] FR-002: Discover and add example-provided component types through the public integration path.
- [x] FR-003: Authoring controller tests cover move/delete, connection removal, and undo/redo. Selection and rendered interaction are not included in the evidence.
- [x] FR-004: Schema configuration and output-key mutation are covered by facade tests; the sample selector is not a general descriptor-driven UI and has not been manually driven.
- [x] FR-005: Save and reopen the graph, preserving its authoring state.
- [x] FR-006: Facade validation and Core route/payload rejection have focused test coverage; a complete deliberately invalid pipeline has not been tested through the UI.
- [x] FR-007: Runtime manager tests cover connected RecordBatch summary parsing and disconnected summary/lifecycle failures; QML source-contract checks cover summary/error and lifecycle controls. Rendered UI interactions verified connected deploy/start, the Core summary, runtime stop, and disconnected status/error. A connected-to-disconnected transition is not evidenced; the X11 pointer/capture environment remains unreliable.
- [x] FR-008: Runtime operations report failures when the service is unreachable in manager tests; rendered UI shows the Core disconnected status and connection-refused error. A connected-to-disconnected transition was not captured.
- [ ] FR-009: Package contracts, persistence, export/import, and local catalog APIs exist and are tested. Live UI interaction verified publishing a mapped sample snapshot and reusing the published version. Resolve Package was attempted without a reliable post-action capture; full dependency-backed pipeline reuse and Core catalog integration are not demonstrated. The local store is not Core's runtime catalog.
- [ ] FR-010: Contract tests cover invalid mappings, missing dependencies, and direct/indirect cycle diagnostics; the UI reports resolver diagnostics but does not generate/repair invalid mapping or cycle fixtures interactively.
- [x] FR-011: Build, test, and launch instructions are documented in the feature quickstart.
- [x] FR-012: Source-contract tests check public facade/controller authoring paths and Core-owned executor registration; live UI interaction was not visually verified.
- [x] FR-013: This checklist and quickstart explicitly identify unsupported or unverified claims.

## Validation status

Revalidated on 2026-12-27: Qt 6.9 app/Core targets build and full CTest passes 40/40; `git diff --check` is clean. Manager and QML behavioral tests cover connected one-valid/one-rejected Core summary data and disconnected summary failure; source-contract tests cover lifecycle and package controls. Rendered UI interactions verified sample reload (four-component graph with two output branches), connected deploy/start and Core-produced two-accepted/one-rejected summary, runtime stop, package publish/reuse, and disconnected status/error. Package resolution was attempted but no reliable post-action capture is retained. The connected-to-disconnected transition and ordinary rendered editing/save-reopen walkthrough remain unverified; X11 pointer/capture reliability is a limitation. The synchronized Core state store has concurrent regression coverage; rejection listing is not exposed by its RPC. Route-port normalization and at-most-once delivery are covered by tests. Qt 6.4 lacks required QML runtime modules. Keep claims limited: graph JSON is not package portability, and Editor validation is not Core acceptance.

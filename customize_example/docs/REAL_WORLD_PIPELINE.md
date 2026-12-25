# Real-World Pipeline Walkthrough

This guide is the capability checklist for the `customize_example` data-processing scenario. The included records are in [`src/fixtures/sample_records.json`](../src/fixtures/sample_records.json); they are synthetic and deterministic.

## Goal and expected data

The pipeline ingests three records, normalizes names by trimming and uppercasing them, validates that amounts are non-negative, and exports two valid records. `R-1003` is intentionally rejected because its amount is negative. No external data source or credentials are required.

## Authoring interaction walkthrough

This walkthrough covers ordinary editing with the currently registered example component types. It is editor authoring evidence only; record processing still requires the Core boundary described below. Use the fixture as the data targets (`R-1001` and `R-1002` valid, `R-1003` rejected) when naming or configuring the graph.

1. **Discover and add components.** Open the left palette. Confirm example provider-backed types appear (for example `start`, `stop`, and the example math/workflow/control types). Click a type or drag it onto the canvas to create a component through the published palette/controller operation. Repeat to create a start, an intermediate component, and a stop.
2. **Select and inspect.** Click a component to select it and show its schema-driven properties in the right-hand Properties tab. Click the canvas background to clear selection. Use Ctrl-click or the Ctrl marquee gesture to select multiple components.
3. **Move and resize.** Drag a selected component to move it, including a multi-select group. Drag its resize handle to resize it. Both gestures commit through the controller/undo stack; toolbar Undo restores the previous geometry and Redo reapplies it.
4. **Connect and remove connections.** Drag from a component output arrow to another component to create a compatible connection. Incompatible drags are rejected by the connection policy, and the status label reports the rejection reason. Right-click a connection and choose **Delete**, or right-click a component and choose **Clear Incoming Connections** / **Clear Outgoing Connections**. Undo restores the removed connection; Redo removes it again.
5. **Configure through schemas.** With a component selected, edit fields in its schema section (text fields, dropdowns, checkboxes, spin boxes, and dynamic option fields where provided). Edits use the undo stack; Undo/Redo restores the prior value. Select a connection to inspect and edit connection properties/sides, and select the background to edit graph properties. Source output-key dropdowns appear only where a provider exposes compatible dynamic options; default connection creation still uses the existing token key behavior until an explicit public output-key contract is verified.
6. **Delete and duplicate.** Right-click a component and choose **Delete** or **Duplicate**. Deleting removes its connections in the same undoable operation; Undo restores the component and its connections. Duplicate creates an offset copy through the controller and keeps existing connections unchanged.
7. **Validate and observe rejection.** Click **Validate**. A passing editor result displays `Editor validation passed (Core acceptance still required)`. Deliberately create an invalid configuration (for example, omit the required start/stop, or attempt an incompatible connection) and confirm the status label shows the actionable validation or rejection message. Editor validation is advisory and is never presented as Core execution.
8. **Save and reopen.** Click **Save** (or **Export JSON**) to write the graph JSON, then **Open File** (or **Import JSON**) to restore it. Confirm component types/properties, geometry, connections, and graph properties return. Graph JSON restores authoring state; it is not a Graph Component package. The **Clear** action uses the undoable public `clearGraph()` operation, so Undo can restore the cleared graph.

For a repeatable automated check of the non-visual interaction contract, run `tst_CustomizeExampleAuthoring` (`editingInteractionsPreserveUndoRedoAndConnections`) and `tst_Phase6CutoverReadiness` (`exampleQmlAuthoringUsesPublishedOperations`).

## Capability checklist

- [ ] FR-001: Run the included-record ingest → transform → validate → export scenario.
- [ ] FR-002: Discover and add example-provided component types through the public integration path.
- [ ] FR-003: Exercise select, move, delete, undo/redo, and compatible connections.
- [ ] FR-004: Configure through component schemas and choose an applicable source output key.
- [ ] FR-005: Save and reopen the graph, preserving its authoring state.
- [ ] FR-006: Compare a valid run with an intentionally invalid configuration and read actionable validation feedback.
- [ ] FR-007: With Core running, refresh catalog, deploy/activate, control lifecycle, and inspect available runtime observations.
- [ ] FR-008: With Core unavailable, confirm runtime actions report failure/disconnection rather than success.
- [ ] FR-009: Demonstrate portable Graph Component export/import and configured catalog publication only when the public package contract and implementation are available.
- [ ] FR-010: Demonstrate mapping/dependency/cycle rejection and diagnostics only when package support is available.
- [ ] FR-011: Use the build and validation steps documented in the feature quickstart.
- [ ] FR-012: Confirm QML authoring goes through published facade/controller APIs and Core owns execution.
- [ ] FR-013: Claim only capabilities actually demonstrated by the built example and runtime configuration.

## Validation status

The checkboxes are acceptance evidence, not claims of completion. The sample JSON is fixture data; it is not consumed by a Core record pipeline yet. The app CMake explicitly excludes example execution-semantics providers, so do not claim Core processed these records until a supported Core payload and executor registration contract exists. The source survey also found no portable Graph Component package contract or catalog publication operation. Existing graph JSON export/import does not satisfy FR-009 or FR-010. Keep unsupported checks unchecked until implemented and tested.

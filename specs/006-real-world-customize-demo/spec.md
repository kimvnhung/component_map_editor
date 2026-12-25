# Feature Specification: Real-World Customize Example Demonstration

**Feature Branch**: `006-real-world-customize-demo`

**Created**: 2026-12-24

**Status**: Draft

**Input**: User description: "Xây dựng bài toán thực tế và áp dụng vào customize_example, chứng minh đầy đủ tính năng của thư viện"

## Clarifications

### Session 2026-12-24

- Q: Which real-world workflow should `customize_example` demonstrate? → A: Data-processing pipeline: ingest, transform, validate, and export records.
- Q: Should the full runtime demonstration require a running Core service, while still documenting what users can verify when Core is unavailable? → A: Require Core for runtime demonstrations and document disconnected behavior separately.
- Q: Should the pipeline use included sample records rather than depend on an external data source? → A: Use included sample records; no external data source required.
- Q: Should the reusable-component demo cover both portable export/import and publication to the configured catalog? → A: Demonstrate portable export/import and catalog publication.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Demonstrate an end-to-end real-world workflow (Priority: P1)

An application integrator opens `customize_example` and follows a data-processing pipeline represented as a graph: ingest records, transform them, validate the results, and export records. They can discover available components, build and inspect the pipeline, configure it, validate it, save/reopen it, and understand what happens when it is deployed and observed through Core.

**Why this priority**: A coherent end-to-end scenario is the most direct evidence that the library can be integrated and used to solve a practical problem rather than merely presenting disconnected controls.

**Independent Test**: Build and launch the example, complete the documented workflow from graph creation through persistence, and verify runtime deployment and observation with Core running. Separately stop or omit Core and verify that runtime operations report disconnection instead of success.

**Acceptance Scenarios**:

1. **Given** the example is running with its documented component providers and Core available, **When** the user discovers and adds workflow components, **Then** the palette and canvas show the available types and instances.
2. **Given** a graph with components, **When** the user edits configuration and creates compatible connections, **Then** the property view reflects the selected component schema and connections preserve valid endpoints and selected output keys.
3. **Given** a graph with valid and invalid configurations, **When** the user requests validation, **Then** actionable diagnostics identify the issue and an invalid graph cannot start execution.
4. **Given** a valid graph, **When** the user saves it, reopens it, and requests runtime execution, **Then** its authoring state is preserved and runtime lifecycle/observations are shown when Core is available.

---

### User Story 2 - Verify ordinary editing and customization interactions (Priority: P2)

An integrator exercises the library's primary editing surface and confirms that custom QML integration preserves normal graph editing behavior, including selection, movement, deletion, undo/redo, and connection changes.

**Why this priority**: Integrators need confidence that customizing the presentation does not break expected authoring interactions.

**Independent Test**: Follow the example's interaction checklist and verify each operation updates the visible graph and persisted state consistently.

**Acceptance Scenarios**:

1. **Given** a graph containing multiple components and connections, **When** the user selects, moves, deletes, and undoes/redoes edits, **Then** the canvas and graph state remain consistent.
2. **Given** compatible source and target components, **When** the user creates or removes a connection and chooses a source output key, **Then** the resulting graph reflects the requested valid connection.
3. **Given** an application-specific QML presentation, **When** the user edits component properties, **Then** the property panel continues to expose schema-driven configuration and does not bypass the published editing operations.

---

### User Story 3 - Demonstrate reusable Graph Components and failure states (Priority: P3)

An integrator packages a useful subgraph as a reusable Graph Component, exposes its public interfaces, reuses it in a parent workflow, and sees clear feedback for invalid mappings, unavailable runtime services, or unresolved package dependencies.

**Why this priority**: Reuse and robust failure reporting demonstrate the library's governed extension and runtime boundaries beyond basic graph authoring.

**Independent Test**: Run the documented reusable-component path and the documented negative cases, checking that valid packages can be reused and invalid/unavailable states never appear as successful execution.

**Acceptance Scenarios**:

1. **Given** a valid subgraph, **When** the user exports it as a portable package and imports that package, **Then** the source graph remains unchanged and its interfaces and dependencies are available to a parent workflow.
2. **Given** a valid subgraph and configured catalog, **When** the user publishes it, **Then** the catalog makes the validated package available without replacing the source graph.
2. **Given** a reusable component with a missing or incompatible interface mapping or dependency, **When** the user validates or runs its parent graph, **Then** the operation is rejected with a diagnostic identifying the affected instance and internal path where available.
3. **Given** Core is unavailable, **When** the user requests catalog or runtime operations, **Then** the example visibly reports the disconnected state and does not claim runtime validation or execution succeeded.

### Edge Cases

- Core is stopped before the example launches or becomes unavailable during a runtime operation; authoring remains distinguishable from runtime success.
- A graph has a missing component type, invalid endpoint, incompatible property mapping, or unresolved dependency; it cannot execute and provides actionable diagnostics.
- A reusable component contains a direct or indirect dependency cycle; export, publication, or runtime validation rejects it and identifies the cycle path.
- A newer package version is available while an instance uses a latest-version policy; the user is notified, the newly resolved contract is validated, and an active deployment remains pinned to its resolved version.
- A graph is saved and reopened after editing or package resolution; persisted authoring state and relevant resolved-version information remain understandable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The example MUST present a data-processing pipeline that ingests included sample records, transforms them, validates the results, and exports records, with named inputs, processing steps, outputs, and an understandable user goal. The primary scenario MUST NOT require an external data source.
- **FR-002**: The example MUST demonstrate discovery and use of supplied/custom component types through the public integration boundary.
- **FR-003**: Users MUST be able to author the workflow through the example's canvas, palette, and property panel, including selection, movement, deletion, undo/redo, and compatible connection creation/removal.
- **FR-004**: Property editing MUST be driven by component configuration schemas and MUST demonstrate connection output-key selection where applicable.
- **FR-005**: The example MUST demonstrate graph save and reopen with authoring state preserved.
- **FR-006**: The example MUST demonstrate validation diagnostics for at least one valid and one deliberately invalid workflow, and MUST distinguish editor-side feedback from authoritative runtime acceptance.
- **FR-007**: The full runtime demonstration MUST require a running Core service and demonstrate catalog/runtime interaction, deployment or execution, lifecycle status, and runtime observations supported by the library.
- **FR-008**: When Core is unavailable, the example MUST clearly report disconnection or operation failure and MUST NOT present runtime operations as successful; offline authoring checks do not count as runtime demonstration.
- **FR-009**: The example MUST demonstrate reusable Graph Component portable export/import and publication to the configured catalog, then reuse the component, including public data/configuration interfaces and mapping behavior supported by the library.
- **FR-010**: The example MUST demonstrate rejection and actionable diagnostics for at least one invalid reusable-component contract or missing dependency; dependency-cycle behavior MUST be covered by the documented acceptance checks.
- **FR-011**: The example MUST document prerequisites, launch steps, the scenario workflow, expected outcomes, and how to verify each demonstrated capability.
- **FR-012**: The demonstration MUST preserve the library's public integration boundaries: QML presentation does not directly mutate domain state, and Graph execution remains the responsibility of Core.
- **FR-013**: The example and its documented checks MUST cover the library's public editing surface and relevant supported features without claiming capabilities that are not available in the example or its runtime configuration.

### Key Entities

- **Workflow Graph**: The practical scenario's collection of configured component instances and connections, with persisted authoring state.
- **Component**: A reusable processing or data-handling unit with metadata and schema-defined configuration.
- **Connection**: A directed relationship between compatible component ports, optionally selecting a source output key.
- **Graph Component**: A versioned reusable subgraph with public data and configuration interfaces, mappings, and dependencies.
- **Diagnostic**: An actionable validation or runtime observation identifying severity, cause, and affected graph or nested object.
- **Runtime Deployment**: A running workflow with lifecycle state, observations, and resolved package versions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A first-time integrator following the example documentation can complete the primary authoring, validation, and save/reopen workflow in 15 minutes or less.
- **SC-002**: Every documented primary workflow step has an observable expected result, and all documented steps can be completed without relying on undocumented actions.
- **SC-003**: The example demonstrates at least 10 distinct library capabilities across integration, authoring, schema-based configuration, connections, validation, persistence, runtime interaction, and reusable components.
- **SC-004**: In all documented invalid-graph and unavailable-Core scenarios, the example reports a failure or diagnostic and never indicates successful runtime execution.
- **SC-005**: A reviewer can verify every capability claimed by the example using its documented build/run and acceptance checks.

## Assumptions

- The feature enhances the existing `customize_example`; it does not create a separate standalone product or replace the library's current public APIs.
- Core runtime and the configured catalog/package-store setup required for runtime, publication, and package resolution are prerequisites for the full demonstration; documentation will identify these prerequisites and provide an editor-only/disconnected verification path where runtime setup is unavailable.
- The data-processing pipeline will use components and providers that can be supplied by the example or existing project capabilities; included sample records may be synthetic and need not represent personal or production data.
- “Full feature proof” means a transparent, runnable demonstration of the supported public capabilities and their failure behavior, not an assertion that every internal implementation detail is exposed through the example.
- Existing architecture decisions left open by the project constitution remain open and must not be silently settled by the example specification.

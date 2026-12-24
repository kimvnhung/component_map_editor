# Feature Specification: Clarify Editor-Core-Example Interfaces

**Feature Branch**: `005-clarify-boundary-interfaces`

**Created**: 2026-12-24

**Status**: Draft

**Input**: User description: "Làm rõ ràng các interface quan trọng giữa editor, core và example"

## Clarifications

### Session 2026-12-24

- Q: Where should the single canonical Editor–Core–Example interface reference live so integrators can reliably discover it? → A: A dedicated project documentation page or directory, linked from the root README.
- Q: Should the interface reference cover only the currently supported contracts, or also document a compatibility policy for older Editor–Core versions? → A: Current supported contracts only; no compatibility promise for older versions.
- Q: When the Editor and Core use incompatible or unsupported contract versions, should the integration fail immediately with a clear diagnostic? → A: Reject the connection or operation with an actionable diagnostic.
- Q: Should the example’s primary demonstration require a running Core process, or should it also provide a standalone Editor-only mode? → A: Core is required for the primary demonstration; the example also shows a clear disconnected state when Core is unavailable.
- Q: Should contract mismatches be reported only when connecting Editor to Core, or also before each runtime operation such as validation and execution? → A: Check only when connecting Editor to Core.

## User Scenarios & Testing *(mandatory)

### User Story 1 - Understand the public boundary contracts (Priority: P1)

As an integrator, they need a clear description of the responsibilities and public interfaces of Editor and Core so they can embed the product without depending on internal implementation details.

**Why this priority**: The Editor/Core boundary governs independent runtime operation, integration safety, and future compatibility.

**Independent Test**: A reviewer can use the interface documentation to identify which library owns each operation, the allowed data flow, and the supported failure/diagnostic behavior without reading implementation internals.

**Acceptance Scenarios**:

1. **Given** the interface reference, **When** an integrator looks up graph authoring, validation, deployment, runtime observation, or catalog operations, **Then** the owning boundary, inputs, outputs, and error behavior are stated consistently.
2. **Given** a proposed Editor-to-Core interaction, **When** it is compared with the reference, **Then** the interaction is classified as a public contract, an internal detail, or explicitly out of scope.

---

### User Story 2 - Follow the example integration path (Priority: P1)

As an application developer, they need the example to demonstrate how an application creates and configures the Editor, connects it to Core, exposes the QML modules, and observes runtime results.

**Why this priority**: A buildable example is the practical proof that the documented public contracts are usable by an integrating Qt application.

**Independent Test**: A developer can build and run the example, follow its documented setup, and identify the integration points without copying private implementation code.

**Acceptance Scenarios**:

1. **Given** a clean supported build environment, **When** the developer builds the example, **Then** the build succeeds and the example uses only documented Editor/Core integration points.
2. **Given** the example is running, **When** the developer performs a representative edit and runtime operation, **Then** the example demonstrates the resulting Editor state, Core status/diagnostics, and the direction of communication.
3. **Given** an unavailable or disconnected Core runtime, **When** the developer uses the example's runtime controls, **Then** the example presents a clear connection or operation failure and does not imply that Editor-side validation is the authoritative execution decision.

---

### User Story 3 - Verify contracts as they evolve (Priority: P2)

As a maintainer, they need contract documentation and focused checks that reveal incompatible changes between Editor, Core, and the example before release.

**Why this priority**: Explicit checks prevent documentation drift and preserve compatibility for embedders.

**Independent Test**: A maintainer can run the documented contract checks and determine whether public C++/QML interfaces, protobuf communication, and example integration remain aligned.

**Acceptance Scenarios**:

1. **Given** a change to a public Editor, Core, or protobuf contract, **When** the contract checks are run, **Then** the affected compatibility impact and required example updates are visible.
2. **Given** an unchanged public contract, **When** the checks are run, **Then** they pass without requiring access to private implementation state.

### Edge Cases

- When Core is running in a separate process, the documented contract identifies connection setup, lifecycle status, reconnect behavior, and the full snapshot needed after reconnect.
- When the graph is invalid, Core rejects execution and exposes at least one actionable diagnostic; Editor may show earlier feedback but does not replace Core's decision.
- When the runtime catalog changes or a component package cannot be resolved, the boundary describes the failure and the information exposed to Editor.
- When a public contract changes incompatibly, the change is identified with a compatibility impact and migration expectation rather than being silently presented as compatible.
- When the example customizes QML modules, customization remains within the documented public surface and does not require direct mutation of domain state.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST define the responsibilities and non-responsibilities of Editor, Core runtime, and the integrating application in a single discoverable interface reference.
- **FR-002**: The interface reference MUST describe the public Editor contract for graph authoring, schema-driven property editing, validation feedback, persistence, catalog discovery, runtime control, and runtime observation.
- **FR-003**: The interface reference MUST describe the public Core contract for graph validation, package/catalog resolution, execution lifecycle, diagnostics, runtime observations, and full runtime snapshots.
- **FR-004**: The interface reference MUST identify the data exchanged at each Editor-Core boundary, including request/response operations, runtime event updates, status, diagnostics, and snapshot data.
- **FR-005**: The interface reference MUST state that Editor presentation and QML consumers use published mutation APIs and MUST NOT directly mutate domain state.
- **FR-006**: The interface reference MUST state that Core is authoritative for validation before execution and that invalid graphs, unresolved packages/dependencies, or incompatible contracts prevent execution with actionable diagnostics.
- **FR-007**: The interface reference MUST describe the supported reconnect behavior: after reconnection Editor obtains a full runtime snapshot and then continues receiving new updates; replay of historical events is not required.
- **FR-008**: The interface reference MUST identify public contract categories for C++, QML, protobuf communication, catalog data, and Graph Component packages, including the currently supported contract version for each category; it MUST NOT promise compatibility with older versions unless separately approved.
- **FR-008a**: When Editor and Core use incompatible or unsupported contract versions, the integration MUST reject the connection and expose an actionable diagnostic; it MUST NOT continue with reduced or automatically converted behavior. Contract compatibility is checked when connecting Editor to Core, not before each later runtime operation.
- **FR-009**: The example MUST document and demonstrate the supported integration path from application setup through Editor/QML use, Core runtime connection, representative graph operations, validation, execution control, and observation of runtime results; a running Core process is required for the primary demonstration.
- **FR-009a**: When Core is unavailable, the example MUST show a clear disconnected state and operation failure; it MUST NOT present standalone Editor behavior as runtime execution.
- **FR-010**: The example MUST demonstrate QML module customization without requiring the integrating application to access Editor or Core internal implementation details.
- **FR-011**: The project MUST provide focused contract or integration checks that verify the documented Editor-Core interactions and the example's use of public contracts.
- **FR-012**: The project MUST record the compatibility impact and migration guidance whenever a documented public Editor, Core, protobuf, catalog, or package contract changes.
- **FR-013**: The interface reference and example documentation MUST explicitly identify unresolved architecture decisions rather than silently defining them as public contracts.

### Key Entities

- **Editor Contract**: The public authoring, validation-feedback, persistence, catalog, runtime-control, and observation surface exposed to an integrating application.
- **Core Runtime Contract**: The public validation, resolution, execution, lifecycle, diagnostic, observation, and snapshot surface provided independently of the Editor.
- **Integration Application**: The host application that configures the libraries, exposes QML modules, and presents the Editor to end users without owning internal domain state.
- **Runtime Snapshot**: The complete current runtime state returned to Editor after connection or reconnect, including lifecycle status, diagnostics, catalog/deployment information, and runtime observations required by the Editor.
- **Public Contract**: A versioned and documented C++, QML, protobuf, catalog, or Graph Component package interface whose compatibility impact must be assessed when changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A new integrator can locate the Editor/Core/Example interface reference and identify the owner, inputs, outputs, and failure behavior for each primary workflow in under 10 minutes.
- **SC-002**: 100% of the primary workflows—authoring, validation, persistence, catalog discovery, runtime connection, deployment/execution control, reconnect, and runtime observation—have at least one documented acceptance example in the reference or example guide.
- **SC-003**: The example builds successfully in the project's supported build configuration and demonstrates at least one graph edit, one validation or execution decision, and one runtime observation using public contracts.
- **SC-004**: Contract and integration checks detect every intentionally introduced breaking change in the documented Editor-Core boundary across C++, QML, protobuf, and example integration fixtures.
- **SC-005**: Reviewers report no ambiguity about whether Editor or Core owns execution acceptance for all tested invalid-graph and unresolved-dependency scenarios.
- **SC-006**: Every public contract changed during implementation has a recorded compatibility classification and migration note before the feature is accepted.

## Assumptions

- The existing Editor, Core runtime, protobuf, and `customize_example` surfaces are the starting point; this feature clarifies and verifies them rather than introducing a second parallel integration model.
- The initial Editor-Core transport remains the constitutionally approved loopback Local TCP gRPC boundary and does not require authentication in this scope.
- The example is an integration reference for an embeddable Qt 6/C++/QML library, not a standalone IDE or a replacement for the product's public libraries.
- Existing unresolved architecture topics remain explicitly open unless separately approved; this feature does not settle component discovery source, schema format outside package contracts, threading/process model, removed-catalog-component behavior, or payload/duplicate-output rules.
- Documentation and checks may refer to concrete public names and contract files, but the requirements do not mandate a particular internal implementation.

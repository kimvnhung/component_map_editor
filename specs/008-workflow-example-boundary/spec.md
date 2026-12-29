# Feature Specification: Move Workflow Example Sources Out of Core and Editor Libraries

**Feature Branch**: `008-workflow-example-boundary`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "Di chuyển (refactor) toàn bộ source liên quan tới workflow example ra ngoài lib (core và editor)"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Build Domain-Neutral Libraries (Priority: P1)

As an integrating application developer, they can build the Core runtime and Editor libraries without compiling or linking workflow-example process definitions, providers, fixtures, or handlers.

**Why this priority**: The primary goal is to enforce the library/application boundary required by the project constitution and prevent example-domain behavior from becoming a library dependency.

**Independent Test**: Configure and build the Core and Editor library targets using only generic library sources; verify that no workflow-example source is part of either target and that the targets do not require example-only data or handlers.

**Acceptance Scenarios**:

1. **Given** the project source tree, **When** the Core and Editor target source manifests are inspected, **Then** no workflow-example implementation, fixture, or provider is listed in either library target.
2. **Given** a clean build environment, **When** the Core and Editor libraries are built without the example application target, **Then** both libraries build successfully without workflow-example files or definitions.
3. **Given** an integrating application, **When** it supplies its own registered process and Editor extension definitions, **Then** the libraries expose the generic contracts needed to consume them without source changes to Core or Editor.

---

### User Story 2 - Preserve the Workflow Demonstration (Priority: P1)

As a maintainer or evaluator, they can still build and run the workflow example after the sources are moved to the example/application layer.

**Why this priority**: Refactoring the boundary must not remove the existing demonstration or reduce its ability to prove the extension and runtime contracts.

**Independent Test**: Build the example application and run its focused workflow authoring and runtime tests; verify that the example registers its own workflow providers, process definitions, schemas, validation, fixtures, and handlers.

**Acceptance Scenarios**:

1. **Given** the workflow example target, **When** it is built with the moved sources, **Then** the target compiles and links with its domain-specific providers, process definitions, fixtures, and handlers.
2. **Given** a workflow graph with valid example components, **When** the example is launched or its focused tests run, **Then** the graph can be authored, validated, and executed as before.
3. **Given** the example target is not selected, **When** the generic libraries are built and tested, **Then** workflow-example tests and assets are not required for library success.

---

### User Story 3 - Verify the Boundary and Migration Surface (Priority: P2)

As a project maintainer, they receive clear automated evidence that workflow-example code remains owned by the application layer and that public contracts remain generic.

**Why this priority**: A repeatable boundary check prevents future changes from silently reintroducing domain-specific dependencies into Core or Editor.

**Independent Test**: Run the boundary and integration checks, inspect the target dependency graph, and confirm that the moved source inventory and compatibility impact are documented.

**Acceptance Scenarios**:

1. **Given** the library and example source inventories, **When** the boundary checks run, **Then** any workflow-specific file accidentally added to Core or Editor is reported as a failure.
2. **Given** an application using the generic registration contracts, **When** it registers a new domain process and matching Editor providers, **Then** the application can build and exercise the process without modifying library internals.
3. **Given** existing consumers of generic public APIs, **When** the refactor is applied, **Then** their source-level contracts remain compatible or the migration requirement is explicitly documented.

### Edge Cases

- A source file may be technically generic but contain workflow-specific identifiers, default data, or business rules; the boundary review must classify it by behavior, not only by directory.
- The example may share generic helpers with the libraries; shared helpers must remain domain-neutral and must not pull example-specific dependencies into a library target.
- A library build may accidentally succeed because generated or cached example artifacts are present; boundary checks must use a clean build configuration.
- The example may fail when built independently because it previously relied on private library implementation details; such reliance must be replaced with published contracts or remain explicitly out of scope for this refactor.
- Removing workflow sources from a target must not remove generic registration, lifecycle, validation, or orchestration capabilities required by other applications.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST classify every workflow-example source, provider, process definition, schema, fixture, handler, manifest, and documentation asset as application-owned or library-generic before the refactor is complete.
- **FR-002**: Core library targets MUST NOT compile, link, package, or require workflow-example-specific process definitions, business handlers, workflow providers, example fixtures, or example-only data.
- **FR-003**: Editor library targets MUST NOT compile, link, package, or require workflow-example-specific metadata providers, property schemas, connection policies, validation providers, execution semantics, or workflow UI behavior.
- **FR-004**: Workflow-example sources removed from Core or Editor MUST be relocated to the example/application layer with their build declarations, includes, manifests, and runtime wiring updated accordingly.
- **FR-005**: The example/application layer MUST register all relocated domain-specific definitions through the published generic Core and Editor extension or registration contracts.
- **FR-006**: The generic Core contracts MUST continue to support registering a stable process definition, its descriptor or schema, input/output contract, factory or handler contract, runtime context, and lifecycle outputs without embedding workflow business semantics.
- **FR-007**: The generic Editor contracts MUST continue to support registering component metadata, connection policies, property schemas, validation providers, action providers, and execution-semantics descriptors without hard-coded workflow knowledge.
- **FR-008**: The workflow example MUST preserve its existing supported authoring, validation, persistence, runtime execution, diagnostics, and observation behavior after relocation.
- **FR-009**: Library and example build configurations MUST make the dependency direction explicit: the example may depend on Core and Editor libraries, while Core and Editor libraries MUST NOT depend on the example.
- **FR-010**: Focused tests MUST verify both sides of the boundary: domain-neutral library builds and generic registration, plus workflow-example integration behavior in the application layer.
- **FR-011**: The project MUST document the source inventory, ownership decision, public contract compatibility impact, and any migration steps for consumers that previously included workflow-example sources from a library target.
- **FR-012**: The refactor MUST NOT change generic public behavior or introduce a dependency on Qt Widgets; any required public API or protobuf change MUST identify its compatibility impact and include contract tests.

### Key Entities *(include if feature involves data)*

- **Core Library**: The reusable runtime library that provides generic process registration, lifecycle, orchestration, validation, and execution contracts.
- **Editor Library**: The reusable authoring library that provides generic graph editing, metadata, schemas, validation, and extension registration contracts.
- **Workflow Example/Application Layer**: The build target and source ownership boundary that supplies workflow-specific processes, providers, schemas, handlers, fixtures, manifests, and demonstration wiring.
- **Generic Registration Contract**: The published contract used by an integrating application to register domain-specific runtime and Editor capabilities without changing library internals.
- **Source Ownership Inventory**: The documented classification of files and assets as library-generic or application/domain-specific, including their target membership.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A clean build of the Core and Editor library targets completes successfully with zero workflow-example source files, fixtures, manifests, or domain-specific definitions in their target source lists or link dependencies.
- **SC-002**: The workflow example builds and passes all focused authoring, validation, persistence, runtime execution, diagnostic, and observation tests with no loss of currently supported example behavior.
- **SC-003**: A boundary check detects 100% of workflow-example files intentionally classified as application-owned when they are added to a Core or Editor library target.
- **SC-004**: A minimal integrating application can register one new domain-specific process and its Editor metadata/schema/validation providers using only public generic contracts, without modifying any Core or Editor library source.
- **SC-005**: Existing consumers of unaffected generic public contracts require no source changes; any consumer that depended on moved example implementation details has a documented migration path before release.
- **SC-006**: Review of the final dependency graph shows a one-way dependency from the workflow example/application layer to Core and Editor, with no reverse dependency.

## Assumptions

- The current workflow example includes the sample workflow extension pack, workflow-specific validation and schema providers, process definitions and handlers, example fixtures, manifests, and related application wiring wherever those artifacts are presently located.
- Generic infrastructure that supports arbitrary registration, validation, orchestration, graph editing, and runtime communication remains in Core or Editor even if it was originally exercised by the workflow example.
- The existing `customize_example` target is the application-layer destination unless the implementation identifies a more suitable example-owned target for a specific runtime artifact.
- The refactor is source and build ownership work; it does not intentionally redesign user-facing workflow behavior or change generic protobuf semantics.
- Clean-build validation is performed without relying on stale generated files or previously built example artifacts.

## Compatibility and Scope Notes

This change reinforces the existing Core/Editor versus application boundary. Generic public registration contracts are retained as the integration surface. Workflow-specific implementation details are no longer treated as library-owned public dependencies. Any moved headers that were consumed directly by external applications must be replaced by application-owned copies or by the corresponding generic public contract, and that migration must be documented and tested.

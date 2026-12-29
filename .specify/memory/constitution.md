<!--
Sync Impact Report
- Version change: 2.2.0 -> 2.3.0
- Modified principles:
  - I. Explicit Core Runtime and Editor Boundaries (expanded with the library/application boundary
    and generic process registration/execution responsibilities)
  - V. Compatible Public Contracts and Integration (expanded with generic registration contracts
    and the prohibition on domain-specific implementations in Core and Editor)
- Added sections: None
- Removed sections: None
- Follow-up TODOs: None. The concrete threading/process model and discovery source remain open
  architecture decisions from the SRD and are not settled by this amendment.
-->

# Component Map Editor Constitution

## Core Principles

### I. Explicit Core Runtime and Editor Boundaries
The product MUST provide two distinct library responsibilities: Core runtime processes and
executes registered Graph Components, while Editor provides the primary QML modules for
authoring and validating Graphs. Editor MUST NOT be responsible for Graph execution. Core
runtime MUST be operable independently, including in a separate background process, and MUST
expose the communication needed for Editor to control and observe it. QML presentation MUST
use published mutation APIs rather than directly changing domain state.

Core and Editor MUST provide generic contracts, registries, lifecycle management, validation,
and orchestration mechanisms; they MUST NOT contain process, workflow, or business logic
specific to an example or application domain. Integrating applications MUST provide and
register domain-specific process definitions, metadata, schemas, providers, factories, or
handlers through public APIs. This boundary keeps editing independent of execution and
allows an integrating Qt application to use the libraries without depending on internal
implementation details.

### II. Graph Integrity and Schema-Driven Editing
Graph, Component, Connection, and Component configuration MUST be represented through
explicit domain contracts. Graph mutations MUST preserve valid identifiers and references
and MUST pass through the published mutation API. Property editing MUST be driven by
Component schemas rather than hard-coded forms. Validation MUST return diagnostics with
sufficient codes, severity, and context for callers to identify the cause. The Editor MUST
support selecting a source output key for a target property when the Connection is
compatible.

A Graph MAY be exported as a reusable Graph Component. Export MUST use an independent,
consistent snapshot and MUST NOT mutate the source Graph. A Graph Component MUST define
stable public identifiers, metadata, a versioned definition, and explicit public interfaces.
Data input/output ports and configuration properties MUST be separate interface categories,
each with its own schema and mapping rules to existing compatible objects in the internal
Graph. Public interface identifiers MUST be unique; missing or incompatible mapping targets
MUST cause validation failure rather than implicit conversion.

Graph Components MAY be nested. Their dependency graph MUST be acyclic. Export, import,
publication, and runtime validation MUST reject direct or indirect dependency cycles and
report a diagnostic that identifies the cycle path. These rules prevent ambiguous contracts,
recursive expansion, and runtime execution that cannot terminate.

### III. Independent Runtime and Protobuf/gRPC Communication
Editor and Core runtime communication MUST use Protocol Buffers contracts over gRPC through
one unified `RuntimeService`. Command and query operations MUST use request/response RPCs;
runtime updates MUST be available through server-streaming events, and the service MUST
provide a full runtime snapshot. The initial transport MUST use Local TCP bound only to
loopback and MUST NOT require authentication. Protobuf packages MUST be versioned, and
contract changes MUST preserve backward compatibility within supported versions. This
contract permits separate-process execution while keeping the integration boundary explicit.

### IV. Observable Runtime and Reconnect
Core runtime MUST expose lifecycle status, diagnostics, catalog information, and runtime
observations required by Editor. Editor MUST be able to connect and monitor runtime while
it is running. After a connection is re-established, Editor MUST obtain a full snapshot and
then continue receiving new events; replaying historical events is not required. Invalid
Graphs MUST NOT start execution and MUST expose at least one diagnostic explaining the
cause.

Core runtime MUST be authoritative for validation before execution. Editor MAY perform early
structural and UI validation, but MUST NOT represent that result as the final runtime
acceptance decision. Runtime validation MUST use the actual catalog, package store,
dependency closure, schemas, mappings, and instance configuration available to the runtime.
A failed resolution or incompatible contract MUST prevent execution and return actionable
diagnostics.

Graph Component definitions MUST be stored as versioned, immutable packages. The catalog
MUST advertise identifiers, versions, and metadata, while a configured shared package store
provides the definitions and dependencies to separate-process runtimes. Runtime MUST
resolve the selected package and its dependency closure before execution and MUST reject
missing packages or dependencies. A running deployment MUST pin the concrete versions it
resolved; catalog updates MUST NOT change an already-running deployment.

Instances MAY use a `latest` resolution policy. When a newer version is published, instances
using that policy MUST resolve to the newest available version for a subsequent open,
validation, or run, and the Editor MUST notify the user of the change. The runtime MUST
validate the newly resolved version and MUST reject incompatible schemas or mappings; it
MUST NOT silently convert data. The resolved versions and validation result MUST be recorded
in the deployment/runtime snapshot for diagnosis and reproducibility.

Diagnostics originating inside a Graph Component MUST preserve the parent instance identity
and an addressable path to the internal object, so the Editor can show the issue at the
outer instance and support navigation to the internal source when available.

### V. Compatible Public Contracts and Integration
Public C++ and QML APIs, protobuf schemas, Component catalog data, Graph Component package
contracts, and process registration contracts MUST be documented and tested. Catalog updates
MUST be validated before publication; a failed update MUST NOT replace the last valid
catalog. Graph Component packages MUST support both publication to the configured internal
catalog and portable export/import. Import and publication MUST validate package integrity,
required dependencies, interface schemas, mappings, and acyclic dependency closure before
making a package available.

Core MUST expose a generic registration path for process/component definitions. A registered
definition MUST have a stable type identifier, version, descriptor or schema, input/output
contract, and a factory or handler contract sufficient for runtime creation and invocation.
Registration MUST reject duplicate or incomplete definitions and MUST publish only validated
registrations. Runtime MUST resolve the registered definition, create the application-owned
handler, provide the runtime context and emitter required by the contract, and report
outputs or diagnostics through the generic lifecycle. Core MUST NOT encode the business
semantics of a registered handler.

Editor MUST expose generic registration paths for component metadata, connection policies,
property schemas, validation providers, action providers, and execution-semantics
 descriptors. These registrations MUST drive palette, schema form, authoring, and early
validation behavior without hard-coded domain forms or workflows. Editor MUST NOT execute
domain business processes.

Graph Component instances MUST be usable through the Editor as ordinary Components, including
Palette discovery, add/drag, selection, movement, deletion, undo/redo, property editing,
Connection creation, and Graph persistence. Their internal implementation MUST remain
encapsulated from the parent Graph model. The project MUST include a buildable
`customize_example` that demonstrates integrating and customizing Editor QML modules. Any
process, workflow, provider, fixture, or handler specific to `customize_example` MUST remain
owned by the example/application layer and MUST NOT become a Core or Editor library
dependency. Public contracts MUST remain independent of Qt Widgets. Changes to public APIs,
protobuf contracts, package contracts, or registration contracts MUST state their
compatibility impact and include appropriate contract and integration tests.

## Product and Technical Constraints

The product is an embeddable Qt 6/C++/QML library, not a standalone IDE. Its public editing
surface includes GraphCanvas, Palette, PropertyPanel, and ExecutionPanel. GraphCanvas MUST
support grid display, pan, zoom, selection, movement, and Connection creation/removal;
PropertyPanel MUST render schema-based configuration; the library MUST support Graph
persistence through its API and runtime catalog discovery/update while the application is
running.

The initial Editor-to-Core runtime transport is gRPC over Local TCP loopback. Core runtime
MUST bind only to loopback; authentication is not required in this initial scope. The
architecture MUST allow Core runtime to execute in another process, but MUST NOT imply
mandatory network-distributed runtime deployment. A shared package store MUST be configurable
for deployments where Editor and Core runtime execute in separate processes; its physical
storage technology and package file format are implementation decisions that MUST preserve
the package and dependency guarantees in this constitution.

Core and Editor MUST remain domain-neutral. Domain-specific process definitions,
implementation handlers, workflow rules, fixtures, and example data MUST be supplied by an
integrating application through the public registration contracts. Library targets MUST NOT
depend on `customize_example` or on domain-specific example artifacts. Adding a new process
or Component MUST be possible by registration and extension, without modifying GraphCanvas,
Palette, PropertyPanel, Core executor, or Editor internals.

The following architecture decisions remain unresolved and MUST NOT be treated as settled
implementation requirements until approved: Component discovery source; Component schema
format and versioning outside the Graph Component package contract; threading/process model
for catalog loading and execution; behavior when a Component in a Graph is removed from the
catalog; and payload contract and duplicate output-key rules. Designs and implementation
plans MUST identify these as open decisions when they are relevant. These open decisions
MUST NOT weaken the explicit Graph Component or generic registration requirements in the
Core Principles.

## Development Workflow and Quality Gates

Every feature proposal MUST identify the affected library boundary, public API or protobuf
contract, Graph or runtime data involved, compatibility impact, and whether the change is
library-generic or application/domain-specific. Changes MUST include focused tests at the
appropriate unit, QML, contract, or integration level. Contract tests MUST cover protobuf
compatibility, registration validation, handler creation/invocation contracts, and
Editor-to-Core runtime communication. Integration tests MUST cover Graph authoring and
validation, persistence, catalog updates, runtime commands and observations, and reconnect
snapshot behavior.

Domain-specific process examples MUST be tested at the application/example layer. They MUST
not require adding domain-specific behavior to Core or Editor. Library tests MUST verify that
an application can register a definition and execute it through the generic Core path, and
that Editor provider registration drives authoring and validation without hard-coded domain
knowledge.

Graph Component tests MUST cover source-snapshot immutability; portable export/import and
catalog publication; interface mapping and schema/type incompatibilities; missing packages
and dependencies; direct and indirect dependency cycles; runtime-authoritative validation;
`latest` resolution and notification; version pinning for an active deployment; ordinary
Editor operations; persistence; and nested diagnostic paths.

Acceptance checks MUST verify that invalid Graphs cannot start, runtime status is observable,
failed catalog updates preserve the last valid catalog, generic process registration and
execution work without library changes, and `customize_example` builds and demonstrates QML
module integration/customization. Reviewers MUST check conformance with this constitution
and the SRD/SDD. Any proposed divergence MUST be resolved by updating the relevant
specification or constitution before implementation is approved; unresolved architecture
topics MUST remain explicitly open rather than being silently decided in code.

## Governance

This constitution is the authoritative governance document for the Component Map Editor.
It governs engineering practices and MUST remain consistent with approved product
requirements in the SRD and architecture description in the SDD. If the documents conflict,
the conflict MUST be resolved explicitly; implementation plans MUST NOT silently override
approved product requirements.

Amendments MUST include a written rationale, an updated Sync Impact Report, affected
principles and contracts, compatibility consequences, and corresponding test and
documentation changes. The project owner MUST review and approve an amendment before it is
committed. Specifications, implementation plans, and code reviews MUST check compliance
with this constitution. An exception MUST document its scope, rationale, risks, owner, and
review or removal date.

Constitution versions use semantic versioning. A MAJOR increment removes or incompatibly
redefines a principle or product boundary. A MINOR increment adds a principle or materially
expands governance requirements. A PATCH increment clarifies wording without changing
meaning. The ratification date records original adoption; the last-amended date records the
latest approved amendment, both in ISO format. Compliance MUST be reviewed during planning
and code review, and every public API, contract, or registration change MUST state its
compatibility and migration strategy.

**Version**: 2.3.0 | **Ratified**: 2026-11-04 | **Last Amended**: 2026-12-29

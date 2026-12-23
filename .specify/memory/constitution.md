<!--
Sync Impact Report
- Version change: 2.0.0 -> 2.1.0
- Modified principles:
  - I. Contract-First Module Boundaries -> I. Explicit Core Runtime and Editor Boundaries
  - II. Unified Component Catalog -> II. Graph Integrity and Schema-Driven Editing
  - III. Immutable Deployment and Independent Runtime -> III. Independent Runtime and Protobuf/gRPC Communication
  - IV. Reliable Runtime Semantics and Recovery -> IV. Observable Runtime and Reconnect
  - V. Observable, Portable, and Compatible Infrastructure -> V. Compatible Public Contracts and Integration
- Added sections: Product and Technical Constraints; Development Workflow and Quality Gates
- Removed sections: Scope and Product Boundaries; Required Contracts and Data Model
- Follow-up TODOs: None. Five architecture topics remain unresolved per SRD §10 and are explicitly
  required to remain open until approved.
-->

# Component Map Editor Constitution

## Core Principles

### I. Explicit Core Runtime and Editor Boundaries
The product MUST provide two distinct library responsibilities: Core runtime processes and
executes Graphs, while Editor provides the primary QML modules for authoring and validating
Graphs. Editor MUST NOT be responsible for Graph execution. Core runtime MUST be operable
independently, including in a separate background process, and MUST expose the communication
needed for Editor to control and observe it. QML presentation MUST use published mutation
APIs rather than directly changing domain state. This boundary keeps editing independent of
execution and allows an integrating Qt application to use the libraries without depending
on internal implementation details.

### II. Graph Integrity and Schema-Driven Editing
Graph, Component, Connection, and Component configuration MUST be represented through
explicit domain contracts. Graph mutations MUST preserve valid identifiers and references
and MUST pass through the published mutation API. Property editing MUST be driven by
Component schemas rather than hard-coded forms. Validation MUST return diagnostics with
sufficient codes, severity, and context for callers to identify the cause. The Editor MUST
support selecting a source output key for a target property when the Connection is
compatible. These rules keep the model, editor, validation, and runtime interpretations
consistent.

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
cause. These requirements make runtime state observable without making Editor the owner of
execution.

### V. Compatible Public Contracts and Integration
Public C++ and QML APIs, protobuf schemas, and Component catalog data MUST be documented and
tested. Catalog updates MUST be validated before publication; a failed update MUST NOT
replace the last valid catalog. The project MUST include a buildable `customize_example`
that demonstrates integrating and customizing Editor QML modules. Public contracts MUST
remain independent of Qt Widgets. Changes to public APIs or protobuf contracts MUST state
their compatibility impact and include appropriate contract and integration tests.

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
mandatory network-distributed runtime deployment.

The following architecture decisions remain unresolved and MUST NOT be treated as settled
implementation requirements until approved: Component discovery source; Component schema
format and versioning; threading/process model for catalog loading and execution; behavior
when a Component in a Graph is removed from the catalog; and payload contract and duplicate
output-key rules. Designs and implementation plans MUST identify these as open decisions
when they are relevant.

## Development Workflow and Quality Gates

Every feature proposal MUST identify the affected library boundary, public API or protobuf
contract, Graph or runtime data involved, and compatibility impact. Changes MUST include
focused tests at the appropriate unit, QML, contract, or integration level. Contract tests
MUST cover protobuf compatibility and Editor-to-Core runtime communication. Integration
tests MUST cover Graph authoring and validation, persistence, catalog updates, runtime
commands and observations, and reconnect snapshot behavior.

Acceptance checks MUST verify that invalid Graphs cannot start, runtime status is observable,
failed catalog updates preserve the last valid catalog, and `customize_example` builds and
demonstrates QML module integration/customization. Reviewers MUST check conformance with
this constitution and the SRD. Any proposed divergence MUST be resolved by updating the
relevant specification or constitution before implementation is approved; unresolved
architecture topics MUST remain explicitly open rather than being silently decided in code.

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
and code review, and every public API or contract change MUST state its compatibility and
migration strategy.

**Version**: 2.1.0 | **Ratified**: 2026-11-04 | **Last Amended**: 2026-12-23

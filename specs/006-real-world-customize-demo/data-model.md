# Data Model: Real-World Customize Example Demonstration

This model describes the data the example must present and validate. It does not prescribe a package file format or storage technology.

## Workflow Graph

A directed graph containing component instances and connections for the sample-record pipeline.

| Field | Meaning | Validation |
|---|---|---|
| Graph identity | Stable identity for the authored workflow | Required for persistence/deployment references |
| Title | Human-readable pipeline name | Non-empty in the documented sample |
| Components | Configured component instances | Each instance has a unique identity and a supported type |
| Connections | Directed links between component ports | Endpoints must exist and be compatible |
| Start component | Pipeline entry point where required by the runtime contract | Must refer to a component in the graph |
| Version | Version supplied for deployment/reproducibility | Must be present for runtime deployment |

## Component Instance

An instance of an available component type, including sample pipeline components and reusable Graph Component instances.

| Field | Meaning | Validation |
|---|---|---|
| Identity | Unique graph-local instance identity | Unique within graph |
| Type identity | Component type or reusable package identity | Must resolve in the applicable editor/runtime catalog |
| Configuration | Values accepted by the component's property schema | Must satisfy schema and runtime validation |
| Position and dimensions | Editor presentation geometry | Preserved by graph persistence; not execution semantics |

## Sample Record Set

Included deterministic records used as pipeline input, with no external source dependency.

| Field | Meaning | Validation |
|---|---|---|
| Record identity | Stable sample record key | Unique within the included fixture |
| Input fields | Values read by ingest and transform steps | Match the sample pipeline's declared input contract |
| Expected result | Expected transformed/validated outcome used by checks | Deterministic for the documented input |
| Export representation | Observable output produced by the pipeline | Matches the documented output contract |

Exact field names and values are implementation-owned but must be documented alongside the fixture and stable across a run.

## Connection

A directed relationship from a source component output to a target component input/property.

| Field | Meaning | Validation |
|---|---|---|
| Identity | Connection identifier | Unique within graph |
| Source and target | Component/port endpoints | Both endpoints exist and are type/policy compatible |
| Output key | Selected source output when a source exposes multiple keys | Must be a supported key; no implicit conversion is allowed |

## Graph Component Package

A versioned, immutable reusable definition exported from a graph snapshot, with explicit public interfaces and dependency closure. Existing graph JSON export is not this entity.

| Field | Meaning | Validation |
|---|---|---|
| Stable identity and version | Package identity and immutable version | Required; concrete versions identify immutable definitions |
| Metadata | Name, description, and discoverability information | Required fields validated before import/publication |
| Definition snapshot | Internal graph definition independent of later source edits | Export must not mutate source graph |
| Public data interfaces | Exposed input/output ports and their schemas | Stable unique public identifiers; mappings resolve to compatible internal objects |
| Public configuration interfaces | Exposed configurable properties and schemas | Separate from data ports; mappings resolve to compatible internal properties |
| Dependencies | Package identities and requested versions | Full closure resolves; missing dependencies and cycles are rejected |
| Integrity information | Information needed to reject corrupted/incomplete imports | Validated before package availability/publication |
| Resolution policy | Exact version or `latest` where supported | Runtime records concrete resolved version; active deployment remains pinned |

## Catalog Entry

An advertised package descriptor that points to a validated immutable package in the configured package store.

| Field | Meaning | Validation |
|---|---|---|
| Package identity/version | Selects a package definition | Must resolve to an available package |
| Metadata | Display and discovery attributes | Must match validated package metadata |
| Availability/diagnostics | Publication state and validation feedback | Failed updates do not replace the last valid catalog |

## Diagnostic

An actionable editor or runtime issue.

| Field | Meaning | Validation |
|---|---|---|
| Code and severity | Stable classification and urgency | Required for contract-level diagnostics where supplied |
| Message | Human-readable cause | Must not imply success for a rejected operation |
| Graph/component identity | Affected outer object | Required when applicable |
| Nested path | Address to internal package object | Preserved for nested Graph Component failures where available |
| Origin | Editor advisory or Core authoritative runtime result | UI must distinguish these origins |

## Runtime Deployment

A graph accepted and staged/activated by Core for execution.

| Field | Meaning | Validation |
|---|---|---|
| Graph identity/version | Deployed workflow reference | Must match submitted graph |
| Resolved package versions | Concrete package/dependency closure | Recorded for reproducibility and pinned for active deployment |
| Lifecycle state | Core-reported deployment/execution state | Displayed from runtime status, not inferred by Editor |
| Observations | Component statuses, logs, events, diagnostics, rejections | Displayed with source and operation result |

## Relationships and lifecycle

- Workflow Graph contains Component Instances and Connections.
- Connections reference source and target Component Instances.
- A Graph Component Package contains an immutable definition snapshot and may depend on other packages; package dependency relationships must be acyclic.
- A Catalog Entry advertises a validated package version stored in the configured package store.
- A Runtime Deployment references a Workflow Graph and records concrete resolved package versions.
- Editor advisory validation and Core authoritative validation produce Diagnostics with distinct origins.
- Package lifecycle: graph snapshot → validate interfaces/mappings/dependencies/integrity → portable export or catalog publication → import/resolve → instance in parent graph → runtime validation/deployment. Failed validation/publication does not make an invalid package available.

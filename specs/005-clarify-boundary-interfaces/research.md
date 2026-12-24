# Research: Editor–Core–Example Boundary Interfaces

## Decision 1: Use a dedicated canonical interface reference linked from the root README

- **Decision**: Add one project documentation entry point for the Editor, Core runtime, and `customize_example` boundary. Link it from `README.md`; keep detailed contract artifacts alongside the feature plan and reference the stable project documentation from them.
- **Rationale**: Integrators need one discoverable source of truth, while implementation headers and protobuf comments remain useful local references rather than the complete integration guide.
- **Alternatives considered**:
  - Root README only: too dense and difficult to evolve.
  - Source comments only: hard to discover and does not explain cross-library workflows.
  - Generated reference only: generated output cannot adequately describe ownership, failure semantics, and example flows without curated guidance.

## Decision 2: Treat the existing facade, manager, QML modules, and runtime protobuf services as the public boundary

- **Decision**: Document `ComponentMapEditorFacade` and `ComponentMapEditorManager` as the application-facing C++ surfaces, the published QML module surface as the presentation contract, and `RuntimeControl`, `RuntimeQuery`, and `RuntimeEvents` as the current Core communication contract.
- **Rationale**: These surfaces already exist in the repository and are covered by focused tests. The feature clarifies the current boundary instead of introducing a parallel gateway.
- **Alternatives considered**:
  - Expose internal models and services directly: violates the explicit boundary principle and increases coupling.
  - Add a new transport abstraction: unnecessary scope expansion for a documentation-and-contract clarification feature.

## Decision 3: Make Core authoritative for execution acceptance and fail closed on connection-version mismatch

- **Decision**: The Editor may provide early UI feedback, but Core decides whether a graph can execute. Editor/Core connection negotiation rejects unsupported protocol versions with an actionable diagnostic; no reduced-capability or automatic conversion mode is documented.
- **Rationale**: This prevents misleading execution state and follows the constitution's runtime-authoritative validation requirement. The clarified feature requires mismatch checks at connection time.
- **Alternatives considered**:
  - Continue with reduced capabilities: risks inconsistent semantics.
  - Automatically convert contracts: hides incompatible data and violates no-silent-conversion expectations.
  - Check only after an operation fails: produces poor diagnostics and unsafe ambiguity.

## Decision 4: Keep the example Core-dependent for its primary runtime demonstration

- **Decision**: `customize_example` demonstrates editor setup and QML customization, then connects to a running Core process for catalog, deployment, lifecycle, and observation workflows. It explicitly shows disconnected/error state when Core is unavailable.
- **Rationale**: This proves the Editor/Core separation and avoids presenting Editor-side validation as execution acceptance.
- **Alternatives considered**:
  - Editor-only primary demo: does not prove the runtime boundary.
  - Equal Editor-only and connected modes: increases scope and leaves the primary integration path ambiguous.

## Decision 5: Preserve unresolved architecture decisions as explicit open topics

- **Decision**: The reference and plan will call out component discovery source, schema format/versioning outside package contracts, catalog/execution threading model, removed-catalog-component behavior, and payload/duplicate-output rules as unresolved.
- **Rationale**: The constitution requires these decisions to remain visible rather than being silently settled by documentation or implementation.
- **Alternatives considered**:
  - Choose defaults in this feature: would expand scope and create governance drift.

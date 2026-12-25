# Research: Real-World Customize Example Demonstration

## Decision: Extend the existing example and public integration path

**Rationale**: The repository already has `customize_example`, an application-facing facade, a runtime manager, editor QML modules, component providers, and authoring/runtime tests. The feature should extend this integration sample rather than create another product.

**Alternatives considered**: A separate sample application was rejected because the specification explicitly targets `customize_example` and the project already documents it as the integration surface.

Evidence: `customize_example/main.cpp`, `customize_example/qml/Main.qml`, `customize_example/CMakeLists.txt`, `component_map_editor/EditorFacade.h`, `component_map_editor/componentmapeditormanager.h`, and `docs/editor-core-example-interfaces.md`.

## Decision: Model a deterministic sample-record pipeline with Core-owned execution

**Rationale**: Included sample records make the user journey repeatable and independent of external credentials/network. Existing architecture assigns execution, authoritative validation, deployment, and observations to Core; editor-only checks must remain advisory.

**Alternatives considered**: An external-only data source was rejected because it makes the primary workflow environment-dependent. An offline-only execution simulation was rejected because it would blur the Editor/Core boundary.

Evidence: Feature clarifications in `spec.md`; `customize_example/REAME.md`; `specs/005-clarify-boundary-interfaces/contracts/example-integration-contract.md`; `docs/editor-core-example-interfaces.md`.

## Decision: Reuse Editor facade/controller and schema-based providers for authoring

**Rationale**: The public path exposes create/configure/connect/validate operations, undo stack, type registry, property schema registry, and JSON graph persistence. Existing tests establish focused authoring coverage through the facade. QML must use published mutation APIs, not direct domain mutation.

**Alternatives considered**: Direct graph mutation from QML or a separate authoring implementation was rejected because it violates the project constitution and public contract.

Evidence: `component_map_editor/EditorFacade.h`, `component_map_editor/services/GraphEditorController.h`, `component_map_editor/services/ExportService.h`, `tests/tst_CustomizeExampleAuthoring.cpp`, `specs/005-clarify-boundary-interfaces/contracts/editor-contract.md`.

## Decision: Treat reusable Graph Component packages as an implementation gap, not as existing graph JSON support

**Rationale**: Existing `ExportService` serializes/imports a whole `GraphModel` as JSON. Runtime `ComponentCatalog` stores `ComponentDescriptor` values, and `FlattenCompiler` handles nested deployment graph compilation. No package manifest/schema or package import/export/publication service was found in editor, runtime, or protobuf source. Graph JSON, catalog descriptors, and nested graph compilation do not fulfill portable versioned package export/import/publication.

**Alternatives considered**: Re-labeling graph JSON or descriptors as a Graph Component package was rejected because it would overstate integrity, interface, dependency-closure, and publication guarantees.

**Planning consequence**: Phase 1 contract artifacts must describe the required package contract at a requirements level and explicitly flag the missing production surface. A plan for this full feature must include the package capability work or document an approved scope change before acceptance; implementation details such as physical package format/store remain open unless separately approved.

Evidence: `component_map_editor/services/ExportService.h`; `component_map_runtime/include/component_map_runtime/ComponentCatalog.h`; `component_map_runtime/include/component_map_runtime/FlattenCompiler.h`; `proto/graph.proto`; runtime protobuf files under `proto/runtime/`; SDD and constitution requirements referenced by `spec.md`.

## Decision: Use existing build and test conventions; keep runtime startup command unresolved

**Rationale**: Root CMake declares CMake 3.21, C++17, Qt 6.5+, and dependencies Qt6 Core/Quick/QuickControls2, SQLite3, gRPC, and Protobuf. Example, tests, and runtime are optional CMake features. Tests use CTest and Qt Test. Existing quickstart gives a configure/build/ctest flow but does not establish a supported Core startup invocation, so the plan must not invent one.

**Alternatives considered**: Hard-coding an assumed runtime executable/command was rejected because documented evidence is insufficient. Resolve it from target/runtime implementation during tasks and document an explicit supported command before claiming end-to-end quickstart readiness.

Evidence: root `CMakeLists.txt`; `tests/CMakeLists.txt`; `specs/005-clarify-boundary-interfaces/quickstart.md`; `customize_example/CMakeLists.txt`.

## Decision: Preserve open architecture decisions

**Rationale**: The constitution explicitly leaves discovery source, external component schema/versioning, catalog/execution threading, catalog-removal behavior, and payload/output-key rules unresolved. The demo and plan must not silently choose these.

**Alternatives considered**: Resolving these as incidental implementation choices was rejected by constitution governance.

Evidence: `.specify/memory/constitution.md` section “Product and Technical Constraints”; `docs/editor-core-example-interfaces.md` “Open architecture decisions”.

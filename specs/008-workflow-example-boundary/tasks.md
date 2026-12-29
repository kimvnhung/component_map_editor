---

description: "Executable task list for moving workflow example sources out of Core and Editor libraries"
---

# Tasks: Move Workflow Example Sources Out of Core and Editor Libraries

**Input**: Design documents from `/specs/008-workflow-example-boundary/`

**Prerequisites**: `plan.md`, `spec.md`, `research.md`, `data-model.md`, `contracts/`, and `quickstart.md`

**Tests**: Included because FR-010 explicitly requires generic boundary, registration, and workflow-example integration tests.

**Organization**: Tasks are grouped by user story so each story can be implemented and validated independently after the foundational ownership work.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish the source inventory and target-level baseline before moving implementation files.

- [X] T001 Record the complete workflow/example source inventory and current target membership in `specs/008-workflow-example-boundary/data-model.md`
- [X] T002 [P] Search all repository consumers of `Sample*`, `BuiltinFactoryExtension`, `RecordPipelineExtension`, and `OrderFulfillmentExtension` headers and record migration cases in `specs/008-workflow-example-boundary/research.md`
- [X] T003 [P] Inspect `proto/CMakeLists.txt` and classify `proto/order_fulfillment.proto` and `proto/pipeline_record.proto` as generic or example-owned inputs in `specs/008-workflow-example-boundary/data-model.md`
- [X] T004 [P] Add the boundary, generic registration, and example integration rules to `specs/008-workflow-example-boundary/contracts/library-boundary.md`, `specs/008-workflow-example-boundary/contracts/generic-registration.md`, and `specs/008-workflow-example-boundary/contracts/example-integration.md`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Preserve generic registration capabilities and establish target ownership before story-specific relocation.

**⚠️ CRITICAL**: Complete this phase before implementing user stories.

- [X] T005 Remove workflow/sample source entries from the `COMPONENT_MAP_EDITOR_HEADERS` and `COMPONENT_MAP_EDITOR_SOURCES` manifests in `component_map_editor/CMakeLists.txt` while retaining all generic contracts and infrastructure
- [X] T006 Remove `BuiltinFactoryExtension`, `RecordPipelineExtension`, and `OrderFulfillmentExtension` entries from `COMPONENT_MAP_RUNTIME_HEADERS` and `COMPONENT_MAP_RUNTIME_SOURCES` in `component_map_runtime/CMakeLists.txt`
- [X] T007 Remove example extension includes and direct registrations from `component_map_runtime/main.cpp`, leaving the generic runtime server composition domain-neutral
- [X] T008 [P] Add a dedicated example/domain protobuf target in `proto/CMakeLists.txt` for `proto/order_fulfillment.proto` and `proto/pipeline_record.proto`, keeping generic protobuf targets free of those inputs
- [X] T009 [P] Define the example-owned editor and runtime target structure in `customize_example/CMakeLists.txt`, including explicit include directories and links to `cme_editor_ui_module`, `cme_runtime_core`, and the example/domain protobuf target
- [X] T010 [P] Create the example-owned runtime composition entry point under `customize_example/runtime/main.cpp` and document its target registration order in `specs/008-workflow-example-boundary/contracts/example-integration.md`
- [X] T011 Add a generic registration contract test in `tests/tst_GenericRegistrationBoundary.cpp` covering complete descriptor registration, duplicate/incomplete rejection, application-owned handler creation, runtime context/emitter lifecycle, outputs, and structured diagnostics

**Checkpoint**: Generic Core/Editor manifests no longer own workflow code, generic registration remains testable, and the example target structure can receive moved sources.

---

## Phase 3: User Story 1 - Build Domain-Neutral Libraries (Priority: P1) 🎯 MVP

**Goal**: Build Core and Editor without compiling, linking, or requiring workflow-example implementations or assets.

**Independent Test**: From a clean build directory, configure with `CME_BUILD_EXAMPLES=OFF`, build Core/Editor and generic tests, and verify boundary scans find no forbidden source paths or dependencies.

### Tests for User Story 1

- [X] T012 [P] [US1] Add a source-manifest boundary test in `tests/tst_LibraryBoundary.cpp` that rejects `sample_pack`, workflow identifiers, example fixtures/manifests, moved runtime extensions, and domain protobuf paths in Core/Editor target manifests
- [X] T013 [P] [US1] Add a generic non-workflow application registration fixture in `tests/tst_GenericRegistrationBoundary.cpp` that links only generic library targets and local test doubles
- [X] T014 [P] [US1] Add clean library-only configure/build/CTest commands and expected results to `specs/008-workflow-example-boundary/quickstart.md`

### Implementation for User Story 1

- [X] T015 [US1] Verify `component_map_editor/CMakeLists.txt` retains only generic contracts, registries, adapters, models, services, and UI sources after sample-pack removal
- [X] T016 [US1] Verify `component_map_runtime/CMakeLists.txt` retains only generic runtime registry, handler, context, engine, deployment, persistence, catalog, discovery, package, and transport sources
- [X] T017 [US1] Update `proto/CMakeLists.txt` and dependent target links so `cme_editor_core` and `cme_runtime_core` do not transitively expose example/domain generated protobuf headers
- [X] T018 [US1] Register `tst_LibraryBoundary` and `tst_GenericRegistrationBoundary` in `tests/CMakeLists.txt` with only generic library dependencies
- [X] T019 [US1] Run the clean library-only build and generic test suite from `build/workflow-boundary-libraries` and resolve any dependency or generated-artifact leakage

**Checkpoint**: User Story 1 is independently complete when generic libraries build and generic registration tests pass with examples disabled.

---

## Phase 4: User Story 2 - Preserve the Workflow Demonstration (Priority: P1)

**Goal**: Relocate example providers, handlers, protobufs, manifests, and fixtures while preserving authoring, validation, persistence, runtime execution, diagnostics, and observation behavior.

**Independent Test**: Build the example-enabled targets and run focused example authoring and runtime tests; verify all moved registrations occur from application-owned targets.

### Tests for User Story 2

- [X] T020 [P] [US2] Move or retarget sample-pack contract tests in `tests/tst_ExtensionContractRegistry.cpp`, `tests/tst_ExtensionStartupLoader.cpp`, `tests/tst_CompatibilityMigrationToolkit.cpp`, and `tests/tst_PropertySchemaRegistry.cpp` to explicit example-owned source/target dependencies
- [X] T021 [P] [US2] Retarget pipeline and runtime extension tests in `tests/tst_RuntimeCorePhase3.cpp`, `tests/tst_RuntimeExtensionPhase4.cpp`, and `tests/tst_OrderFulfillmentRuntime.cpp` to the example runtime target and domain protobuf target
- [X] T022 [P] [US2] Extend `tests/tst_CustomizeExampleAuthoring.cpp` and `tests/tst_PropertySchemaNormalizedRowBaseline.cpp` to validate moved workflow providers through the application-owned extension pack

### Implementation for User Story 2

- [X] T023 [P] [US2] Move `component_map_editor/extensions/sample_pack/SampleActionProvider.{h,cpp}`, `SampleComponentTypeProvider.{h,cpp}`, `SampleConnectionPolicyProvider.{h,cpp}`, `SampleExecutionSemanticsProvider.{h,cpp}`, `SamplePropertySchemaProvider.{h,cpp}`, `SampleValidationProvider.{h,cpp}`, and `SampleExtensionPack.{h,cpp}` into `customize_example/src/extensions/sample_pack/`
- [X] T024 [P] [US2] Move `component_map_editor/extensions/sample_pack/built_in_validation_providers/WorkflowConnectionValidationProvider.{h,cpp}`, `WorkflowStructureValidationProvider.{h,cpp}`, `WorkflowTopologyValidationProvider.{h,cpp}`, and `WorkflowValidationProvider.{h,cpp}` into the example-owned sample-pack directory
- [X] T025 [P] [US2] Move `component_map_editor/extensions/sample_pack/manifest.sample.workflow.json` and `manifest.sample.workflow.legacy_v0.json` into `customize_example/src/extensions/manifests/` and update manifest copying in `customize_example/CMakeLists.txt`
- [X] T026 [US2] Update `customize_example/main.cpp` and `customize_example/src/extensions/providers/customizeextensionpack.cpp` to register all application-owned providers through the generic Editor contracts without including library-owned sample paths
- [X] T027 [US2] Move `component_map_runtime/include/component_map_runtime/BuiltinFactoryExtension.h`, `RecordPipelineExtension.h`, and `OrderFulfillmentExtension.h` plus their `.cpp` files into `customize_example/runtime/extensions/`
- [X] T028 [US2] Implement example runtime registration in `customize_example/runtime/main.cpp` or the selected example runtime composition target using `makeBuiltinFactoryExtension`, `makeRecordPipelineExtension`, and `makeOrderFulfillmentExtension`
- [X] T029 [US2] Link moved runtime extensions against `cme_runtime_core` and the domain protobuf target in `customize_example/CMakeLists.txt` or the dedicated example runtime CMake target
- [X] T030 [US2] Update include paths and test source lists for moved headers in `tests/CMakeLists.txt` and all affected test files without adding workflow sources back to Core/Editor targets
- [X] T031 [US2] Preserve example fixture and manifest ownership in `customize_example/src/fixtures/`, `customize_example/src/extensions/manifests/`, and `customize_example/docs/`, including the existing order and pipeline demonstration documentation
- [X] T032 [US2] Build `customize_example_app`, the example runtime target, and focused example tests from `build/workflow-boundary-example`, then run `ctest --test-dir build/workflow-boundary-example --output-on-failure`

**Checkpoint**: User Story 2 is independently complete when the example builds and its focused authoring/runtime behavior passes without any reverse library dependency.

---

## Phase 5: User Story 3 - Verify the Boundary and Migration Surface (Priority: P2)

**Goal**: Provide repeatable evidence for ownership, dependency direction, generic integration, and migration of direct implementation-header consumers.

**Independent Test**: Run the boundary checks and dependency graph inspection from clean builds, then confirm migration documentation covers every moved implementation surface.

### Tests for User Story 3

- [X] T033 [P] [US3] Add a dependency-graph assertion script/test at `tests/check_workflow_boundary.cmake` that fails on Core/Editor reverse edges to `customize_example` or example/domain protobuf targets
- [X] T034 [P] [US3] Add a moved-header consumer scan at `tests/check_moved_workflow_headers.cmake` covering `Sample*`, `BuiltinFactoryExtension`, `RecordPipelineExtension`, and `OrderFulfillmentExtension`
- [X] T035 [P] [US3] Add migration and compatibility assertions to `tests/tst_Phase6CutoverReadiness.cpp` for generic consumers and application-owned moved implementation headers

### Implementation for User Story 3

- [X] T036 [US3] Document the final source ownership inventory, target dependency direction, and compatibility impact in `specs/008-workflow-example-boundary/data-model.md` and `specs/008-workflow-example-boundary/contracts/library-boundary.md`
- [X] T037 [US3] Document migration from moved implementation headers to application-owned targets or generic contracts in `customize_example/docs/WORKFLOW_BOUNDARY_MIGRATION.md`
- [X] T038 [US3] Add boundary and migration checks to `tests/CMakeLists.txt` and the project CTest registration so they run in the example-enabled validation workflow
- [X] T039 [US3] Generate and inspect `build/workflow-boundary-example/dependencies.dot`, confirming application-to-library edges only, and record the verification procedure in `specs/008-workflow-example-boundary/quickstart.md`
- [X] T040 [US3] Execute every scenario in `specs/008-workflow-example-boundary/quickstart.md` from clean build directories and resolve all boundary, registration, migration, and regression failures

**Checkpoint**: User Story 3 is independently complete when boundary checks catch reintroduction, generic registration is proven, and migration guidance is complete.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Final documentation, compatibility, and quality-gate verification across all stories.

- [X] T041 [P] Update `specs/008-workflow-example-boundary/research.md` with final target names, resolved ownership decisions, and rejected alternatives after implementation
- [X] T042 [P] Update `specs/008-workflow-example-boundary/quickstart.md` with actual example runtime target names and final build/test commands
- [X] T043 [P] Review public headers and generated protobuf target exports for accidental example-only exposure and record compatibility impact in `specs/008-workflow-example-boundary/plan.md`
- [X] T044 Run the full requested clean library-only and example-enabled CTest suites and record results against SC-001 through SC-006 in `specs/008-workflow-example-boundary/checklists/requirements.md`
- [X] T045 Review all changed CMake manifests and source ownership against `.specify/memory/constitution.md`, then update `specs/008-workflow-example-boundary/plan.md` with the final constitution re-check

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: No implementation dependency; inventory tasks T001-T004 can run in parallel after locating the feature directory.
- **Phase 2 (Foundational)**: Depends on Phase 1; blocks all user-story work because target ownership and generic registration surfaces must be stable first.
- **Phase 3 (US1)**: Depends on Phase 2; is the recommended MVP and proves domain-neutral library builds.
- **Phase 4 (US2)**: Depends on Phase 2 and the generic target structure; can proceed in parallel with US1 once foundational manifests are stable, but final example build should consume the target decisions from US1.
- **Phase 5 (US3)**: Depends on US1 and US2 outputs so checks can validate final target names and moved paths.
- **Phase 6 (Polish)**: Depends on all desired stories being complete.

### User Story Dependencies

- **US1 (P1)**: Depends only on Foundational; no dependency on US2 behavior.
- **US2 (P1)**: Depends only on Foundational; independently testable with example-enabled targets.
- **US3 (P2)**: Depends on US1 and US2 to inspect the final boundary and migration surface.

### Parallel Opportunities

- Phase 1: T002, T003, and T004 can run in parallel with T001 after the feature directory is known.
- Phase 2: T008, T009, T010, and T011 can run in parallel after T005-T007 establish the removal boundary.
- US1: T012-T014 can run in parallel; T015-T018 can be split by target/file ownership.
- US2: T020-T025 can run in parallel across test, editor-provider, validation, manifest, and runtime-extension files; T026-T032 follow once the moves are complete.
- US3: T033-T035 can run in parallel; T036-T039 can be split between documentation and CMake/CTest integration.
- Polish: T041-T043 can run in parallel before final validation T044-T045.

## Parallel Example: User Story 1

```text
Task: T012 Add source-manifest boundary test in tests/tst_LibraryBoundary.cpp
Task: T013 Add generic registration fixture in tests/tst_GenericRegistrationBoundary.cpp
Task: T014 Document clean library-only validation in specs/008-workflow-example-boundary/quickstart.md
```

## Parallel Example: User Story 2

```text
Task: T023 Move sample provider sources into customize_example/src/extensions/sample_pack/
Task: T024 Move workflow validation providers into the example-owned sample-pack directory
Task: T025 Move sample manifests into customize_example/src/extensions/manifests/
Task: T027 Move runtime extension headers/sources into customize_example/runtime/extensions/
Task: T020 Retarget sample-pack contract tests in tests/
```

## Parallel Example: User Story 3

```text
Task: T033 Add dependency-graph assertion in tests/check_workflow_boundary.cmake
Task: T034 Add moved-header scan in tests/check_moved_workflow_headers.cmake
Task: T035 Add migration assertions in tests/tst_Phase6CutoverReadiness.cpp
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 inventory.
2. Complete Phase 2 foundational target and registration changes.
3. Complete Phase 3 US1.
4. Stop and validate the clean library-only build, generic registration, and boundary manifests.
5. Proceed to US2 only after the domain-neutral library boundary is proven.

### Incremental Delivery

1. Establish ownership and generic target structure.
2. Deliver US1: domain-neutral Core/Editor libraries as the MVP.
3. Deliver US2: preserved workflow example through application-owned providers and runtime composition.
4. Deliver US3: automated boundary, dependency, and migration verification.
5. Run polish and constitution checks before implementation review.

## Format Validation

All implementation tasks in this file use the required checklist format:

- every task starts with `- [ ]`;
- every task has a sequential `T###` identifier;
- parallel tasks use `[P]` only where files/dependencies permit parallel work;
- user-story tasks include `[US1]`, `[US2]`, or `[US3]`;
- every task description names an exact repository or feature-document path.

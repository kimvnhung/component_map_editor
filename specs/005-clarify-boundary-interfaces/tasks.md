---

description: "Task list for clarifying Editor-Core-Example public interfaces"
---

# Tasks: Clarify Editor-Core-Example Interfaces

**Input**: Design documents from `/specs/005-clarify-boundary-interfaces/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Organization**: Tasks are grouped by user story so each story can be implemented and validated independently.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish the documentation entry point and implementation references used by all stories.

- [X] T001 Create the canonical interface reference entry point in `docs/editor-core-example-interfaces.md`, linking the Editor, Core runtime, and example contracts.
- [X] T002 [P] Add a discoverable link to `docs/editor-core-example-interfaces.md` from the root `README.md`.
- [X] T003 [P] Record the currently supported public contract version identifiers and the rule that older-version compatibility is not promised in `docs/editor-core-example-interfaces.md`.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Define the shared boundary vocabulary and evidence map before story-specific documentation and checks are implemented.

**⚠️ CRITICAL**: Complete this phase before user-story work.

- [X] T004 Consolidate the ownership matrix for Integration Application, Editor Contract, Core Runtime Contract, and `customize_example` in `docs/editor-core-example-interfaces.md`, using `specs/005-clarify-boundary-interfaces/data-model.md` as the source.
- [X] T005 [P] Add the public contract inventory for `ComponentMapEditorFacade`, `ComponentMapEditorManager`, QML modules, and runtime protobuf services to `docs/editor-core-example-interfaces.md`, referencing `specs/005-clarify-boundary-interfaces/contracts/editor-contract.md` and `specs/005-clarify-boundary-interfaces/contracts/core-runtime-contract.md`.
- [X] T006 [P] Add an explicit open-decisions section to `docs/editor-core-example-interfaces.md` for discovery source, external schema/versioning, catalog/execution threading, removed catalog components, and payload/duplicate output-key rules.
- [X] T007 Add the boundary validation matrix to `docs/editor-core-example-interfaces.md`, mapping authoring, validation, persistence, catalog discovery, runtime connection, deployment/control, reconnect, and observation to owner, data exchanged, and failure behavior.

**Checkpoint**: A reviewer can discover the canonical reference and understand the ownership/data/failure vocabulary before story implementation begins.

---

## Phase 3: User Story 1 - Understand the Public Boundary Contracts (Priority: P1) 🎯 MVP

**Goal**: Give integrators a single authoritative reference for Editor/Core responsibilities, data flow, diagnostics, reconnect, and current contract versions.

**Independent Test**: A reviewer can use `docs/editor-core-example-interfaces.md` to identify owner, inputs, outputs, and failure behavior for each primary workflow without reading implementation internals.

### Implementation for User Story 1

- [X] T008 [US1] Document the Editor authoring contract, including graph mutation through published APIs, schema-driven property editing, persistence, early validation feedback, undo/redo, and QML presentation rules in `docs/editor-core-example-interfaces.md`.
- [X] T009 [US1] Document the Core runtime contract, including validation authority, package/catalog resolution, lifecycle, diagnostics, observations, runtime snapshot, and execution rejection behavior in `docs/editor-core-example-interfaces.md`.
- [X] T010 [US1] Document Editor-Core communication through `RuntimeControl`, `RuntimeQuery`, and `RuntimeEvents`, including request/response data, event updates, status, diagnostics, and snapshot behavior in `docs/editor-core-example-interfaces.md`.
- [X] T011 [US1] Document connection-time contract-version negotiation: reject unsupported Editor/Core versions with an actionable diagnostic and do not downgrade, convert, or continue with reduced behavior in `docs/editor-core-example-interfaces.md`.
- [X] T012 [US1] Document reconnect semantics in `docs/editor-core-example-interfaces.md`: obtain a full runtime snapshot after reconnection, then consume new updates; historical event replay is not required.
- [X] T013 [US1] Add a contract-review checklist to `docs/editor-core-example-interfaces.md` covering C++, QML, protobuf, catalog, and Graph Component package changes plus compatibility impact and migration notes.

**Checkpoint**: User Story 1 is independently complete when the canonical reference answers all primary ownership, data-flow, failure, reconnect, and version questions.

---

## Phase 4: User Story 2 - Follow the Example Integration Path (Priority: P1)

**Goal**: Make `customize_example` demonstrate the public integration path and clearly distinguish connected Core behavior from disconnected Editor state.

**Independent Test**: A developer can build the example, follow its documented setup, perform representative authoring/runtime actions, and observe connected and disconnected states using only public contracts.

### Implementation for User Story 2

- [X] T014 [P] [US2] Document the example startup and provider-registration path from `customize_example/main.cpp` in `customize_example/REAME.md`, including `ComponentMapEditorFacade`, `ComponentMapEditorManagerBuilder`, and QML context properties.
- [X] T015 [P] [US2] Document the example’s public customization rules and extension-manifest failure behavior in `customize_example/REAME.md`, referencing `specs/005-clarify-boundary-interfaces/contracts/example-integration-contract.md`.
- [X] T016 [US2] Update `customize_example/qml/Main.qml` to expose a clear Core-connected/disconnected status and actionable runtime-operation failure without presenting Editor-only validation as runtime execution.
- [X] T017 [US2] Wire the example’s primary runtime demonstration to the documented Core connection, catalog/status, deployment/control, and runtime observation surfaces without exposing private Editor/Core implementation state in `customize_example/main.cpp` or `customize_example/qml/Main.qml`.
- [X] T018 [US2] Add the connected/disconnected example validation steps and expected outcomes to `customize_example/REAME.md`, including the requirement that a running Core process is needed for the primary runtime demonstration.

**Checkpoint**: User Story 2 is independently complete when `customize_example` builds, demonstrates connected Core integration, and visibly handles Core unavailability.

---

## Phase 5: User Story 3 - Verify Contracts as They Evolve (Priority: P2)

**Goal**: Provide focused checks and change guidance that detect incompatible Editor/Core/example contract changes before release.

**Independent Test**: A maintainer can run the documented checks and identify whether public C++, QML, protobuf, catalog, and example integration remain aligned.

### Implementation for User Story 3

- [ ] T019 [P] [US3] Add or extend Editor facade contract coverage in `tests/tst_EditorFacadeContract.cpp` to verify published authoring operations, schema metadata, and facade-only mutation paths remain usable.
- [ ] T020 [P] [US3] Add or extend runtime boundary contract coverage in `tests/` for connection-time protocol-version mismatch rejection and actionable diagnostics, using the existing RuntimeClient/protobuf test patterns.
- [ ] T021 [P] [US3] Add or extend reconnect contract coverage in `tests/` to verify a full runtime snapshot is obtained after reconnection before subsequent runtime updates are consumed.
- [ ] T022 [P] [US3] Add or extend example integration coverage in `tests/tst_CustomizeExampleAuthoring.cpp` and the appropriate example fixture to verify public setup, representative authoring, and Core-disconnected failure behavior.
- [X] T023 [US3] Document the contract test command, intentional breaking-change fixture strategy, compatibility classification, and migration-note requirement in `docs/editor-core-example-interfaces.md`.
- [ ] T024 [US3] Update `tests/CMakeLists.txt` and any required test registration so the Editor, Core, reconnect, version-mismatch, and example contract checks run through CTest.

**Checkpoint**: User Story 3 is independently complete when focused checks expose intentional contract breaks and pass for unchanged public contracts without private-state access.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Validate all stories together and keep documentation, implementation, and governance aligned.

- [X] T025 [P] Review all new and changed public contract documentation against `specs/005-clarify-boundary-interfaces/contracts/` and remove contradictory terminology in `docs/editor-core-example-interfaces.md`, `customize_example/REAME.md`, and `README.md`.
- [X] T026 [P] Verify that the documented current-version policy, connection-time mismatch behavior, Core-authoritative validation, reconnect snapshot, and open decisions remain consistent with `.specify/memory/constitution.md`.
- [X] T027 Run the scenarios in `specs/005-clarify-boundary-interfaces/quickstart.md`, including build, CTest, connected example, disconnected example, reconnect, and unsupported-version checks; record any deviations in `docs/editor-core-example-interfaces.md`.
- [X] T028 Confirm the specification quality checklist and all acceptance scenarios are satisfied in `specs/005-clarify-boundary-interfaces/checklists/requirements.md` and `specs/005-clarify-boundary-interfaces/spec.md`.

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; T001 must precede T002 and T003.
- **Foundational (Phase 2)**: Depends on T001; T004–T007 establish the shared reference structure before story work.
- **User Story 1 (Phase 3)**: Depends on Phase 2; independently delivers the MVP documentation contract.
- **User Story 2 (Phase 4)**: Depends on T004–T007 and may reuse US1 terminology; it remains independently testable through the example.
- **User Story 3 (Phase 5)**: Depends on the documented contracts and existing test targets; it may start after Phase 2 but is best run after US1/US2 contract details stabilize.
- **Polish (Phase 6)**: Depends on all desired user stories.

### User Story Dependencies

- **US1 (P1)**: Can start after Foundational; no dependency on US2 or US3.
- **US2 (P1)**: Can start after Foundational; uses the same public boundary vocabulary as US1 but is independently testable.
- **US3 (P2)**: Can start after Foundational; contract tests validate US1/US2 surfaces and should be finalized after those surfaces stabilize.

### Within Each User Story

- Complete shared boundary definitions before story-specific documentation.
- For US2, document setup before changing QML behavior; keep connected/disconnected behavior testable.
- For US3, add focused checks before wiring all tests into CTest; run the checks after registration.
- Complete each story checkpoint before treating it as independently deliverable.

## Parallel Opportunities

- **Setup**: T002 and T003 can run in parallel after T001.
- **Foundational**: T005 and T006 can run in parallel after T001; T007 follows the ownership/inventory definitions.
- **US2**: T014 and T015 can run in parallel; T016 and T017 should then integrate the documented path.
- **US3**: T019–T022 can run in parallel because they target separate test concerns/files; T024 follows test additions.
- **Polish**: T025 and T026 can run in parallel before T027/T028.

## Parallel Example: User Story 1

```text
# After Phase 2, these documentation slices can be assigned independently:
Task: "Document Editor authoring contract in docs/editor-core-example-interfaces.md"
Task: "Document Core runtime contract in docs/editor-core-example-interfaces.md"
Task: "Document RuntimeControl/RuntimeQuery/RuntimeEvents data flow in docs/editor-core-example-interfaces.md"
```

## Parallel Example: User Story 2

```text
# These tasks use separate documentation concerns and can start together:
Task: "Document customize_example startup and provider registration in customize_example/REAME.md"
Task: "Document customize_example customization and manifest failures in customize_example/REAME.md"
```

## Parallel Example: User Story 3

```text
# Focused contract checks can be developed concurrently:
Task: "Extend Editor facade contract coverage in tests/tst_EditorFacadeContract.cpp"
Task: "Add runtime version-mismatch contract coverage under tests/"
Task: "Add reconnect snapshot contract coverage under tests/"
Task: "Extend customize_example integration coverage in tests/tst_CustomizeExampleAuthoring.cpp"
```

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 Setup.
2. Complete Phase 2 Foundational boundary vocabulary.
3. Complete Phase 3 User Story 1.
4. Validate that an integrator can find the reference and answer owner/data/failure/version/reconnect questions.
5. Stop and review before changing example behavior or adding new contract tests.

### Incremental Delivery

1. Deliver the canonical reference and Editor/Core contract documentation as the MVP.
2. Add the `customize_example` connected/disconnected integration path.
3. Add focused contract and integration checks for evolution safety.
4. Run the complete quickstart and governance review.

### Parallel Team Strategy

1. One contributor establishes the canonical reference and shared vocabulary.
2. After Phase 2, one contributor can implement US1 documentation, another can implement US2 example integration, and another can implement US3 contract tests.
3. Consolidate terminology and run the quickstart during Polish.

## Notes

- Every task follows the required `- [ ] [TaskID] [P?] [Story?] Description with file path` format.
- Tests are included because the specification explicitly requires focused contract/integration checks in FR-011 and the constitution requires contract/integration coverage.
- The plan intentionally does not settle constitutionally open architecture decisions.

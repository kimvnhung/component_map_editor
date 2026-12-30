# Implementation Plan: Fix ExecutionPanel Deployment Selection

**Branch**: `010-fix-executionpanel-deploy` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from [spec.md](spec.md)

## Summary

Fix the reusable ExecutionPanel deployment path so selecting Deploy succeeds when the runtime is running, while preserving runtime-authoritative validation and actionable failures. The current public manager operation exports a graph, calls deploy, then calls activate; runtime activation requires a stopped runtime, and the customize example currently works around this by stopping the runtime in application QML first. The implementation will move the lifecycle prerequisite into the generic manager operation, add a single-operation guard, validate/normalize inputs before RPC calls, and refresh status only after successful activation. No protobuf or gRPC contract change is needed.

## Technical Context

**Language/Version**: C++17 with Qt 6 and QML

**Primary Dependencies**: Qt Quick/QML, Qt Test, gRPC, Protocol Buffers, existing Component Map Editor Core/Editor runtime services

**Storage**: Existing runtime persistence and graph component package store; no new storage

**Testing**: CTest/Qt Test unit tests, QML module contract tests, and existing customize-example integration tests

**Target Platform**: Desktop Qt 6 application/library on supported local platforms; Editor-to-Core communication uses loopback TCP gRPC

**Project Type**: Embeddable Qt C++/QML library with a customize example and separate runtime process

**Performance Goals**: One user selection produces at most one deployment sequence; no additional polling or blocking work beyond the existing synchronous runtime calls

**Constraints**: Runtime activation requires a stopped runtime; invalid graphs must not activate; QML must use public manager APIs; no domain-specific logic in Core or Editor; no protobuf compatibility break

**Scale/Scope**: One ExecutionPanel deployment interaction and its public manager orchestration; no changes to graph authoring, runtime protocol schemas, or unrelated execution controls

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **Core/Editor boundary**: PASS. ExecutionPanel remains a QML trigger and does not execute domain logic; runtime lifecycle remains behind the public manager/runtime contract.
- **Runtime authority**: PASS. Deployment validation and activation remain authoritative in Core; the Editor does not bypass validation.
- **Independent runtime and communication**: PASS. Existing gRPC request/response operations are reused without changing transport or protobuf contracts.
- **Observable runtime/reconnect**: PASS. Successful activation refreshes the runtime snapshot/status; failures remain observable through existing error properties.
- **Public contract compatibility**: PASS. The existing public manager method and RPC schemas remain compatible; the plan adds focused tests and documents behavior.
- **Generic/domain-neutral implementation**: PASS. The fix is generic lifecycle orchestration and does not add example-specific behavior.
- **Quality gates**: PASS. Unit, QML contract, and integration coverage are identified.

No constitution violations require justification.

## Project Structure

### Documentation (this feature)

```text
specs/010-fix-executionpanel-deploy/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── execution-panel-deployment.md
└── tasks.md              # Created by /speckit-tasks
```

### Source Code (repository root)

```text
component_map_editor/
├── componentmapeditormanager.h
├── componentmapeditormanager.cpp
├── services/
│   ├── RuntimeClient.h
│   ├── RuntimeClient.cpp
│   └── DeploymentGraphExporter.cpp
└── ui/qml/
    ├── ExecutionPanel.qml
    └── panels/DeploymentPanel.qml

component_map_runtime/
├── include/component_map_runtime/DeploymentManager.h
└── src/
    ├── DeploymentManager.cpp
    └── RuntimeGrpcServer.cpp

tests/
├── tst_RuntimeClient.cpp
├── tst_EditorQmlModuleContract.cpp
├── tst_CustomizeExampleAuthoring.cpp
└── CMakeLists.txt
```

**Structure Decision**: Modify the Editor manager orchestration and its reusable QML deployment surface only as needed. Reuse existing runtime contracts and fake gRPC test infrastructure. Add focused tests to the existing `tests` target; do not add a new library or protocol package.

## Phase 0: Research Summary

Research is complete in [research.md](research.md). The key finding is that `DeploymentManager::activate()` rejects a running runtime, while the reusable panel directly calls `deployAndActivate` and the customize example performs an application-specific stop first. The fix belongs in the generic manager operation, not in example-only QML or the runtime protocol.

## Phase 1: Design Summary

- [data-model.md](data-model.md) defines the deployment operation states, validation rules, and runtime relationships.
- [contracts/execution-panel-deployment.md](contracts/execution-panel-deployment.md) defines the unchanged public manager/QML contract and failure behavior.
- [quickstart.md](quickstart.md) provides focused and manual validation scenarios.

### Planned implementation slices

1. Add manager-level lifecycle handling: validate runtime context, stop if needed, deploy, activate, and refresh status while preserving actionable errors.
2. Add a re-entry guard so repeated Deploy selections cannot overlap.
3. Keep the QML panel bound to the current graph and public manager method; expose operation feedback without direct RPC calls.
4. Add focused tests for stopped/running runtime, failures at each stage, successful refresh, invalid graph/version, and repeated selection.
5. Update example/integration assertions if the prior application-specific stop sequence becomes redundant, without expanding the feature scope.

## Post-Design Constitution Check

- **Core/Editor boundary**: PASS — orchestration is generic and remains behind public APIs.
- **Graph integrity and validation**: PASS — exporter and Core validator remain authoritative; no invalid graph is activated.
- **gRPC compatibility**: PASS — existing request/response RPCs are reused unchanged.
- **Observability**: PASS — errors and post-success runtime status remain visible through existing manager properties.
- **Public contract and testing**: PASS — behavior is documented and covered by focused tests; no public signature or protobuf change is required.

No unresolved design clarification blocks implementation.

## Complexity Tracking

No constitution violations.

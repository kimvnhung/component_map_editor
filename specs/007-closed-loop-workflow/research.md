# Research: Closed-Loop Order Fulfillment Workflow Example

## Decision: Extend `customize_example`, not create a second application

**Rationale**: The repository already treats `customize_example` as the integration surface. It has QML authoring, provider-backed component discovery, graph persistence, runtime manager controls, deterministic fixtures, and focused authoring/runtime tests. Extending it keeps the feature aligned with existing build and demonstration conventions.

**Alternatives considered**: A separate order-fulfillment application would duplicate the integration path and make the example less useful as a customization reference.

**Evidence**: `customize_example/CMakeLists.txt`, `customize_example/qml/Main.qml`, `customize_example/src/extensions/providers/`, `tests/tst_CustomizeExampleAuthoring.cpp`, `customize_example/docs/REAL_WORLD_PIPELINE.md`.

## Decision: Reuse the existing editor facade/controller and schema providers

**Rationale**: Authoring mutations already go through `EditorFacade` and `GraphEditorController`; property editing is supplied by schema providers; graph save/reopen is provided by `ExportService`. The new order stages should be registered through the same public path and must not mutate graph state directly from QML.

**Alternatives considered**: Direct QML graph mutation or a bespoke order editor would violate the editor boundary and make the example unlike the rest of the project.

**Evidence**: `component_map_editor/EditorFacade.h`, `component_map_editor/services/GraphEditorController.h`, `component_map_editor/services/ExportService.h`, `customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp`, `customize_example/src/extensions/providers/property_schemas/`.

## Decision: Implement order execution in Core handlers using a versioned payload

**Rationale**: The constitution requires Core-owned execution and keeps Editor validation advisory. The existing runtime has `RuntimeHandler`, `RuntimeHandlerRegistry`, `DeploymentManager`, and a versioned `cme.pipeline.v1.RecordBatch` protobuf used by the current sample pipeline. An order example needs a distinct, explicit payload contract because order identity, item lines, fulfillment status, exception history, and retry state cannot be represented safely as generic records.

**Alternatives considered**: Executing the order state machine in QML was rejected because it blurs the Editor/Core boundary. Reusing `RecordBatch` for order items was rejected because it would hide required order semantics and make retry/exception behavior ambiguous.

**Evidence**: `component_map_runtime/include/component_map_runtime/RuntimeHandlerRegistry.h`, `customize_example/runtime/extensions/src/RecordPipelineExtension.cpp`, `proto/pipeline_record.proto`, `.specify/memory/constitution.md` Principle I and III.

## Decision: Use deterministic fixtures to simulate inventory and delivery

**Rationale**: The specification requires no external credentials or live carrier service. A fixture can deterministically produce available inventory, unavailable inventory, failed delivery, corrected delivery, and retry-limit cases while preserving a realistic workflow.

**Alternatives considered**: Live inventory/carrier integrations were rejected because they make the example non-repeatable and outside the scope of a workflow integration example.

## Decision: Model recovery as explicit graph loops with bounded retries

**Rationale**: The example must visibly teach a closed loop. Inventory exceptions return to inventory checking; delivery exceptions return to shipment/delivery after corrected instructions. Retry counters and a finite limit prevent an unbounded runtime loop. Loop validity must be checked before execution and reported as a diagnostic.

**Alternatives considered**: A one-way pipeline with a textual retry note was rejected because it would not demonstrate graph connections or closed-loop authoring.

## Decision: Keep graph JSON persistence distinct from package portability

**Rationale**: Existing `ExportService` supports graph JSON save/reopen, but the constitution distinguishes that from Graph Component package export/import/publication. This feature only requires persistence of the example workflow definition and does not add package capabilities.

**Alternatives considered**: Treating the saved graph as a portable package was rejected because it would overstate the existing contract.

## Decision: Preserve unresolved architecture decisions

**Rationale**: The implementation must not silently decide the constitution's open topics such as component discovery source, schema/versioning outside the feature payload contract, catalog loading/threading, catalog-removal behavior, or duplicate output-key rules. The plan uses the existing local provider and runtime registration patterns only for this example and does not amend those architectural decisions.

**Alternatives considered**: Introducing a new discovery/catalog or transport mechanism for the example was rejected as unnecessary scope expansion.

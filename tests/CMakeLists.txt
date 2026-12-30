cmake_minimum_required(VERSION 3.21)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickTest Test)

qt_add_executable(tst_GenericRegistrationBoundary
    tst_GenericRegistrationBoundary.cpp
    ${CMAKE_SOURCE_DIR}/component_map_editor/extensions/contracts/ExtensionContractRegistry.cpp
    ${CMAKE_SOURCE_DIR}/component_map_editor/extensions/contracts/ExtensionApiVersion.cpp
    ${CMAKE_SOURCE_DIR}/component_map_editor/extensions/contracts/ExtensionManifest.cpp
)
target_link_libraries(tst_GenericRegistrationBoundary PRIVATE Qt6::Test)
target_include_directories(tst_GenericRegistrationBoundary PRIVATE ${CMAKE_SOURCE_DIR}/component_map_editor ${CMAKE_BINARY_DIR}/proto)
target_link_libraries(tst_GenericRegistrationBoundary PRIVATE cme_proto)
add_test(NAME tst_GenericRegistrationBoundary COMMAND tst_GenericRegistrationBoundary WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

qt_add_executable(tst_LibraryBoundary tst_LibraryBoundary.cpp)
target_link_libraries(tst_LibraryBoundary PRIVATE Qt6::Test)
target_compile_definitions(tst_LibraryBoundary PRIVATE CME_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME tst_LibraryBoundary COMMAND tst_LibraryBoundary WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME check_workflow_boundary
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/tests/check_workflow_boundary.cmake)
add_test(NAME check_moved_workflow_headers
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/tests/check_moved_workflow_headers.cmake)

# Example-owned implementation tests are only meaningful when the example targets
# are present. Keep the generic boundary tests available in library-only builds.
if(NOT CME_BUILD_EXAMPLES)
    return()
endif()

# Public editor facade contract covers generic authoring operations.
qt_add_executable(tst_EditorFacadeContract
    tst_EditorFacadeContract.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
)

target_link_libraries(tst_EditorFacadeContract
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

add_test(
    NAME tst_EditorFacadeContract
    COMMAND tst_EditorFacadeContract
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Example-app domain authoring workflow uses only the editor public facade.
qt_add_executable(tst_CustomizeExampleAuthoring
    tst_CustomizeExampleAuthoring.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/WorkflowPipelineBridge.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizeconnectionpolicyprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizepropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/pipelinepropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/startstoppropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/controlpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/mathpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/workflowpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/systempropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/connectionpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizevalidationprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/validators/workflowvalidationprovider.cpp
    ${CMAKE_SOURCE_DIR}/component_map_editor/services/DeploymentGraphExporter.cpp
)
target_compile_definitions(tst_CustomizeExampleAuthoring PRIVATE
    CUSTOMIZE_SAMPLE_RECORDS_FILE="${CMAKE_SOURCE_DIR}/customize_example/src/fixtures/sample_records.json"
    CME_CUSTOMIZE_QML_FILE="${CMAKE_SOURCE_DIR}/customize_example/qml/Main.qml"
    COMPONENT_MAP_EDITOR_IMPORT_DIR="${CMAKE_BINARY_DIR}/component_map_editor"
)

target_link_libraries(tst_CustomizeExampleAuthoring
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
        cme_example_proto
)

target_include_directories(tst_CustomizeExampleAuthoring
    PRIVATE
        ${CMAKE_SOURCE_DIR}/customize_example/src
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_CustomizeExampleAuthoring
    COMMAND tst_CustomizeExampleAuthoring
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_OrderFulfillmentRuntime
    tst_OrderFulfillmentRuntime.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/src/OrderFulfillmentExtension.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/src/OrderFulfillmentState.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/src/OrderFulfillmentPayload.cpp
)
target_link_libraries(tst_OrderFulfillmentRuntime PRIVATE Qt6::Test cme_runtime_core cme_example_proto)
target_include_directories(tst_OrderFulfillmentRuntime PRIVATE
    ${CMAKE_BINARY_DIR}/proto
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/include
    ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)
add_test(
    NAME tst_OrderFulfillmentRuntime
    COMMAND tst_OrderFulfillmentRuntime
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_CentralizedLoggingContract
    tst_CentralizedLoggingContract.cpp
)
target_link_libraries(tst_CentralizedLoggingContract PRIVATE Qt6::Test cme_editor_core)
target_include_directories(tst_CentralizedLoggingContract PRIVATE
    ${CMAKE_SOURCE_DIR}/component_map_editor
    ${CMAKE_SOURCE_DIR}/base_log/include
)
add_test(NAME tst_CentralizedLoggingContract
    COMMAND tst_CentralizedLoggingContract
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# QML module contract test verifies the library's public import surface.
qt_add_executable(tst_EditorQmlModuleContract
    tst_EditorQmlModuleContract.cpp
)

target_link_libraries(tst_EditorQmlModuleContract
    PRIVATE
        Qt6::Test
        Qt6::Quick
        cme_editor_ui_module
)

add_test(
    NAME tst_EditorQmlModuleContract
    COMMAND tst_EditorQmlModuleContract
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(tst_EditorQmlModuleContract PROPERTIES TIMEOUT 620)

# The ComponentMapEditor QML module output lives one level above its
# auto-generated sub-folder (e.g. <build>/component_map_editor/ contains
# the ComponentMapEditor/ dir).  Pass that parent path to the test binary so
# the QML engine can resolve the import.
set(COMPONENT_MAP_EDITOR_IMPORT_DIR
    "$<TARGET_FILE_DIR:cme_editor_ui_module>/../.."
    CACHE INTERNAL "")

qt_add_executable(tst_InteractionStateManager
    main_test.cpp
)

target_compile_definitions(tst_InteractionStateManager PRIVATE
    COMPONENT_MAP_EDITOR_IMPORT_DIR="${CMAKE_BINARY_DIR}/component_map_editor"
)

# Embed the QML test file as a Qt resource so QUICK_TEST_MAIN_WITH_SETUP can
# load it from the binary without needing the source tree at runtime.
qt_add_resources(tst_InteractionStateManager "qml_test_res"
    PREFIX "/"
    FILES
        tst_InteractionStateManager.qml
    tst_PaletteGestureArbitration.qml
    tst_SchemaFormRenderer.qml
)

# QuickTest's default discovery scans the current working directory for
# tst_*.qml files. Copy the file into build/tests so direct IDE launches and
# ctest both work without requiring source-dir arguments.
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/tst_InteractionStateManager.qml
    ${CMAKE_CURRENT_BINARY_DIR}/tst_InteractionStateManager.qml
    COPYONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/tst_PaletteGestureArbitration.qml
    ${CMAKE_CURRENT_BINARY_DIR}/tst_PaletteGestureArbitration.qml
    COPYONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/tst_SchemaFormRenderer.qml
    ${CMAKE_CURRENT_BINARY_DIR}/tst_SchemaFormRenderer.qml
    COPYONLY
)

target_link_libraries(tst_InteractionStateManager
    PRIVATE
        Qt6::Quick
        Qt6::QuickTest
        cme_editor_ui_module
)

add_test(
    NAME  tst_InteractionStateManager
    COMMAND tst_InteractionStateManager -input ${CMAKE_CURRENT_BINARY_DIR}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_DeploymentGraphExporter
    tst_DeploymentGraphExporter.cpp
)

target_link_libraries(tst_DeploymentGraphExporter
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_DeploymentGraphExporter
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_DeploymentGraphExporter
    COMMAND tst_DeploymentGraphExporter
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_RuntimeClient
    tst_RuntimeClient.cpp
)

target_link_libraries(tst_RuntimeClient
    PRIVATE
        Qt6::Test
        cme_runtime_client
        cme_runtime_proto
        cme_editor_core
        gRPC::grpc++
)

target_include_directories(tst_RuntimeClient
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto/runtime
)

add_test(
    NAME tst_RuntimeClient
    COMMAND tst_RuntimeClient
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_PersistenceValidation
    tst_PersistenceValidation.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowConnectionValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowStructureValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowTopologyValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowValidationProvider.cpp
)


target_link_libraries(tst_PersistenceValidation
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
        cme_example_proto
)

target_include_directories(tst_PersistenceValidation
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_PersistenceValidation
    COMMAND tst_PersistenceValidation
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_ExtensionContractRegistry
    tst_ExtensionContractRegistry.cpp
)

target_link_libraries(tst_ExtensionContractRegistry
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
        cme_proto
)

target_sources(tst_ExtensionContractRegistry PRIVATE
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleActionProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleConnectionPolicyProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExecutionSemanticsProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExtensionPack.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SamplePropertySchemaProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowConnectionValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowStructureValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowTopologyValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowValidationProvider.cpp
)

target_include_directories(tst_ExtensionContractRegistry
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_SOURCE_DIR}/customize_example/src
)

add_test(
    NAME tst_ExtensionContractRegistry
    COMMAND tst_ExtensionContractRegistry
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_ExtensionStartupLoader
    tst_ExtensionStartupLoader.cpp
)

target_link_libraries(tst_ExtensionStartupLoader
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_sources(tst_ExtensionStartupLoader PRIVATE
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleActionProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleConnectionPolicyProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExecutionSemanticsProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExtensionPack.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SamplePropertySchemaProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowConnectionValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowStructureValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowTopologyValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowValidationProvider.cpp
)

target_include_directories(tst_ExtensionStartupLoader
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_SOURCE_DIR}/customize_example/src
)

add_test(
    NAME tst_ExtensionStartupLoader
    COMMAND tst_ExtensionStartupLoader
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_TypeRegistry
    tst_TypeRegistry.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleConnectionPolicyProvider.cpp
)

target_link_libraries(tst_TypeRegistry
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_TypeRegistry
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_TypeRegistry
    COMMAND tst_TypeRegistry
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_GraphEditorController
    tst_GraphEditorController.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleConnectionPolicyProvider.cpp
)

target_link_libraries(tst_GraphEditorController
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_GraphEditorController
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_GraphEditorController
    COMMAND tst_GraphEditorController
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_PropertySchemaRegistry
    tst_PropertySchemaRegistry.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleActionProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleComponentTypeProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleConnectionPolicyProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExecutionSemanticsProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleExtensionPack.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SamplePropertySchemaProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SampleValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowConnectionValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowStructureValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowTopologyValidationProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/built_in_validation_providers/WorkflowValidationProvider.cpp
)

target_link_libraries(tst_PropertySchemaRegistry
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_PropertySchemaRegistry
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_PropertySchemaRegistry
    COMMAND tst_PropertySchemaRegistry
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_DynamicOptionsRegistry
    tst_DynamicOptionsRegistry.cpp
)

target_link_libraries(tst_DynamicOptionsRegistry
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_DynamicOptionsRegistry
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_DynamicOptionsRegistry
    COMMAND tst_DynamicOptionsRegistry
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_RuleCompilerRuntime
    tst_RuleCompilerRuntime.cpp
)

target_link_libraries(tst_RuleCompilerRuntime
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_RuleCompilerRuntime
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_RuleCompilerRuntime
    COMMAND tst_RuleCompilerRuntime
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_CompatibilityMigrationToolkit
    tst_CompatibilityMigrationToolkit.cpp
)

target_link_libraries(tst_CompatibilityMigrationToolkit
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_CompatibilityMigrationToolkit
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_CompatibilityMigrationToolkit
    COMMAND tst_CompatibilityMigrationToolkit
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_QaMatrixRunner
    tst_QaMatrixRunner.cpp
)

target_link_libraries(tst_QaMatrixRunner
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_include_directories(tst_QaMatrixRunner
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_QaMatrixRunner
    COMMAND tst_QaMatrixRunner
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 1: Protobuf Contract Foundation ─────────────────────────────────
# Encode/decode roundtrip tests for every proto message type defined in proto/.
# Links only cme_proto (no cme_editor_ui_module dependency) — these are pure
# protobuf contract tests, independent of Qt runtime.
qt_add_executable(tst_Phase1ProtoContracts
    tst_Phase1ProtoContracts.cpp
)

target_link_libraries(tst_Phase1ProtoContracts
    PRIVATE
        Qt6::Test
        cme_proto
        cme_runtime_proto
)

target_include_directories(tst_Phase1ProtoContracts PRIVATE ${CMAKE_BINARY_DIR}/proto/runtime)

add_test(
    NAME tst_Phase1ProtoContracts
    COMMAND tst_Phase1ProtoContracts
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 3: Connection Transport Metadata ─────────────────────────────────
# Verifies optional transport metadata contract roundtrip, normalization
# defaults, and deterministic validation diagnostics for malformed descriptors.
qt_add_executable(tst_Phase3ConnectionTransportMetadata
    tst_Phase3ConnectionTransportMetadata.cpp
)

target_link_libraries(tst_Phase3ConnectionTransportMetadata
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_Phase3ConnectionTransportMetadata
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_Phase3ConnectionTransportMetadata
    COMMAND tst_Phase3ConnectionTransportMetadata
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 4: GraphEditorController Policy Migration ────────────────────────
# Typed connection policy context implementation with backward-compatible adapters.
# Tests: typed context building, proto↔map conversions, policy decisions unchanged.
qt_add_executable(tst_Phase4PolicyMigration
    tst_Phase4PolicyMigration.cpp
)

target_link_libraries(tst_Phase4PolicyMigration
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_Phase4PolicyMigration
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_Phase4PolicyMigration
    COMMAND tst_Phase4PolicyMigration
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 5: Execution Observability ───────────────────────────────────────
# Verifies stable debug snapshot structure, token telemetry counters, and
# payload redaction in timeline/debug snapshot outputs.
# ── Phase 5: ValidationService Typed Snapshot Migration ──────────────────────
# Typed graph snapshot building with validation equivalence and legacy bridging.
# Tests: typed snapshot building, severity/code enum mapping, snapshot roundtrips,
#        null graph handling, validation equivalence (typed vs legacy).
qt_add_executable(tst_Phase5ValidationMigration
    tst_Phase5ValidationMigration.cpp
)

target_link_libraries(tst_Phase5ValidationMigration
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_Phase5ValidationMigration
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_Phase5ValidationMigration
    COMMAND tst_Phase5ValidationMigration
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 6: GraphExecutionSandbox Typed Events ─────────────────────────────
# Internal typed event enums/messages with legacy QVariantMap timeline exposure.
# Tests: determinism, event ordering, and payload fields for start/step/pause/
#        complete/error paths.
# ── Phase 6: Cutover Readiness and Compatibility Window ───────────────────
# Verifies default-on token transport, canary enablement in example/customize
# entrypoints, and retention of v1 compatibility adapter during release window.
qt_add_executable(tst_Phase6CutoverReadiness
    tst_Phase6CutoverReadiness.cpp
)

target_link_libraries(tst_Phase6CutoverReadiness
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
)

target_compile_definitions(tst_Phase6CutoverReadiness PRIVATE
    CME_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)

target_include_directories(tst_Phase6CutoverReadiness
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
)

add_test(
    NAME tst_Phase6CutoverReadiness
    COMMAND tst_Phase6CutoverReadiness
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 7: Extension Contract V2 Parallel Support ─────────────────────────
# Mixed-mode registry/session support for V1 and V2 providers with typed core path.
qt_add_executable(tst_Phase7ExtensionContractV2Parallel
    tst_Phase7ExtensionContractV2Parallel.cpp
)

target_link_libraries(tst_Phase7ExtensionContractV2Parallel
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_Phase7ExtensionContractV2Parallel
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_Phase7ExtensionContractV2Parallel
    COMMAND tst_Phase7ExtensionContractV2Parallel
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 10: Cutover and Legacy Retirement ────────────────────────────────
# Deprecation + cutover checks to keep typed-first core path and monitor
# compatibility-window legacy registrations.
qt_add_executable(tst_Phase10CutoverLegacyRetirement
    tst_Phase10CutoverLegacyRetirement.cpp
)

target_link_libraries(tst_Phase10CutoverLegacyRetirement
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_Phase10CutoverLegacyRetirement
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_Phase10CutoverLegacyRetirement
    COMMAND tst_Phase10CutoverLegacyRetirement
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 11: Optional gRPC Template Descriptor Transport ──────────────────
# Verifies latency/error SLO handling and graceful fallback to local templates
# when gRPC descriptor transport is unavailable.
qt_add_executable(tst_PropertySchemaNormalizedRowBaseline
    tst_PropertySchemaNormalizedRowBaseline.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/sample_pack/SamplePropertySchemaProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizepropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/pipelinepropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/connectionpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/controlpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/mathpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/startstoppropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/systempropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/property_schemas/workflowpropertyschemaprovider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/factory_pack/providers/FactoryPropertySchemaProvider.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/factory_pack/providers/FactoryComponentTypeProvider.cpp
)

target_link_libraries(tst_PropertySchemaNormalizedRowBaseline
    PRIVATE
        Qt6::Test
        cme_proto
        cme_editor_ui_module
)

target_include_directories(tst_PropertySchemaNormalizedRowBaseline
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_BINARY_DIR}/proto
        ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers
        ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/factory_pack/providers
)

target_compile_definitions(tst_PropertySchemaNormalizedRowBaseline
    PRIVATE
        CME_SCHEMA_BASELINE_FILE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/property_schema_normalized_rows.json"
)

add_test(
    NAME tst_PropertySchemaNormalizedRowBaseline
    COMMAND tst_PropertySchemaNormalizedRowBaseline
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 1: Runtime process boundary ───────────────────────────────────────
qt_add_executable(tst_RuntimeServicePhase1
    tst_RuntimeServicePhase1.cpp
)

target_link_libraries(tst_RuntimeServicePhase1
    PRIVATE
        Qt6::Test
        cme_runtime_core
        cme_proto
)

target_include_directories(tst_RuntimeServicePhase1
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimeServicePhase1
    COMMAND tst_RuntimeServicePhase1
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 2: Deployment graph contract ──────────────────────────────────────
qt_add_executable(tst_RuntimeDeploymentPhase2
    tst_RuntimeDeploymentPhase2.cpp
)

target_link_libraries(tst_RuntimeDeploymentPhase2
    PRIVATE
        Qt6::Test
        cme_runtime_core
        cme_proto
)

target_include_directories(tst_RuntimeDeploymentPhase2
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimeDeploymentPhase2
    COMMAND tst_RuntimeDeploymentPhase2
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 1 runtime process remains optional and is intentionally not linked into tests.

# ── Phase 3: Runtime core vertical slice ─────────────────────────────────────
qt_add_executable(tst_RuntimeCorePhase3
    tst_RuntimeCorePhase3.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/src/RecordPipelineExtension.cpp
)

target_link_libraries(tst_RuntimeCorePhase3
    PRIVATE
        Qt6::Test
        cme_runtime_core
        cme_proto
        cme_example_proto
)

target_include_directories(tst_RuntimeCorePhase3
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimeCorePhase3
    COMMAND tst_RuntimeCorePhase3
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 3 scheduler contract: actor serialization, parallelism and backpressure.
qt_add_executable(tst_RuntimeActorSchedulerPhase3
    tst_RuntimeActorSchedulerPhase3.cpp
)

target_link_libraries(tst_RuntimeActorSchedulerPhase3
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_RuntimeActorSchedulerPhase3
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_RuntimeActorSchedulerPhase3
    COMMAND tst_RuntimeActorSchedulerPhase3
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Persistence and IPC remain later Phase 3 integration work.

# ── Phase 4: SQLite persistence and recovery ─────────────────────────────────
qt_add_executable(tst_RuntimePersistencePhase4
    tst_RuntimePersistencePhase4.cpp
)

target_link_libraries(tst_RuntimePersistencePhase4
    PRIVATE
        Qt6::Test
        cme_runtime_core
        cme_proto
)

target_include_directories(tst_RuntimePersistencePhase4
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimePersistencePhase4
    COMMAND tst_RuntimePersistencePhase4
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 4: runtime extension pack and handler registry contract.
qt_add_executable(tst_RuntimeExtensionPhase4
    tst_RuntimeExtensionPhase4.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/src/BuiltinFactoryExtension.cpp
)

target_link_libraries(tst_RuntimeExtensionPhase4
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_RuntimeExtensionPhase4
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_SOURCE_DIR}/customize_example/runtime/extensions/include
)

add_test(
    NAME tst_RuntimeExtensionPhase4
    COMMAND tst_RuntimeExtensionPhase4
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Component discovery contract and catalog foundation.
qt_add_executable(tst_ComponentContract
    tst_ComponentContract.cpp
)

target_link_libraries(tst_ComponentContract
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_ComponentContract
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_ComponentContract
    COMMAND tst_ComponentContract
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_ComponentCatalog
    tst_ComponentCatalog.cpp
)

target_link_libraries(tst_ComponentCatalog
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_ComponentCatalog
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_ComponentCatalog
    COMMAND tst_ComponentCatalog
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Runtime catalog query contract coverage.
qt_add_executable(tst_RuntimeComponentCatalog
    tst_RuntimeComponentCatalog.cpp
)

target_link_libraries(tst_RuntimeComponentCatalog
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_RuntimeComponentCatalog
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_RuntimeComponentCatalog
    COMMAND tst_RuntimeComponentCatalog
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_ComponentDiscovery
    tst_ComponentDiscovery.cpp
)

target_link_libraries(tst_ComponentDiscovery
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_ComponentDiscovery
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_ComponentDiscovery
    COMMAND tst_ComponentDiscovery
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

qt_add_executable(tst_RemoteWorkerExecution
    tst_RemoteWorkerExecution.cpp
)

target_link_libraries(tst_RemoteWorkerExecution
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_RemoteWorkerExecution
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
)

add_test(
    NAME tst_RemoteWorkerExecution
    COMMAND tst_RemoteWorkerExecution
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 4 remains static-loading for MVP.

# Phase 5: graph, port and route contract validation.
qt_add_executable(tst_RuntimeRouteContractPhase5
    tst_RuntimeRouteContractPhase5.cpp
)

target_link_libraries(tst_RuntimeRouteContractPhase5
    PRIVATE
        Qt6::Test
        cme_runtime_core
)

target_include_directories(tst_RuntimeRouteContractPhase5
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimeRouteContractPhase5
    COMMAND tst_RuntimeRouteContractPhase5
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 4 intentionally has no retry scheduler or dead-letter queue.
# ── Phase 5: gRPC process boundary ───────────────────────────────────────────
qt_add_executable(tst_RuntimeProcessPhase5
    tst_RuntimeProcessPhase5.cpp
)

target_link_libraries(tst_RuntimeProcessPhase5
    PRIVATE
        Qt6::Core
        Qt6::Test
        cme_runtime_proto
        gRPC::grpc++
)

if(TARGET customize_example_runtime)
    set(CME_RUNTIME_PROCESS_TARGET customize_example_runtime)
else()
    set(CME_RUNTIME_PROCESS_TARGET cme_runtime_server)
endif()
target_compile_definitions(tst_RuntimeProcessPhase5
    PRIVATE
        COMPONENT_MAP_RUNTIME_PROCESS_EXECUTABLE="$<TARGET_FILE:${CME_RUNTIME_PROCESS_TARGET}>"
)
add_dependencies(tst_RuntimeProcessPhase5 ${CME_RUNTIME_PROCESS_TARGET})

add_test(
    NAME tst_RuntimeProcessPhase5
    COMMAND tst_RuntimeProcessPhase5
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(tst_RuntimeProcessPhase5 PROPERTIES TIMEOUT 20)

# Phase 5 intentionally uses localhost plaintext gRPC without streaming or TLS.

# ── Graph Component portable package contract and store ──────────────────────
qt_add_executable(tst_GraphComponentPackage
    tst_GraphComponentPackage.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/WorkflowPipelineBridge.cpp
    ${CMAKE_SOURCE_DIR}/customize_example/src/extensions/providers/customizecomponenttypeprovider.cpp
    ${CMAKE_SOURCE_DIR}/component_map_editor/extensions/contracts/GraphComponentPackageContract.cpp
)

target_link_libraries(tst_GraphComponentPackage
    PRIVATE
        Qt6::Test
        cme_editor_ui_module
        cme_runtime_core
        cme_proto
        cme_example_proto
)

target_include_directories(tst_GraphComponentPackage
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_editor
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_SOURCE_DIR}/customize_example/src
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_GraphComponentPackage
    COMMAND tst_GraphComponentPackage
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Phase 6: Nested graph / composite component contract ─────────────────────
qt_add_executable(tst_RuntimeNestedGraphPhase6
    tst_RuntimeNestedGraphPhase6.cpp
)

target_link_libraries(tst_RuntimeNestedGraphPhase6
    PRIVATE
        Qt6::Test
        cme_runtime_core
        cme_proto
)

target_include_directories(tst_RuntimeNestedGraphPhase6
    PRIVATE
        ${CMAKE_SOURCE_DIR}/component_map_runtime/include
        ${CMAKE_BINARY_DIR}/proto
)

add_test(
    NAME tst_RuntimeNestedGraphPhase6
    COMMAND tst_RuntimeNestedGraphPhase6
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Phase 6 covers versioned composite validation and deterministic flatten compilation.
# Hierarchical persistence and runtime status aggregation remain follow-up work.

# Phase 6 compiler tests are included in tst_RuntimeNestedGraphPhase6.

# Bound every registered test so deadlocks cannot hang the full suite.
get_property(CME_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${CME_TESTS} PROPERTIES TIMEOUT 30)
set_tests_properties(tst_EditorQmlModuleContract PROPERTIES TIMEOUT 620)

# Phase 5 intentionally uses localhost plaintext gRPC without streaming or TLS.

cmake_minimum_required(VERSION 3.16)

project(customize_example VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick)

qt_standard_project_setup(REQUIRES 6.5)
if(COMMAND qt_policy)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(customize_example_app
    main.cpp
)

set(EXAMPLE_EXTENSION_MANIFEST_DIR "${CMAKE_CURRENT_BINARY_DIR}/extensions")
file(MAKE_DIRECTORY "${EXAMPLE_EXTENSION_MANIFEST_DIR}")
set(MANIFEST_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/extensions/manifests/built.extension.pack.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/extensions/manifests/manifest.customize.workflow.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/extensions/manifests/manifest.factory.pack.json"
)
# Loop through the manifest files and copy them to the build directory
foreach(MANIFEST_FILE ${MANIFEST_FILES})
    get_filename_component(MANIFEST_FILE_NAME ${MANIFEST_FILE} NAME)
    set(DESTINATION_FILE "${EXAMPLE_EXTENSION_MANIFEST_DIR}/${MANIFEST_FILE_NAME}")
    configure_file(
        "${MANIFEST_FILE}"
        "${DESTINATION_FILE}"
        COPYONLY
    )
endforeach()
add_definitions(-DEXAMPLE_EXTENSION_MANIFEST_DIR="${EXAMPLE_EXTENSION_MANIFEST_DIR}")

set(EXAMPLE_EXTENSION_RULE_DIR "${CMAKE_CURRENT_BINARY_DIR}/rules")
file(MAKE_DIRECTORY "${EXAMPLE_EXTENSION_RULE_DIR}")
set(EXAMPLE_EXTENSION_RULE_FILE "${EXAMPLE_EXTENSION_RULE_DIR}/rules.customize.workflow.json")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/extensions/manifests/rules.customize.workflow.json"
    "${EXAMPLE_EXTENSION_RULE_FILE}"
    COPYONLY
)
add_definitions(-DEXAMPLE_EXTENSION_RULE_FILE="${EXAMPLE_EXTENSION_RULE_FILE}")

set(COMPONENT_TYPES_DEFINITION_FILE "${CMAKE_CURRENT_BINARY_DIR}/component.types.definition.json")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/extensions/manifests/component.types.definition.json"
    "${COMPONENT_TYPES_DEFINITION_FILE}"
    COPYONLY
)
add_definitions(-DCOMPONENT_TYPES_DEFINITION_FILE="${COMPONENT_TYPES_DEFINITION_FILE}")

file(GLOB_RECURSE QML_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    *.qml
)

file(GLOB_RECURSE SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/
    *.cpp
    *.h
)

# Execution semantics providers belong to the runtime/simulator boundary.
list(FILTER SOURCE_FILES EXCLUDE REGEX ".*(ExecutionSemanticsProvider|customizeexecutionsanticsprovider|customizeextensionpack|runtime/|providers/validators/workflowvalidationprovider|sample_pack).*\\.(cpp|h)$")
# Runtime execution handlers are registered by the runtime extension boundary.
# The example app owns authoring providers and UI, not execution state.

qt_add_qml_module(customize_example_app
    URI customize_example
    RESOURCE_PREFIX /qt/qml
    VERSION 1.0
    QML_FILES
        ${QML_FILES}
    SOURCES
        ${SOURCE_FILES}
        src/extensions/providers/customizeextensionpack.cpp
        src/extensions/providers/customizeextensionpack.h
        src/WorkflowPipelineBridge.cpp
        src/WorkflowPipelineBridge.h
        src/extensions/providers/validators/workflowvalidationprovider.cpp
        src/extensions/providers/validators/workflowvalidationprovider.h
        src/extensions/sample_pack/SampleExecutionSemanticsProvider.cpp
        src/extensions/sample_pack/SampleExecutionSemanticsProvider.h
        src/extensions/providers/property_schemas/orderpropertyschemaprovider.cpp
        src/extensions/providers/property_schemas/orderpropertyschemaprovider.h
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(customize_example_app PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.customize_example_app
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(customize_example_app
    PRIVATE
        Qt6::Core
        Qt6::Quick
        cme_editor_ui_module
        cme_example_proto
)

target_include_directories(customize_example_app
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(customize_example_app
    PRIVATE
        CUSTOMIZE_SAMPLE_RECORDS_FILE="${CMAKE_CURRENT_SOURCE_DIR}/src/fixtures/sample_records.json"
        CUSTOMIZE_SAMPLE_ORDERS_FILE="${CMAKE_CURRENT_SOURCE_DIR}/src/fixtures/sample_orders.json"
        LOG_TAG="CMECustomizeExample"
        EXAMPLE_EXTENSION_MANIFEST_DIR="${EXAMPLE_EXTENSION_MANIFEST_DIR}"
        EXAMPLE_EXTENSION_RULE_FILE="${EXAMPLE_EXTENSION_RULE_FILE}"
)

install(TARGETS customize_example_app
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

cmake_minimum_required(VERSION 3.21)

find_package(Qt6 REQUIRED COMPONENTS Core)

set(EXAMPLE_RUNTIME_EXTENSION_HEADERS
    extensions/include/component_map_runtime/BuiltinFactoryExtension.h
    extensions/include/component_map_runtime/RecordPipelineExtension.h
    extensions/include/component_map_runtime/OrderFulfillmentExtension.h
)
set(EXAMPLE_RUNTIME_EXTENSION_SOURCES
    extensions/src/BuiltinFactoryExtension.cpp
    extensions/src/RecordPipelineExtension.cpp
    extensions/src/OrderFulfillmentExtension.cpp
    extensions/include/component_map_runtime/OrderFulfillmentState.h
    extensions/src/OrderFulfillmentState.cpp
    extensions/include/component_map_runtime/OrderFulfillmentPayload.h
    extensions/src/OrderFulfillmentPayload.cpp
)

if(CME_BUILD_RUNTIME)
    qt_add_executable(customize_example_runtime
        main.cpp
        ${EXAMPLE_RUNTIME_EXTENSION_HEADERS}
        ${EXAMPLE_RUNTIME_EXTENSION_SOURCES}
    )
    target_link_libraries(customize_example_runtime PRIVATE Qt6::Core cme_runtime_core cme_example_proto)
    target_include_directories(customize_example_runtime PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/extensions/include
        ${CMAKE_BINARY_DIR}/proto
    )
    target_compile_features(customize_example_runtime PRIVATE cxx_std_17)
    target_compile_definitions(customize_example_runtime PRIVATE LOG_TAG="CustomizeExampleRuntime")
endif()

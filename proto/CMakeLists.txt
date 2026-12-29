# Generic and example/domain protobuf targets are kept separate so library
# consumers do not transitively receive workflow-only payload contracts.
cmake_minimum_required(VERSION 3.21)

set(GENERIC_PROTO_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/graph.proto
    ${CMAKE_CURRENT_SOURCE_DIR}/runtime.proto
    ${CMAKE_CURRENT_SOURCE_DIR}/provider_templates.proto
)
file(GLOB ROOT_PROTO_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "*.proto")
list(FILTER ROOT_PROTO_FILES EXCLUDE REGEX "^(order_fulfillment|pipeline_record)\\.proto$")
list(TRANSFORM ROOT_PROTO_FILES PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")

add_library(cme_proto STATIC)
protobuf_generate(TARGET cme_proto PROTOS ${ROOT_PROTO_FILES})
set_target_properties(cme_proto PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cme_proto PRIVATE -w)
endif()
target_link_libraries(cme_proto PUBLIC protobuf::libprotobuf)
target_include_directories(cme_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

set(EXAMPLE_DOMAIN_PROTO_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/order_fulfillment.proto
    ${CMAKE_CURRENT_SOURCE_DIR}/pipeline_record.proto
)
add_library(cme_example_proto STATIC)
protobuf_generate(TARGET cme_example_proto PROTOS ${EXAMPLE_DOMAIN_PROTO_FILES})
set_target_properties(cme_example_proto PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cme_example_proto PRIVATE -w)
endif()
target_link_libraries(cme_example_proto PUBLIC protobuf::libprotobuf)
target_include_directories(cme_example_proto PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

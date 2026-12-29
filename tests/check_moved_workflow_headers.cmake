if(NOT DEFINED SOURCE_DIR)
  set(SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
endif()
foreach(HEADER IN ITEMS
    component_map_editor/extensions/sample_pack/SampleExtensionPack.h
    component_map_runtime/include/component_map_runtime/OrderFulfillmentExtension.h)
  if(EXISTS "${SOURCE_DIR}/${HEADER}")
    message(FATAL_ERROR "Moved workflow header remains in library-owned path: ${HEADER}")
  endif()
endforeach()
foreach(HEADER IN ITEMS
    customize_example/src/extensions/sample_pack/SampleExtensionPack.h
    customize_example/runtime/extensions/include/component_map_runtime/OrderFulfillmentExtension.h)
  if(NOT EXISTS "${SOURCE_DIR}/${HEADER}")
    message(FATAL_ERROR "Moved workflow header missing from example-owned path: ${HEADER}")
  endif()
endforeach()
message(STATUS "Moved workflow header scan passed")

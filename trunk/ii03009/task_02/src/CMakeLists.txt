add_library(ii03009_ModelLibrary INTERFACE)

target_sources(ii03009_ModelLibrary INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/Model_1_8.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/InputSignal.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/StabilityAnalyzer.h"
)

target_include_directories(ii03009_ModelLibrary INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
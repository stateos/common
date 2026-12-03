include_guard(GLOBAL)

if (NOT DEFINED TARGET_COMPILER)
    message(FATAL_ERROR "Please define TARGET_COMPILER before including the startup package")
endif()

if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${TARGET_COMPILER})
include("${CMAKE_CURRENT_LIST_DIR}/${TARGET_COMPILER}/config.cmake")
endif()

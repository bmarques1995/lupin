file(GLOB_RECURSE LRENDERER_SRC_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS "*.cc")
file(GLOB_RECURSE LRENDERER_HDR_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS "*.hh")

find_package(SDL3 CONFIG REQUIRED)

set(TARGET_NAME lupin_terminal)
add_library(${TARGET_NAME} ${LRENDERER_SRC_FILES} ${LRENDERER_HDR_FILES})
set_cxx_project_standards(${TARGET_NAME} 20 FALSE)
set_artifacts_dir(${TARGET_NAME} ${PROJECT_BINARY_DIR})
set_msvc_target_utf8(${TARGET_NAME})
set_msvc_debug_improvements(${TARGET_NAME})
target_include_directories(${TARGET_NAME} PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
                                                 $<INSTALL_INTERFACE:include/lupin_renderer>)
target_link_libraries(${TARGET_NAME} PUBLIC SDL3::SDL3)
enable_coverage(${TARGET_NAME})
target_compile_definitions(${TARGET_NAME} PUBLIC $<$<CONFIG:Debug>:LRENDERER_DEBUG>)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    target_compile_definitions(${TARGET_NAME} PUBLIC LRENDERER_PLATFORM_WINDOWS WIN32_LEAN_AND_MEAN NOMINMAX)
    if(BUILD_SHARED_LIBS)
        target_compile_definitions(${TARGET_NAME} PRIVATE LRENDERER_EXPORTS INTERFACE LRENDERER_IMPORTS)
    endif()
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
	target_compile_definitions(${TARGET_NAME} PUBLIC LRENDERER_PLATFORM_MACOS)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
	target_compile_definitions(${TARGET_NAME} PUBLIC LRENDERER_PLATFORM_LINUX)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "FreeBSD")
    target_compile_definitions(${TARGET_NAME} PUBLIC LRENDERER_PLATFORM_FREEBSD)
endif()

target_installation_behaviour(TARGET_NAME ${TARGET_NAME}
                              CONFIG_FILE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.cmake.in
                              USE_SHARE TRUE
                              VERSION ${PROJECT_VERSION}
                              PROJECT_NAME ${PROJECT_NAME}
                              NAMESPACE ${PROJECT_CMAKE_NAMESPACE}
                              COMPONENT ${PROJECT_CMAKE_NAMESPACE}
                              HEADER_INPUT ${CMAKE_CURRENT_SOURCE_DIR}/
                              HEADER_OUTPUT include/lupin_renderer)

deploy_runtime_dependencies(${TARGET_NAME})
install_runtime_dependencies_for_libs(TARGETS SDL3::SDL3)
target_compile_options(${TARGET_NAME} PUBLIC
    "$<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>:/MDd>"
    "$<$<AND:$<CXX_COMPILER_ID:MSVC>,$<NOT:$<CONFIG:Debug>>>:/MD>"
)
target_link_options(${TARGET_NAME} PUBLIC
    "$<$<CXX_COMPILER_ID:MSVC>:/VERBOSE:LIB>"
)

set(TARGET_NAME lupin_glfw_freetype_sample)
set(REPL_SOURCES entry.cc)

add_executable(${TARGET_NAME} ${REPL_SOURCES})

find_package(glfw3 CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(Freetype REQUIRED)

target_link_libraries(${TARGET_NAME} PRIVATE Freetype::Freetype glfw SDL3::SDL3 glm::glm-header-only glad::glad)



if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(STAR_COMPILE_ECOSYS MATCHES "llvm")
        enable_llvm_memory_debug(${TARGET_NAME})
    endif()
endif()

set_cxx_project_standards(${TARGET_NAME} 20 FALSE)
set_artifacts_dir(${TARGET_NAME} ${PROJECT_BINARY_DIR})
set_msvc_target_utf8(${TARGET_NAME})
set_msvc_debug_improvements(${TARGET_NAME})
if(NOT WIN32)
    append_rpath(TARGET_NAME ${TARGET_NAME} BUILD_EXTRA_PATH ${ARTIFACT_PREFIX} INSTALL_EXTRA_PATH ${ARTIFACT_PREFIX})
endif()

if(WIN32)
    set_target_properties(${TARGET_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
	target_link_options(${TARGET_NAME} PRIVATE "/ENTRY:mainCRTStartup")
endif()

target_installation_behaviour(TARGET_NAME ${TARGET_NAME}
                              CONFIG_FILE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.cmake.in
                              VERSION ${PROJECT_VERSION}
                              USE_SHARE TRUE
                              PROJECT_NAME ${PROJECT_NAME}
                              NAMESPACE ${PROJECT_CMAKE_NAMESPACE}
                              COMPONENT ${PROJECT_CMAKE_NAMESPACE})
deploy_runtime_dependencies(${TARGET_NAME})

if(LUPIN_ENABLE_PACKAGING)
    set_target_properties(${TARGET_NAME} PROPERTIES OUTPUT_NAME "star")
endif()
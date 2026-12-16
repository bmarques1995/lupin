set(TARGET_NAME lupin_sdl_sample)
file(GLOB_RECURSE REPL_SOURCES CONFIGURE_DEPENDS "*.cc" "*.hh")

add_executable(${TARGET_NAME} ${REPL_SOURCES})

find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(Freetype CONFIG REQUIRED)
find_package(PNG CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED)
#find_package(unofficial-artery-font CONFIG REQUIRED)
find_package(msdf-atlas-gen CONFIG REQUIRED)
find_package(JsonCpp CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

target_link_libraries(${TARGET_NAME} PRIVATE Freetype::Freetype
                                             SDL3::SDL3
                                             d3d11
                                             dxgi
                                             d3dcompiler
                                             glm::glm-header-only
                                             PNG::PNG
                                             Eigen3::Eigen
                                             JsonCpp::JsonCpp
                                             msdf-atlas-gen::msdf-atlas-gen)

target_compile_definitions(${TARGET_NAME} PUBLIC $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN>
                                                 $<$<PLATFORM_ID:Windows>:LUPIN_WIN32>
                                                 $<$<OR:$<C_COMPILER_FRONTEND_VARIANT:MSVC>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>:LUPIN_MSVC>
                                                 $<$<PLATFORM_ID:Windows>:NOMINMAX>)

find_path(ARTERY_FONT_INCLUDE_DIR
    NAMES artery-font.h
    PATH_SUFFIXES artery-font
    REQUIRED
)

get_filename_component(ARTERY_FONT_INCLUDE_DIR
    "${ARTERY_FONT_INCLUDE_DIR}"
    DIRECTORY
)

target_include_directories(${TARGET_NAME}
    PRIVATE
        "${ARTERY_FONT_INCLUDE_DIR}"
)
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

make_directory(${PROJECT_BINARY_DIR}/bin/sdl_sample_shaders)

add_custom_target(copy_sdl_sample_resources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        ${PROJECT_BINARY_DIR}/bin/sdl_sample_shaders
        COMMENT "Copying resources into binary directory")

add_dependencies(${TARGET_NAME} copy_sdl_sample_resources)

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
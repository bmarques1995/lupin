cmake_minimum_required(VERSION 3.28)

project(Starlang VERSION 0.1.0)

option(STAR_BUILD_CLI "Build the command line interface" ON)
option(STAR_BUILD_TESTS "Build tests" ON)

option(BUILD_SHARED_LIBS "Build star as a shared lib" OFF)

set(PROJECT_CMAKE_NAMESPACE star)
set(STAR_COMPILE_ECOSYS)
if(MSVC)
    set(STAR_COMPILE_ECOSYS "msvc")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	set(STAR_COMPILE_ECOSYS "llvm")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
	set(STAR_COMPILE_ECOSYS "gcc")
endif()

set(DOWNLOAD_DIR "${PROJECT_BINARY_DIR}/downloads")

file(MAKE_DIRECTORY "${DOWNLOAD_DIR}")

function(download_file URL FILENAME)
    set(FILE_PATH "${DOWNLOAD_DIR}/${FILENAME}")

    if(EXISTS "${FILE_PATH}")
        message(STATUS "File: ${FILENAME} found")
    else()
        message(STATUS "Downloading: ${FILENAME}")

        file(DOWNLOAD
            "${URL}"
            "${FILE_PATH}"
            SHOW_PROGRESS
            STATUS DOWNLOAD_STATUS
            TLS_VERIFY ON
        )

        list(GET DOWNLOAD_STATUS 0 STATUS_CODE)

        if(NOT STATUS_CODE EQUAL 0)
            file(REMOVE "${FILE_PATH}")
            list(GET DOWNLOAD_STATUS 1 ERROR_MESSAGE)

            message(FATAL_ERROR
                "Download of ${FILENAME} failed: ${ERROR_MESSAGE}"
            )
        endif()

        message(STATUS "Download concluído: ${FILENAME}")
    endif()
endfunction()

include(FetchContent)

set(FETCHCONTENT_FULLY_DISCONNECTED OFF)
set(FETCHCONTENT_UPDATES_DISCONNECTED OFF)

FetchContent_Declare(
	artery
	GIT_REPOSITORY	https://github.com/Chlumsky/artery-font-format.git
	GIT_TAG 	24509f7fbc896141d6e7cf686ea62a0dad992e1e #refs/tags/1.1.1
    SOURCE_DIR ${PROJECT_BINARY_DIR}/artery_font
)

FetchContent_MakeAvailable(artery)

download_file(
    "https://github.com/JoeyDeVries/LearnOpenGL/raw/refs/heads/master/resources/fonts/Antonio-Regular.ttf"
    "Antonio-Regular.ttf"
)

macro(enable_coverage target)
    if(STAR_ENABLE_LLVM_COVERAGE AND STAR_COMPILE_ECOSYS MATCHES "llvm")
        target_compile_options(${target} PRIVATE -fprofile-instr-generate -fcoverage-mapping)
        target_link_options(${target} PRIVATE -fprofile-instr-generate)
    endif()
endmacro()

function(enable_llvm_memory_debug TARGET_NAME)
	if(STAR_COMPILE_ECOSYS MATCHES "llvm")
		target_compile_options(${TARGET_NAME} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
		target_link_options(${TARGET_NAME} PRIVATE -fsanitize=address)
	endif()
endfunction()

function(set_msvc_debug_improvements TARGET_NAME)
    if(MSVC)
        target_compile_options(${TARGET_NAME} PRIVATE
            $<$<CONFIG:Debug>:/Od>
            $<$<CONFIG:Debug>:/Zi>
        )

        target_link_options(${TARGET_NAME} PRIVATE
            $<$<CONFIG:Debug>:/DEBUG>
        )
    endif()
endfunction()

if(VCPKG_PREFIX_PATH AND VCPKG_TARGET_TRIPLET)
    set(CMAKE_PREFIX_PATH "${VCPKG_PREFIX_PATH}")
endif()

set(ARTIFACT_PREFIX ${PROJECT_BINARY_DIR})
if(WIN32)
    set(ARTIFACT_PREFIX ${CMAKE_INSTALL_PREFIX})
endif()

if(USES_VCPKG)
    set(VCPKG_CURRENT_PREFIX ${VCPKG_PREFIX_PATH}/${VCPKG_TARGET_TRIPLET})
    list(APPEND CMAKE_PREFIX_PATH ${VCPKG_CURRENT_PREFIX})
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
		set(VCPKG_CURRENT_PREFIX ${VCPKG_CURRENT_PREFIX}/debug)
    endif()
    if(WIN32)
        set(ARTIFACT_PREFIX ${VCPKG_CURRENT_PREFIX})
    endif()
endif()

# 2. Declare the download location and version details
FetchContent_Declare(
    cmake_helpers
    GIT_REPOSITORY https://github.com/bmarques1995/cmake_helpers.git
    #GIT_TAG        v1.14.0 # Best practice: Use a specific tag or commit hash
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/cmake_helpers
)

# 3. Download the library and make its targets available
FetchContent_MakeAvailable(cmake_helpers)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR};${PROJECT_SOURCE_DIR}/cmake_helpers")

include(target_destination)
include(source_downloader)
include(InstallRequiredSystemLibraries)
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

add_subdirectory(renderer)
add_subdirectory(app)
add_subdirectory(samples/sdl_window)
add_subdirectory(samples/gl_freetype)

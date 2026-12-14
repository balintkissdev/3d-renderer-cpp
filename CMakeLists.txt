# Manage project source code organization, local download and build of
# dependencies, executable build customization and distributable packaging.
cmake_minimum_required(VERSION 3.16 FATAL_ERROR)
set(PROJECT_NAME 3DRenderer)
project(${PROJECT_NAME})

set(THIRDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/")

# Set default build type to Release if not specified
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "Setting build type to 'Release' default.")
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# TODO: Automate from git tag
set(PROJECT_VERSION_MAJOR 0)
set(PROJECT_VERSION_MINOR 3)
set(PROJECT_VERSION_PATCH 1)
set(PROJECT_VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH})

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(WITH_GLFW "Use GLFW window implementation instead of native Win32 API (available only on Windows)" OFF)
if(WIN32)
    if(WITH_GLFW)
        set(WINDOW_PLATFORM_GLFW TRUE)
        set(WINDOW_PLATFORM_DEF "WINDOW_PLATFORM_GLFW")
        message(STATUS "Using GLFW window implementation on Windows")
    else()
        set(WINDOW_PLATFORM_WIN32 TRUE)
        set(WINDOW_PLATFORM_DEF "WINDOW_PLATFORM_WIN32")
        message(STATUS "Using native Win32 API window implementation")
    endif()
else()
    set(WINDOW_PLATFORM_GLFW TRUE)
    set(WINDOW_PLATFORM_DEF "WINDOW_PLATFORM_GLFW")
    message(STATUS "Using GLFW window implementation (required for non-Windows)")
endif()

option(WITH_GAMEINPUT "Use Microsoft GameInput API (available only with native Win32 window implementation)" OFF)
if(WITH_GAMEINPUT)
    if(WINDOW_PLATFORM_WIN32)
        message(STATUS "Using Microsoft GameInput API")
    else()
        message(FATAL_ERROR "Microsoft GameInput API is only available on native Win32 window implementation")
    endif()
endif()

option(WITH_PIX "Use PIX Event Runtime (available only with native Win32 window implementation)" OFF)
if(WITH_PIX)
    if(WINDOW_PLATFORM_WIN32)
        message(STATUS "Using PIX Event Runtime")
    else()
        message(FATAL_ERROR "PIX Event Runtime is only available on native Win32 window implementation")
    endif()
endif()

# Globally build without need to link to Visual C++ Runtime DLLs (needs Visual
# C++ Redistributable installed on user's system, use "dumpbin /dependents" in MSVC Developer
# Command Prompt to verify required DLLs to ship) not for just app but
# dependencies built by this project too.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

# Enable Link-Time Optimization (LTO) for everything by default
include(CheckIPOSupported)
check_ipo_supported(RESULT IPO_SUPPORTED_RESULT OUTPUT IPO_SUPPORT_ERROR)
if(IPO_SUPPORTED_RESULT)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
else()
    message(WARNING "IPO is not supported: ${IPO_SUPPORT_ERROR}")
endif()

add_executable(${PROJECT_NAME} "")

# Set executable compiler flags
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED YES
    WIN32_EXECUTABLE $<BOOL:${WIN32}>
    VS_DEBUGGER_WORKING_DIRECTORY "$(OutDir)"
)
# Treating compiler warnings as errors is turned off by default but can be
# enabled with `-DBUILD_WERROR=ON` during the CMake configuration. This is
# because the common practice in open-source projects is to **not** enable
# build warnigns as errors by default, avoiding situations where people with
# different build environments encounter warnings that prevent them from
# building without modifying the `CMakeLists.txt` file.
option(BUILD_WERROR "Treat compiler warnings as errors")
target_compile_options(${PROJECT_NAME} PRIVATE
    # Disable exceptions
    # TODO: Find a way to disable exceptions on MSVC without breaking build
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-fno-exceptions>
    # Disable RTTI
    $<IF:$<CXX_COMPILER_ID:MSVC>,/GR-,-fno-rtti>
    # Optimize using fast floating point behavior
    $<IF:$<CXX_COMPILER_ID:MSVC>,/fp:fast,-ffast-math>
    # Enable warnings
    # TODO: Only disable -Wlanguage-extension-token on clang running on Windows
    $<IF:$<CXX_COMPILER_ID:MSVC>,/W4,-Wall -Wextra -Wpedantic -Wno-language-extension-token>
    # Warnings as errors if enabled
    $<$<BOOL:${BUILD_WERROR}>:$<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>>
)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN>
    "${WINDOW_PLATFORM_DEF}"
    $<$<BOOL:${WITH_GAMEINPUT}>:GAMEINPUT_ENABLED>
    $<$<BOOL:${WITH_PIX}>:PIX_ENABLED>
)

option(ENABLE_CLANG_TIDY "Enable static code analysis with clang-tidy during build")
if(ENABLE_CLANG_TIDY)
    find_program(
        CLANG_TIDY_EXE
        NAMES clang-tidy
    )
# FIXME: clang-tidy doesn't work together with Emscripten
    if(CLANG_TIDY_EXE AND NOT EMSCRIPTEN)
        message(STATUS "clang-tidy found: ${CLANG_TIDY_EXE}")
        execute_process(
            COMMAND ${CLANG_TIDY_EXE} --version
            OUTPUT_VARIABLE CLANG_TIDY_VERSION
        )
        message(STATUS "clang-tidy version: ${CLANG_TIDY_VERSION}")
        set(DO_CLANG_TIDY
            "${CLANG_TIDY_EXE}"
            "-p=${CMAKE_BINARY_DIR}"
            "--header-filter=^${CMAKE_SOURCE_DIR}/src/.*"
        )
        set_target_properties(${PROJECT_NAME} PROPERTIES CXX_CLANG_TIDY "${DO_CLANG_TIDY}")
    else()
        message(STATUS "clang-tidy not found.")
    endif()
else()
    unset(CLANG_TIDY_EXE CACHE)
    message(STATUS "clang-tidy is disabled.")
endif()

add_subdirectory(src)
add_subdirectory(${THIRDPARTY_DIR})

# Header includes
set(INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src")
# Make sure to use system includes to avoid clang-tidy checks on them
set(SYSTEM_INCLUDE_DIRS
    "${THIRDPARTY_DIR}"
    "${THIRDPARTY_DIR}assimp/include"
    "${THIRDPARTY_DIR}glad/include"
    "${THIRDPARTY_DIR}glm"
    "${THIRDPARTY_DIR}imgui"
    "${THIRDPARTY_DIR}imgui/backends"
)
if(WINDOW_PLATFORM_GLFW)
    list(APPEND SYSTEM_INCLUDE_DIRS "${THIRDPARTY_DIR}glfw/include")
elseif(WINDOW_PLATFORM_WIN32)
    list(APPEND SYSTEM_INCLUDE_DIRS "${THIRDPARTY_DIR}DirectXTex")
endif()

target_include_directories(${PROJECT_NAME}
    PRIVATE ${INCLUDE_DIRS}
    SYSTEM PRIVATE ${SYSTEM_INCLUDE_DIRS}
)

# Link libraries
set(LINKER_LIBS
    assimp
    glad
    glm::glm
    imgui
    stb_image_write
    # "-sUSE_GLFW=3" linker option uses Emscripten GLFW package for WebAssembly
)
if(WINDOW_PLATFORM_GLFW)
    list(APPEND LINKER_LIBS glfw)
elseif(WINDOW_PLATFORM_WIN32)
    list(APPEND LINKER_LIBS
        d3d12
        dxgi
        d3dcompiler
        dxguid  # Dependency for DirectXTex, see https://learn.microsoft.com/en-us/windows/win32/prog-dx-with-com#guids
        DirectXTex
        $<$<BOOL:${WITH_GAMEINPUT}>:GameInput>
        $<$<BOOL:${WITH_PIX}>:PixEvents>
    )
endif()
if(NOT EMSCRIPTEN)
    find_package(OpenGL REQUIRED)
    list(APPEND LINKER_LIBS OpenGL::GL)
endif()
target_link_libraries(${PROJECT_NAME} PRIVATE ${LINKER_LIBS})

# Copy assets
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)
if(WITH_PIX)
    add_custom_command(
        TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_PROPERTY:PixEvents,IMPORTED_LOCATION>"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    )
endif()

# Linker options for WebAssembly build
if(EMSCRIPTEN)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        SUFFIX ".html"
    )
    target_link_options(${PROJECT_NAME} PRIVATE
        "-sMIN_WEBGL_VERSION=2"
        "-sMAX_WEBGL_VERSION=2"
        # TODO: Consider switching to --use-port=contrib.glfw3 once fixed imgui bug
        "-sUSE_GLFW=3"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sINITIAL_MEMORY=256MB"
        --preload-file "assets"
        --shell-file "${PROJECT_SOURCE_DIR}/src/shell_minimal.html"
        --emrun
    )
endif()

# Create distributable ZIP file for Windows releases
if(WIN32)
    set(CPACK_PACKAGE_NAME "3DRenderer")
    set(CPACK_PACKAGE_DESCRIPTION "Hardware 3D renderer")
    set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
    set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
    set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
    set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
    set(CPACK_RESOURCE_FILE_README "${PROJECT_SOURCE_DIR}/README.md")
    set(CPACK_RESOURCE_FILE_THIRDPARTY_LICENSES "${PROJECT_SOURCE_DIR}/THIRD_PARTY_LICENSES.txt")

    install(FILES "${CPACK_RESOURCE_FILE_LICENSE}" "${CPACK_RESOURCE_FILE_README}" "${CPACK_RESOURCE_FILE_THIRDPARTY_LICENSES}" DESTINATION ".")
    install(TARGETS ${PROJECT_NAME} RUNTIME CONFIGURATIONS Release DESTINATION ".")
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets/" DESTINATION "assets")
    set(CPACK_GENERATOR ZIP)
    include(CPack)
# Copy WebAssembly build on "make install" for easy web upload
elseif(EMSCRIPTEN)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.data" DESTINATION ".")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.js" DESTINATION ".")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.wasm" DESTINATION ".")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.html" RENAME "index.html" DESTINATION ".")
# Linux releases are distributed as AppImage files for compatibility with multiple distros
else()
    # Keep "assets" and "share" folder separate to avoid packaging icon as asset for the app
    set(ICON "${PROJECT_SOURCE_DIR}/share/icons/appimage.svg")
    install(CODE
    "include(${PROJECT_SOURCE_DIR}/cmake/modules/appimage.cmake)
    make_appimage(
        EXE \"${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}\"
        NAME \"${PROJECT_NAME}\"
        ICON \"${ICON}\"
        DIR_ICON \"${ICON}\"
        OUTPUT_NAME \"${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}.AppImage\"
        ASSETS \"${CMAKE_CURRENT_BINARY_DIR}/assets\"
    )
    "
    COMPONENT Runtime
    )
endif()

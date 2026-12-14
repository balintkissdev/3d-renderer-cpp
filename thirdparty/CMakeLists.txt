# GLFW
#
# Use GLFW for desktop build, otherwise skip this and use bundled
# Emscripten package
if(NOT EMSCRIPTEN AND WINDOW_PLATFORM_GLFW)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    add_subdirectory("${THIRDPARTY_DIR}glfw")
endif()

# GLAD
set(GLAD_SRC_DIR "${THIRDPARTY_DIR}glad/src/")
if(EMSCRIPTEN)
    set(GLAD_SOURCES "${GLAD_SRC_DIR}gles2.c")
else()
    set(GLAD_SOURCES "${GLAD_SRC_DIR}gl.c")
    if(WIN32)
        list(APPEND GLAD_SOURCES "${GLAD_SRC_DIR}wgl.c")
    endif()
endif()
add_library(glad "${GLAD_SOURCES}")

target_include_directories(glad
    SYSTEM
    PRIVATE
        "${THIRDPARTY_DIR}glad/include"
)

# GLM
add_subdirectory("${THIRDPARTY_DIR}glm")

# Assimp
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)  # TODO: Bugprone because not scoped to Assimp build
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
add_subdirectory("${THIRDPARTY_DIR}assimp")
if(EMSCRIPTEN)
    # Fix header include error for assimp/contrib/poly2tri/poly2tri/common/shapes.h.
    # Uses std::ostream without including <ostream>,
    # which libc++ used by Emscripten does not pull in transitively.
    target_compile_options(assimp PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ostream>"
    )
endif()

# Dear ImGUI
if(WINDOW_PLATFORM_WIN32)
    set(IMGUI_WINDOW_IMPL imgui_impl_win32)
else()
    set(IMGUI_WINDOW_IMPL imgui_impl_glfw)
endif()
set(IMGUI_DIR "${THIRDPARTY_DIR}imgui/")
set(IMGUI_SOURCES
    "${IMGUI_DIR}imgui.cpp"
    "${IMGUI_DIR}imgui_draw.cpp"
    "${IMGUI_DIR}imgui_tables.cpp"
    "${IMGUI_DIR}imgui_widgets.cpp"
    "${IMGUI_DIR}backends/${IMGUI_WINDOW_IMPL}.cpp"
    "${IMGUI_DIR}backends/imgui_impl_opengl3.cpp"
)
if(WINDOW_PLATFORM_WIN32)
    list(APPEND IMGUI_SOURCES "${IMGUI_DIR}backends/imgui_impl_dx12.cpp")
endif()
add_library(imgui STATIC ${IMGUI_SOURCES})
set(IMGUI_INCLUDE_DIRS "${IMGUI_DIR}")
if(NOT EMSCRIPTEN)
    list(APPEND IMGUI_INCLUDE_DIRS "${THIRDPARTY_DIR}glfw/include")
endif()
target_include_directories(imgui
    SYSTEM
    PRIVATE
        "${IMGUI_INCLUDE_DIRS}"
)
target_compile_options(imgui INTERFACE
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wno-nontrivial-memcall>
)

if(WINDOW_PLATFORM_WIN32)
    # DirectXTex
    set(BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_SAMPLE OFF CACHE BOOL "" FORCE)
    set(BC_USE_OPENMP OFF CACHE BOOL "" FORCE)
    add_subdirectory("${THIRDPARTY_DIR}DirectXTex")

    # Microsoft GameInput API
    if(WITH_GAMEINPUT)
        add_library(GameInput STATIC IMPORTED GLOBAL)
        set(GAMEINPUT_DIR "${THIRDPARTY_DIR}GameInput/native/")
        set_target_properties(GameInput PROPERTIES
            IMPORTED_LOCATION "${GAMEINPUT_DIR}lib/x64/GameInput.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${GAMEINPUT_DIR}include"
        )
    endif()

    # Pix Event Runtime
    if(WITH_PIX)
        add_library(PixEvents SHARED IMPORTED GLOBAL)
        set(PIX_EVENTS_DIR "${THIRDPARTY_DIR}PixEvents/")
        set(PIX_EVENTS_BIN_DIR "${PIX_EVENTS_DIR}bin/x64/")
        set_target_properties(PixEvents PROPERTIES
            IMPORTED_LOCATION "${PIX_EVENTS_BIN_DIR}WinPixEventRuntime.dll"
            IMPORTED_IMPLIB "${PIX_EVENTS_BIN_DIR}WinPixEventRuntime.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${PIX_EVENTS_DIR}Include"
        )
    endif()
endif()

# stb_image_write
add_library(stb_image_write STATIC "${THIRDPARTY_DIR}stb_image_write.c")
target_include_directories(stb_image_write
    SYSTEM
    PRIVATE
        "${THIRDPARTY_DIR}"
)

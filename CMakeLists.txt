cmake_minimum_required(VERSION 4.2)
project(raymarching C)

set(CMAKE_C_STANDARD 17)

find_package(Vulkan REQUIRED)

include(FetchContent)

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE)

FetchContent_Declare(cglm
    GIT_REPOSITORY https://github.com/recp/cglm.git
    GIT_TAG        v0.9.6
    GIT_SHALLOW    TRUE
    EXCLUDE_FROM_ALL)  # header-only use; don't build cglm's DLL

# Nuklear: single-header C UI library. The repo has no CMakeLists, so
# MakeAvailable only downloads it; we expose it as a header-only target below.
FetchContent_Declare(nuklear
    GIT_REPOSITORY https://github.com/Immediate-Mode-UI/Nuklear.git
    GIT_TAG        v4.13.4
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(glfw cglm nuklear)

# nuklear.h + the GLFW/Vulkan backend (nuklear_glfw_vulkan.h). SYSTEM keeps
# their warnings out of our build output.
add_library(nuklear INTERFACE
        src/interpreter.h)
target_include_directories(nuklear SYSTEM INTERFACE
    ${nuklear_SOURCE_DIR}
    ${nuklear_SOURCE_DIR}/demo/glfw_vulkan)

# Nuklear feature flags. They change struct layouts, so every file that
# includes nuklear.h must see the same set -- defining them here guarantees it.
# (Keep in sync with the copy in .clangd.)
target_compile_definitions(nuklear INTERFACE
    NK_INCLUDE_FIXED_TYPES
    NK_INCLUDE_STANDARD_IO
    NK_INCLUDE_STANDARD_VARARGS
    NK_INCLUDE_DEFAULT_ALLOCATOR
    NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    NK_INCLUDE_FONT_BAKING
    NK_INCLUDE_DEFAULT_FONT)

add_executable(raymarching src/main.c src/utils.h src/toolkit.h 
               src/structs.h src/context.h src/window.h src/renderer.h)

target_link_libraries(raymarching PRIVATE Vulkan::Vulkan glfw cglm_headers nuklear)

# Vulkan uses a 0..1 depth range (cglm defaults to OpenGL's -1..1)
target_compile_definitions(raymarching PRIVATE CGLM_FORCE_DEPTH_ZERO_TO_ONE)

# Make <GLFW/glfw3.h> include <vulkan/vulkan.h> and declare its Vulkan API
# (glfwCreateWindowSurface etc.) no matter which header includes GLFW first.
# (Keep in sync with the copy in .clangd.)
target_compile_definitions(raymarching PRIVATE GLFW_INCLUDE_VULKAN)

# --- Shaders: compile GLSL -> SPIR-V at build time with glslc ---
find_program(GLSLC glslc HINTS $ENV{VULKAN_SDK}/Bin REQUIRED)

set(SHADER_SOURCES
    ${CMAKE_SOURCE_DIR}/shaders/raymarching.comp)

set(SHADER_OUTPUT_DIR ${CMAKE_BINARY_DIR}/shaders)

set(SPIRV_FILES)
foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV ${SHADER_OUTPUT_DIR}/${SHADER_NAME}.spv)
    add_custom_command(
        OUTPUT ${SPIRV}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_OUTPUT_DIR}
        COMMAND ${GLSLC} --target-env=vulkan1.3 ${SHADER} -o ${SPIRV}
        DEPENDS ${SHADER}
        COMMENT "Compiling shader ${SHADER_NAME}")
    list(APPEND SPIRV_FILES ${SPIRV})
endforeach()

add_custom_target(Shaders DEPENDS ${SPIRV_FILES})
add_dependencies(raymarching Shaders)
target_compile_definitions(raymarching PRIVATE SHADER_DIR="${SHADER_OUTPUT_DIR}/")

# Copy the compiled shaders next to the executable, so the exe + .spv files
# in that folder can be shipped as-is (the loader looks there first).
add_custom_command(TARGET raymarching POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SPIRV_FILES} $<TARGET_FILE_DIR:raymarching>
    COMMENT "Copying shaders next to the executable")

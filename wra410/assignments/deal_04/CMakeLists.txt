cmake_minimum_required(VERSION 3.21)

project(Main LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(vendor/SDL EXCLUDE_FROM_ALL)
add_subdirectory(vendor/SDL_image EXCLUDE_FROM_ALL)

add_executable(Main
    src/main.c
)

target_link_libraries(Main PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
)

set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/shaders"
)
set_property(
    TARGET Main
    APPEND
    PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/shaders"
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(EMSCRIPTEN)
    set_property(TARGET Main PROPERTY LINKER_LANGUAGE CXX)

    target_link_options(Main PRIVATE
        "--preload-file"
        "${CMAKE_SOURCE_DIR}/assets@/assets"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sMIN_WEBGL_VERSION=2"
        "-sMAX_WEBGL_VERSION=2"
        "-sUSE_WEBGL2=1"
        "--preload-file=${CMAKE_SOURCE_DIR}/shaders@/shaders"
        "-sEXPORTED_RUNTIME_METHODS=['ccall']"
    )
endif()
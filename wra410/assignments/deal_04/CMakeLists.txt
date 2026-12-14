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

if(EMSCRIPTEN)
    set_property(TARGET Main PROPERTY LINKER_LANGUAGE CXX)

    target_link_options(Main PRIVATE
        "--preload-file"
        "${CMAKE_SOURCE_DIR}/assets@/assets"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sMIN_WEBGL_VERSION=2"
        "-sMAX_WEBGL_VERSION=2"
    )
endif()
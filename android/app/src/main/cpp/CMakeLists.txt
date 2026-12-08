cmake_minimum_required(VERSION 3.22.1)
project(outonparole C)

set(CMAKE_C_STANDARD 11)
get_filename_component(OOP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)

# Build raylib for Android (OpenGL ES 3.0)
set(PLATFORM "Android" CACHE STRING "" FORCE)
set(GRAPHICS "GRAPHICS_API_OPENGL_ES3" CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("${OOP_ROOT}/raw/raylib" raylib_build)

file(GLOB OOP_SRC "${OOP_ROOT}/src/*.c")
list(APPEND OOP_SRC
    "${OOP_ROOT}/build/assets.c"
    "${OOP_ROOT}/build/sfx.c"
    "${OOP_ROOT}/build/game_icon.c"
)

add_library(outonparole SHARED ${OOP_SRC})

target_include_directories(outonparole PRIVATE
    "${OOP_ROOT}/src"
    "${OOP_ROOT}/raw/raylib/src"
)

target_compile_definitions(outonparole PRIVATE
    RELEASE
    PLATFORM_ANDROID
    GRAPHICS_API_OPENGL_ES3
)

target_link_libraries(outonparole
    raylib
    android
    log
    EGL
    GLESv3
    OpenSLES
    m
)

cmake_minimum_required(VERSION 3.18)
project(bullet_survival C)

set(CMAKE_C_STANDARD 11)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/raylib raylib_build)

add_executable(bullet_survival src/main.c)

target_link_libraries(bullet_survival PRIVATE raylib m)

if (ANDROID)
    # raylib's Android backend needs these
    target_link_libraries(bullet_survival PRIVATE log android EGL GLESv2 openal)
endif()

if (NOT ANDROID)
    # native builds: GL + X11 headers handled by raylib's own cmake
endif()

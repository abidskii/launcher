cmake_minimum_required(VERSION 3.24)

project(Launcher LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

add_executable(launcher
    src/main.cpp
    src/app_indexer.cpp
    src/app_launcher.cpp
    src/app_icon.cpp
    src/desktop.cpp
)
target_include_directories(launcher PRIVATE include)

set_target_properties(launcher PROPERTIES WIN32_EXECUTABLE "$<CONFIG:Release>")
if(MSVC)
    # Keep main() as the entry point for the Windows GUI build.
    target_link_options(launcher PRIVATE "$<$<CONFIG:Release>:/ENTRY:mainCRTStartup>")
endif()

target_link_libraries(launcher PRIVATE raylib shell32 ole32 uuid comctl32 windowscodecs)

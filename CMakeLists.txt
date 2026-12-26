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
    src/search.cpp
)
target_include_directories(launcher PRIVATE include)

set_target_properties(launcher PROPERTIES WIN32_EXECUTABLE "$<CONFIG:Release>")
if(MSVC)
    # Keep main() as the entry point for the Windows GUI build.
    target_link_options(launcher PRIVATE "$<$<CONFIG:Release>:/ENTRY:mainCRTStartup>")
endif()

target_link_libraries(launcher PRIVATE raylib shell32 ole32 uuid comctl32 windowscodecs)

enable_testing()
add_executable(search_tests tests/search_tests.cpp src/search.cpp)
target_include_directories(search_tests PRIVATE include)
add_test(NAME search_ranking COMMAND search_tests)

add_executable(launcher_bench EXCLUDE_FROM_ALL
    benchmarks/bench.cpp benchmarks/probe.cpp
    src/app_icon.cpp src/app_indexer.cpp src/search.cpp
)
target_include_directories(launcher_bench PRIVATE include)
target_link_libraries(launcher_bench PRIVATE raylib shell32 ole32 uuid windowscodecs psapi)

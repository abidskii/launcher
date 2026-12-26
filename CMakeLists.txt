cmake_minimum_required(VERSION 3.24)

project(Launcher VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
option(LAUNCHER_PACKAGE "Build a standalone launcher with opt-in local history" OFF)
if(MSVC AND LAUNCHER_PACKAGE)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_SCREEN_CAPTURE OFF CACHE BOOL "" FORCE)
set(SUPPORT_GIF_RECORDING OFF CACHE BOOL "" FORCE)
set(SUPPORT_AUTOMATION_EVENTS OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RAUDIO OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG c1ab645ca298a2801097931d1079b10ff7eb9df8 # raylib 5.5
)

FetchContent_MakeAvailable(raylib)

add_library(launcher_search STATIC src/search.cpp src/usage_history.cpp)
target_include_directories(launcher_search PUBLIC include)
target_link_libraries(launcher_search PRIVATE shell32 ole32 uuid)

add_library(launcher_index STATIC src/app_indexer.cpp src/index_watcher.cpp)
target_include_directories(launcher_index PUBLIC include)
target_link_libraries(launcher_index PRIVATE shell32 ole32 uuid)

add_executable(launcher
    src/main.cpp
    src/app_launcher.cpp
    src/app_icon.cpp
    src/desktop.cpp
    src/startup.cpp
)
target_include_directories(launcher PRIVATE include)
if(LAUNCHER_PACKAGE)
    target_compile_definitions(launcher PRIVATE LAUNCHER_PACKAGE)
endif()

set_target_properties(launcher PROPERTIES WIN32_EXECUTABLE "$<CONFIG:Release>")
if(MSVC)
    # Keep main() as the entry point for the Windows GUI build.
    target_link_options(launcher PRIVATE "$<$<CONFIG:Release>:/ENTRY:mainCRTStartup>")
endif()

target_link_libraries(launcher PRIVATE launcher_index launcher_search raylib shell32 ole32 uuid comctl32 windowscodecs advapi32)

enable_testing()
add_executable(search_tests tests/search_tests.cpp)
target_link_libraries(search_tests PRIVATE launcher_search)
add_test(NAME search_ranking COMMAND search_tests)
add_executable(history_tests tests/history_tests.cpp)
target_link_libraries(history_tests PRIVATE launcher_search)
add_test(NAME usage_history COMMAND history_tests)
add_executable(index_tests tests/index_tests.cpp)
target_link_libraries(index_tests PRIVATE launcher_index ole32 uuid)
add_test(NAME index_refresh COMMAND index_tests)

add_executable(launcher_bench EXCLUDE_FROM_ALL
    benchmarks/bench.cpp benchmarks/probe.cpp
    src/app_icon.cpp
)
target_include_directories(launcher_bench PRIVATE include)
target_link_libraries(launcher_bench PRIVATE launcher_index launcher_search raylib shell32 ole32 uuid windowscodecs psapi)

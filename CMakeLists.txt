cmake_minimum_required(VERSION 3.20)
project(
        BaertGame
        VERSION 0.1.0
        LANGUAGES CXX C
)

# we dont build app bundle but just binary
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_MACOSX_BUNDLE OFF)
endif ()


option(BAERTGAME_USE_MIMALLOC "Use mimalloc instead of malloc in operator new/delete" ON)

if(ANDROID OR EMSCRIPTEN)
    set(BAERTGAME_USE_MIMALLOC OFF CACHE BOOL "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON) # Lto in release
#android need .so
if(ANDROID)
    set(BUILD_SHARED_LIBS ON)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
else()
    set(BUILD_SHARED_LIBS OFF)
endif()

include(cmake/CPM.cmake)
include(CTest)

add_subdirectory(baertgame)
add_subdirectory(tests)
add_subdirectory(cooker)
add_subdirectory(game)
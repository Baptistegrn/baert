# no tests on nooblejeu platforms
if(ANDROID OR Emscripten OR iOS)
    return()
endif()

CPMAddPackage(
        NAME Catch2
        VERSION 3.16.1
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        OPTIONS
        "CATCH_BUILD_TESTING OFF"
)

add_executable(tests
        example_tests.cpp
)

target_link_libraries(tests
        PRIVATE
        BaertGame
        Catch2::Catch2WithMain
)

list(APPEND CMAKE_MODULE_PATH "${Catch2_SOURCE_DIR}/extras")
include(Catch)

catch_discover_tests(tests
        TEST_SPEC "~[benchmark]"
)

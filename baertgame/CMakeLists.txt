add_library(BaertGame STATIC
        dummy.cpp
        dummy.hpp
        mimalloc_new_delete.cpp
)

target_include_directories(BaertGame PUBLIC
        ${CMAKE_SOURCE_DIR}
)
if(BAERTGAME_USE_MIMALLOC AND WIN32)
    target_sources(BaertGame PRIVATE mimalloc_new_delete.cpp)
endif()

CPMAddPackage(
        NAME SDL3
        VERSION 3.4.22
        URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
        OPTIONS
            "SDL_STATIC ON"
            "SDL_SHARED OFF"
            "SDL_TESTS OFF"
)

CPMAddPackage(
        NAME Boost
        VERSION 1.92.0
        URL https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-cmake.tar.xz
        OPTIONS
            "BOOST_ENABLE_CMAKE ON"
            "BOOST_SKIP_INSTALL_RULES ON"
            "BOOST_INCLUDE_LIBRARIES asio;unordered;leaf;interprocess"
)

CPMAddPackage(
        NAME fmt
        VERSION 12.2.1
        URL https://github.com/fmtlib/fmt/releases/download/12.2.1/fmt-12.2.1.zip
)

CPMAddPackage(
        NAME quill
        VERSION 14.1.0
        URL https://github.com/odygrd/quill/releases/download/v14.1.0/quill-14.1.0.zip
)

target_link_libraries(BaertGame PUBLIC
        SDL3::SDL3
        Boost::unordered
        Boost::asio
        fmt::fmt
        quill::quill
)

if (BAERTGAME_USE_MIMALLOC)
    CPMAddPackage(
            NAME mimalloc
            VERSION 3.7.2
            URL https://github.com/microsoft/mimalloc/archive/refs/tags/v3.7.2.tar.gz
            OPTIONS
            "MI_OPT_SIMD ON"
            "MI_BUILD_SHARED OFF"
            "MI_BUILD_STATIC ON"
            "MI_BUILD_TESTS OFF"
    )
    target_link_libraries(BaertGame PUBLIC mimalloc-static)
    target_compile_definitions(BaertGame PUBLIC BAERTGAME_USE_MIMALLOC)
endif ()


add_library(BaertGame STATIC
        dummy.cpp
        dummy.hpp
        mimalloc_new_delete.cpp
        network/transport/i_transport.hpp
        network/transport/packet.hpp
        network/transport/asio_udp_transport.cpp
        network/transport/asio_udp_transport.hpp
        network/transport/address.hpp
        network/transport/fake_transport.cpp
        network/transport/fake_transport.hpp
)

target_include_directories(BaertGame PUBLIC
        ${CMAKE_SOURCE_DIR}
)

#auto static
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

CPMAddPackage(
        NAME             diligentcore
        GITHUB_REPOSITORY DiligentGraphics/DiligentCore
        GIT_TAG          API256021          # must be a tag or branch name for a shallow clone
        GIT_SHALLOW      TRUE            # --depth 1
        GIT_PROGRESS     TRUE            # optional, shows clone progress
)

target_include_directories(BaertGame PUBLIC
        ${diligentcore_SOURCE_DIR}
        ${diligenttools_SOURCE_DIR}
        ${diligentfx_SOURCE_DIR}
)

target_compile_definitions(BaertGame PUBLIC
        UNICODE
)

CPMAddPackage(
        NAME hlslpp
        VERSION 3.9
        URL https://github.com/redorav/hlslpp/archive/refs/tags/3.9.tar.gz
        DOWNLOAD_ONLY YES
)

if (hlslpp_ADDED AND NOT TARGET hlslpp::hlslpp)
    add_library(hlslpp INTERFACE)
    add_library(hlslpp::hlslpp ALIAS hlslpp)
    target_include_directories(hlslpp SYSTEM INTERFACE ${hlslpp_SOURCE_DIR}/include)
endif ()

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
        NAME SDL3_image
        VERSION 3.2.4
        URL https://github.com/libsdl-org/SDL_image/releases/download/release-3.2.4/SDL3_image-3.2.4.tar.gz
        OPTIONS
            "BUILD_SHARED_LIBS OFF"
            "SDLIMAGE_VENDORED ON"
            "SDLIMAGE_DEPS_SHARED OFF"
            "SDLIMAGE_INSTALL OFF"
            "SDLIMAGE_SAMPLES OFF"
            "SDLIMAGE_STRICT ON"
            "SDLIMAGE_AVIF OFF"
            "SDLIMAGE_TIF OFF"
            "SDLIMAGE_WEBP OFF"
            "SDLIMAGE_JXL OFF"
)
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
    target_link_libraries(SDL3_image-static PUBLIC
            "-framework ImageIO"
            "-framework MobileCoreServices"
    )
endif ()

CPMAddPackage(
        NAME SDL3_mixer
        VERSION 3.2.4
        URL https://github.com/libsdl-org/SDL_mixer/releases/download/release-3.2.4/SDL3_mixer-3.2.4.tar.gz
        OPTIONS
            "SDLMIXER_VENDORED OFF"
            "SDLMIXER_FLAC OFF"
            "SDLMIXER_OPUS OFF"
            "SDLMIXER_MOD OFF"
            "SDLMIXER_MIDI OFF"
            "SDLMIXER_GME OFF"
            "SDLMIXER_WAVPACK OFF"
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
        SDL3::SDL3-static
        SDL3_image::SDL3_image-static
        SDL3_mixer::SDL3_mixer-static
        Diligent-BuildSettings
        Diligent-Common
        Diligent-BasicPlatform
        Diligent-GraphicsTools
        Boost::unordered
        Boost::asio
        fmt::fmt
        quill::quill
        hlslpp::hlslpp
)

if (WIN32)
    target_link_libraries(BaertGame PUBLIC
            Diligent-GraphicsEngineD3D11-static
    )
endif ()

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
                "MI_BUILD_OBJECT OFF" # fixes ios error
    )
    target_link_libraries(BaertGame PUBLIC mimalloc-static)
    target_compile_definitions(BaertGame PUBLIC BAERTGAME_USE_MIMALLOC)
endif ()
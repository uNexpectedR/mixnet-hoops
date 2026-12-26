cmake_minimum_required(VERSION 3.14)
project(AroundTheWorldCoreModule LANGUAGES CXX)

if(DEFINED ENV{LOGOS_MODULE_BUILDER_ROOT})
    include($ENV{LOGOS_MODULE_BUILDER_ROOT}/cmake/LogosModule.cmake)
else()
    message(FATAL_ERROR "LogosModule.cmake not found. Set LOGOS_MODULE_BUILDER_ROOT.")
endif()

# rt/ is gamekit's real-time SDK, gk/ its SDK for checked games (the leaderboard, over Logos Delivery), both vendored by
# sdk/vendor.sh (keep them in sync; don't edit them here).
file(GLOB RT_SOURCES CONFIGURE_DEPENDS rt/*.cpp rt/*.h)
file(GLOB GK_SOURCES CONFIGURE_DEPENDS gk/*.cpp gk/*.h gk/*.hpp)
logos_module(
    NAME around_the_world_core
    SOURCES
        src/around_the_world_core_impl.h src/around_the_world_core_impl.cpp
        src/hoop.h src/hoop.cpp src/dunk.h src/dunk.cpp src/free.h src/free.cpp src/match.h src/match.cpp src/play.h src/play.cpp src/play_dunk.cpp src/play_free.cpp
        src/sound.h src/sound.cpp src/speaker.h src/speaker.cpp
        src/around.h src/flight.h src/flight.cpp src/ranked.h src/ranked.cpp src/ranked_play.h src/ranked_play.cpp
        src/drawn.h src/games.h src/games.cpp
        ${RT_SOURCES} ${GK_SOURCES}
    INCLUDE_DIRS src rt gk lib
    EXTERNAL_LIBS libp2p
)
find_path(SODIUM_INCLUDE_DIR sodium.h REQUIRED)
find_library(SODIUM_LIBRARY NAMES sodium libsodium REQUIRED)
target_include_directories(around_the_world_core_module_plugin PRIVATE ${SODIUM_INCLUDE_DIR})
target_link_libraries(around_the_world_core_module_plugin PRIVATE ${SODIUM_LIBRARY} tinycbor ${CMAKE_DL_LIBS})

# gk/ fetches public randomness for a ranked game's seed over HTTPS.
find_package(CURL REQUIRED)
target_link_libraries(around_the_world_core_module_plugin PRIVATE CURL::libcurl)

if(APPLE)      # the sound; on Linux PulseAudio or ALSA is loaded when it is there
    target_link_libraries(around_the_world_core_module_plugin PRIVATE "-framework AudioToolbox")
endif()

# Every machine has to work out the same flight for the same throw: no joining a multiplication and an addition into one step.
target_compile_options(around_the_world_core_module_plugin PRIVATE -ffp-contract=off)

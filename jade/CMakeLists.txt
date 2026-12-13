# Jade Empire (original Xbox), statically recompiled

cmake_minimum_required(VERSION 3.25)
project(jadeempire LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# the SDK: sdk/ here, two folders up inside the SDK's templates, a checkout beside this repository, else downloaded
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/sdk/cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/sdk)
elseif(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/../..)
elseif(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../XboxXBE-Recomp/cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/../XboxXBE-Recomp)
else()
    include(FetchContent)
    FetchContent_Declare(xbe_sdk GIT_REPOSITORY https://github.com/TGP482/XboxXBE-Recomp.git GIT_TAG main)
    FetchContent_MakeAvailable(xbe_sdk)
    set(SDK ${xbe_sdk_SOURCE_DIR})
endif()
# The playable files go to the folder above this project (the one holding jade, tools, analysis): JadeEmpire.exe, its
# DLLs and the compiler folder it rebuilds its game code with. Saves (hdd), settings, logs and caches are made beside
# the exe when it runs. The exe looks for the game in an "assets" folder beside or above itself: toolsuild.bat keeps
# a link there to this project's assets.
get_filename_component(JADE_PLAY_DIR ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
set(XBE_COMPILER_DIR ${JADE_PLAY_DIR}/compiler)
include(${SDK}/cmake/XbeRecomp.cmake)

file(GLOB XBE_HOST_SOURCES CONFIGURE_DEPENDS src/*/*.cpp)
list(FILTER XBE_HOST_SOURCES EXCLUDE REGEX "/src/game/")

# partitions as xbe_symbols wrote them into config/game.toml
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS config/game.toml)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/config/game.toml)
    file(STRINGS config/game.toml GAME_PARTITIONS REGEX "^partitions *=")
    string(REGEX MATCH "[0-9]+" GAME_PARTITIONS "${GAME_PARTITIONS}")
endif()
# no config yet: build.bat writes it with xbe_symbols, the change reconfigures
if(NOT GAME_PARTITIONS)
    set(GAME_PARTITIONS 8)
endif()

# target name = GAME_EXE in build.bat, xbe = GAME_XBE
add_xbe_image(JadeEmpire default.xbe game.toml ${GAME_PARTITIONS} game)
set_target_properties(JadeEmpire PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${JADE_PLAY_DIR})
if(TARGET JadeEmpire_code)  # Windows; on Linux the executable builds its code itself on its first start
    set_target_properties(JadeEmpire_code PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${JADE_PLAY_DIR})
endif()

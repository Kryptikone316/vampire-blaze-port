cmake_minimum_required(VERSION 3.10)
project(vampireblaze C CXX)

# Same shape as the Hydra Castle Labyrinth port: SF3500=ON builds for the
# handheld (no SDL); otherwise a PC build with no window.
option(SF3500 "Build for the Datafrog SF3500 handheld" OFF)
# A release leaves out the development aids (see src/debug.h): stage chooser, weapon row, debug dump.
option(VB_RELEASE "Leave out the development aids" OFF)
if(VB_RELEASE)
	add_definitions(-DVB_RELEASE)
endif()

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()
# -O2 on purpose and stated here: never rely on the build type alone. NDEBUG
# matters: without it assert() puts the builder's source paths in the program.
set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
add_compile_options(-std=gnu99 -fno-strict-aliasing -Wall -Wno-unused-function -Wno-misleading-indentation)

set(COMMON src/phl_time.c src/gfx.c src/data.c src/zg.c src/vm.c src/engine.c src/collision.c src/message.c src/save.c
    src/particle.c src/trig.c src/level.c src/vmx.c src/draw.c src/patch.c src/lang.c src/langpic.c src/langsheets.c src/tutorial_text.c)
if(SF3500)
	add_definitions(-D_SF3500)
	set(PLATFORM src/sf3500/system.c src/sf3500/graphics.c src/sf3500/input.c
	    src/sf3500/audio.c src/sf3500/hwaudio.c src/sf3500/hwdisp.c src/sf3500/joykey.c)
else()
	set(PLATFORM src/host/platform.c)
endif()

add_executable(vampireblaze src/main.c src/sound.c src/options.c src/exitmenu.c ${COMMON} ${PLATFORM})
target_include_directories(vampireblaze PRIVATE src)
target_link_libraries(vampireblaze pthread dl m)

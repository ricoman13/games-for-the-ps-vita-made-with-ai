cmake_minimum_required(VERSION 3.0)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()

project(DinoScape C CXX)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "DinoScape")
set(VITA_TITLEID  "DINO00001")
set(VITA_VERSION  "01.00")

set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS}   -O2 -Wall -Wno-incompatible-pointer-types")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -Wall -Wno-incompatible-pointer-types -std=c++11")

include_directories(
  include
  ${VITASDK}/arm-vita-eabi/include
)

file(GLOB SOURCES "src/*.c" "src/*.cpp")

add_executable(${PROJECT_NAME}.elf ${SOURCES})

target_link_libraries(${PROJECT_NAME}.elf
  vitaGL
  vitashark
  SceShaccCg_stub
  stdc++
  mathneon
  vorbisfile
  vorbis
  ogg
  SceDisplay_stub
  SceGxm_stub
  SceSysmodule_stub
  SceCtrl_stub
  SceTouch_stub
  SceAudio_stub
  SceFiber_stub
  SceKernelDmacMgr_stub
  SceAppMgr_stub
  SceCommonDialog_stub
  SceGxm_stub
  m
  c
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME}.elf UNSAFE STRIPPED REL_OPTIMIZE)

vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
  VERSION ${VITA_VERSION}
  NAME    ${VITA_APP_NAME}
  FILE    assets/models/raptor.obj    assets/models/raptor.obj
  FILE    assets/models/trex.obj      assets/models/trex.obj
  FILE    assets/models/triceratops.obj assets/models/triceratops.obj
  FILE    assets/models/pistol.obj    assets/models/pistol.obj
  FILE    assets/models/rifle.obj     assets/models/rifle.obj
  FILE    assets/models/shotgun.obj   assets/models/shotgun.obj
  FILE    assets/models/tree.obj      assets/models/tree.obj
  FILE    assets/models/rock.obj      assets/models/rock.obj
  FILE    assets/textures/ground.raw  assets/textures/ground.raw
  FILE    assets/textures/dino.raw    assets/textures/dino.raw
  FILE    assets/textures/weapon.raw  assets/textures/weapon.raw
  FILE    assets/textures/hud.raw     assets/textures/hud.raw
)

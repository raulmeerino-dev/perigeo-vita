cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "Define la variable de entorno VITASDK")
  endif()
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "")
endif()
project(perigeo C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Space Emperor")
set(VITA_TITLEID "PRGO00001")
set(VITA_VERSION "00.01")

add_executable(perigeo src/main.c)
target_compile_options(perigeo PRIVATE -O2 -Wall -Wextra)
target_link_libraries(perigeo vita2d m
  SceGxm_stub SceDisplay_stub SceCtrl_stub SceSysmodule_stub SceAppMgr_stub
  SceCommonDialog_stub SceLibKernel_stub SceKernelModulemgr_stub)
vita_create_self(eboot.bin perigeo)
vita_create_vpk(perigeo.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME})

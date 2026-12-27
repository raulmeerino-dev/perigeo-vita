cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "Define la variable de entorno VITASDK")
  endif()
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "")
endif()
project(perigeo C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "SPACE EMPEROR")
set(VITA_TITLEID "PRGO00001")
set(VITA_VERSION "00.10")

file(GLOB FUENTES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.c)
file(GLOB DATOS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/*)
file(GLOB GLB CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/modelos/*.glb)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(PAK ${CMAKE_BINARY_DIR}/modelos.pak)
add_custom_command(OUTPUT ${PAK}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/convertir_modelos.py ${PAK}
  DEPENDS ${CMAKE_SOURCE_DIR}/tools/convertir_modelos.py ${CMAKE_SOURCE_DIR}/assets/lista.csv ${GLB}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_custom_target(modelos DEPENDS ${PAK})
# host/provisional.c: pantallas vacías (símbolos débiles) mientras falte algún módulo.
set(EXTRA "" CACHE STRING "Fuentes añadidas, para pantallas de prueba")
add_executable(perigeo ${FUENTES} host/provisional.c ${EXTRA})
add_dependencies(perigeo modelos)
target_include_directories(perigeo PRIVATE src third_party)
target_compile_options(perigeo PRIVATE -O2 -Wall -Wextra -Wno-misleading-indentation)
# Hueco para los datos SCE al final del código; sin él, según el tamaño, vita-elf-create falla.
target_link_options(perigeo PRIVATE -Wl,--defsym=__sce_headroom=0x10000)
target_link_libraries(perigeo vita2d m
  SceGxm_stub SceDisplay_stub SceCtrl_stub SceSysmodule_stub SceAppMgr_stub
  SceCommonDialog_stub SceLibKernel_stub SceKernelModulemgr_stub
  SceAudio_stub SceTouch_stub ScePower_stub SceProcessmgr_stub SceIofilemgr_stub SceKernelThreadMgr_stub)
vita_create_self(eboot.bin perigeo)
set(PAQUETE FILE ${PAK} data/modelos.pak)
foreach(D ${DATOS})
  get_filename_component(N ${D} NAME)
  list(APPEND PAQUETE FILE ${D} data/${N})
endforeach()
foreach(D icon0.png pic0.png livearea/contents/bg.png livearea/contents/startup.png livearea/contents/template.xml)
  list(APPEND PAQUETE FILE ${CMAKE_SOURCE_DIR}/sce_sys/${D} sce_sys/${D})
endforeach()
vita_create_vpk(space_emperor.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME} ${PAQUETE})

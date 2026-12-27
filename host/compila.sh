#!/bin/sh
# Uso: host/compila.sh salida host/mi_prueba.c   (compila el juego entero con la plataforma de pruebas)
set -e
cd "$(dirname "$0")/.."; mkdir -p build/data
[ -f build/data/modelos.pak ] || python3 tools/convertir_modelos.py build/data/modelos.pak
# SIN=vuelo deja fuera src/vuelo.c; prueba_hangar.c trae su propio lanzamiento simulado
case "$2" in *prueba_hangar.c) SIN=${SIN:-vuelo};; esac
F=$(ls src/*.c | grep -vE "/(plat_vita|${SIN:-nada})\.c$")
gcc -O2 -g -Wall -Wextra -Wno-misleading-indentation -Ithird_party -Isrc $SAN -o "$1" "$2" host/plat_host.c host/provisional.c $F -lm

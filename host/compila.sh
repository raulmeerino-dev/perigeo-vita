#!/bin/sh
# Uso: host/compila.sh salida host/mi_prueba.c   (compila el juego entero con la plataforma de pruebas)
set -e
cd "$(dirname "$0")/.."; mkdir -p build/data
[ -f build/data/modelos.pak ] || python3 tools/convertir_modelos.py build/data/modelos.pak
F=$(ls src/*.c | grep -v plat_vita)
case "$2" in *prueba_hangar.c) DOBLE="-Wl,--wrap=lanzar";; *) DOBLE="";; esac
gcc -O2 -g -Wall -Wextra -Wno-misleading-indentation -Ithird_party -Isrc $SAN $DOBLE -o "$1" "$2" host/plat_host.c $F -lm

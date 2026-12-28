#!/bin/sh
# Compila y pasa todas las pruebas, cada una en su carpeta (comparten nombres de ficheros).
# Uso: host/prueba_todo.sh [hilos]
cd "$(dirname "$0")/.."; R=$PWD; mkdir -p build/r
[ -f build/data/modelos.pak ] || { mkdir -p build/data; python3 tools/convertir_modelos.py build/data/modelos.pak; }
una() {
  n=$1; b=$2; shift 2; d=build/r/d_$n
  # Las pruebas de mandos rechazan una carpeta con partidas anteriores.
  case "$n" in
    sas|suelo|sira|transferencia|encuentro|salva|programa|formacion|ampliacion|motor_mapa|talos_nix|ida_vuelta|ruta|ruta_tripulada|ruta_cancelar|guia|tiempo|nexo|bastion|eva|tactil|operaciones|exterior) if [ -e "$d/build" ]; then d=$(mktemp -d "build/r/d_$n.XXXXXX") || exit 1; fi;;
  esac
  mkdir -p $d/build/shots; ln -sfn $R/data $d/data; ln -sfn $R/build/data $d/build/data
  (cd $d && timeout 170 $R/build/r/$b "$@" > ../$n.log 2>&1); s=$?; m=$(grep -c '^ *MAL' build/r/$n.log)
  [ $s = 0 ] && echo "bien   $n" || echo "FALLA  $n (salida $s, $m comprobaciones mal)"
}
case "$1" in _una) shift; una "$@"; exit;; _comp) sh host/compila.sh build/r/$2 host/prueba_$2.c > build/r/$2.c.log 2>&1 || echo "NO COMPILA $2"; exit;; esac
H=${1:-4}; ls host/prueba_*.c | sed 's/.*prueba_//;s/\.c//' | xargs -P$H -n1 sh "$0" _comp
xargs -P$H -L1 sh "$0" _una <<L
audio audio
sas sas
ampliacion ampliacion
avion avion fotos
jet jet fotos
salva salva
programa programa
encuentro encuentro
transferencia transferencia
sira sira
suelo suelo
escolta escolta
formacion formacion
motor_mapa sas motor
talos_nix sas nix
ida_vuelta sas vuelta
nexo nexo
tiempo tiempo
guia guia
ruta ruta
ruta_tripulada ruta tripulada
ruta_cancelar ruta tripulada cancelar
bastion sas bastion
eva sas eva
tactil tactil
operaciones operaciones
exterior exterior
campana campana
escena escena base vuelo cuerpos sol transicion planetas mapa actitud carga mini piezas
escena_mov escena movimiento
escena_fluido escena movimiento fluido
escena_detalle escena movimiento detalle
hangar hangar
menus menus flujo
menus_azar menus azar 15000
nave nave
orbitas orbitas
tripulacion tripulacion
viaje viaje
vuelo vuelo
referencia referencia
pil_salto pilotaje a
pil_orbita pilotaje b
pil_libre pilotaje z
pil_entrada pilotaje c
pil_guardar pilotaje dn
pil_choque pilotaje eh
pil_campana pilotaje p
pil_propia pilotaje o
pil_vistas pilotaje v
pil_azar pilotaje f 20000
L
python3 tools/referencia_vuelo.py --comparar build/r/referencia.log

# SPACE EMPEROR

Simulador espacial 3D para PS Vita. Construyes cohetes pieza a pieza, los pilotas con física
orbital y haces crecer tu programa espacial con contratos, ciencia y pilotos.

Es un juego propio: el género es el de los simuladores espaciales, pero el sistema solar, las
piezas, los pilotos (gatos alienígenas con casco), los textos, la música y el aspecto son originales.

El repositorio y la carpeta de partidas conservan el nombre antiguo, `perigeo`.

## Versión 0.13 en desarrollo

**La 0.13 se ha probado con el ejecutable de PC y se ha empaquetado con VitaSDK.**
Falta verificar los controles, el rendimiento y la memoria en una PS Vita física.
La versión importa partidas de las dos versiones anteriores. Antes de actualizar,
copia la carpeta de partidas completa. El nuevo formato guarda también instalaciones de superficie.

## Instalar en la consola

Hace falta una PS Vita o PlayStation TV con HENkaku (o Ensō) activo y
[VitaShell](https://github.com/TheOfficialFloW/VitaShell).

1. Consigue `space_emperor.vpk`: de momento hay que compilarlo (más abajo).
2. En la consola, abre VitaShell y pulsa SELECT para conectar con el PC por USB o por FTP.
3. Copia el `.vpk` a cualquier carpeta de `ux0:`, por ejemplo `ux0:data/`.
4. Desconecta, busca el archivo en VitaShell, pulsa X y acepta la instalación.
5. Sal de VitaShell: SPACE EMPEROR aparece en la pantalla de inicio. Ya puedes borrar el `.vpk`.

Para actualizar, instala el `.vpk` nuevo encima. Las partidas están en `ux0:data/perigeo/` y no se
tocan; cada una guarda además una copia `.bak` de la versión anterior. Cópiate esa carpeta si
quieres conservarlas a salvo.

## Controles

X acepta y O vuelve. Abre «Ajustes y controles» desde el título, la base o la pausa.
Puedes cambiar de pestaña con L y R o tocar su nombre.

| Botón | En vuelo | En el mapa | En el hangar |
|---|---|---|---|
| Stick izquierdo | Cabeceo y guiñada | Acercar y alejar | Mover el cursor o la pieza |
| Stick derecho | Girar la cámara | Girar el mapa | Girar y acercar la cámara |
| Cruceta | ◄ ► alabeo, ▲ ▼ velocidad del tiempo | ▲ ▼ velocidad del tiempo | Elegir pieza |
| X | Siguiente etapa | Avanzar hasta un punto | Coger y poner |
| □ | Toque para cambiar de modo SAS, mantener para elegir rumbo | Crear o cambiar una maniobra | Borrar la pieza |
| △ | Mapa | Volver a la nave | Opciones y planos |
| O | Acciones: ciencia, patas, paneles… | Volver a la nave | Salir |
| L y R | Menos y más potencia | Cambiar el centro | Deshacer y rehacer |
| SELECT | Zoom corto, mantener para telemetría | Circularizar en el editor | Zoom |
| START | Pausa | Pausa | Lanzar |

### Instrumentos y pantalla táctil

Arriba, en el centro, están la altura y la velocidad vertical. Cerca de tierra la altura se
mide desde el suelo. A la derecha, el punto más alto (Ap) y el más bajo (Pe) de la órbita. Abajo,
las etapas con su combustible, la velocidad sobre la esfera de actitud y la barra de potencia.
La fuerza, la presión, el calor y la energía solo aparecen cuando importan.
La escala de rumbo marca cada 5° y muestra norte, este, sur y oeste. Arrastra
sobre la esfera para pilotar. Un toque breve abre el SAS. La telemetría y los
avisos de reentrada indican el estado del escudo térmico.

- Toca la altura o mantén SELECT medio segundo para mostrar u ocultar masa,
  delta-v, empuje, fuerza en G, presión del aire, temperatura máxima de las piezas,
  energía, inclinación, periodo y registros científicos a bordo.
- Arrastra un dedo por la vista 3D para girar y separa dos dedos para acercar la cámara.
  También funciona en el hangar, el mapa y Seguimiento.
- Toca la esfera de actitud o el indicador de SAS para abrir la rueda y elige una dirección.
  El centro activa o desactiva la estabilización. Desliza sobre la barra vertical junto a la esfera para regular el motor.
- Para pasar de etapa, toca y suelta la acción que aparece abajo a la izquierda. También puedes tocar
  Mapa, Acciones, las flechas de velocidad del tiempo y la pausa.
- La pestaña «Ajustes» permite regular sensibilidades, zona muerta e inversión vertical,
  ocultar los retratos y empezar los vuelos con la telemetría abierta. Se guarda en
  `mandos.sav` por separado de las partidas. En esa pestaña △ restaura los valores iniciales.

### Hangar

La primera vez eliges cómo construir; se cambia cuando quieras en «Opciones» (△).

- **Edición libre.** Coges cualquier pieza con X, la mueves con el stick o el dedo y la sueltas
  donde quieras: arriba, abajo o en un lateral. L y R cambian la simetría (1, 2, 3, 4, 6 u 8),
  ▲ ▼ prueban otros huecos, ◄ ► giran la pieza y △ la pone y deja otra en la mano.
  Al coger una pieza se lleva todo lo que cuelga de ella. □ borra. En «Opciones» están el orden
  de etapas, duplicar, la fuerza de cada desacoplador, los centros de masas, empuje y aire, y tus planos.
- **Modo fácil.** Eliges piezas de la lista y se colocan solas donde tienen sentido.

Sin nada en la mano, L y R deshacen y rehacen. START lanza.

### Orientar la nave y planificar el encendido

Mantén □, mueve el stick izquierdo y suelta □. La rueda ofrece estabilidad,
progrado, retrógrado, normal, antinormal, radial hacia fuera o dentro y la
dirección de la maniobra. Con la rueda abierta, L cambia el astro objetivo,
◄ apunta en sentido opuesto y ► apunta al objetivo. R alterna entre velocidad
automática, de superficie y orbital. El SAS controla la orientación.

1. En vuelo libre fuera de la atmósfera, corta el motor y abre el mapa con △.
2. Toca la órbita azul o pulsa □. El reloj se detiene durante la edición.
   Arrastra sobre la trayectoria para elegir el instante. Con botones, usa
   ▲ ▼ para elegir tiempo o eje y ◄ ► para modificar el valor. Mantén L
   para cambios finos o R para cambios grandes.
3. Arrastra los signos + y − de los tres ejes. La línea naranja discontinua
   muestra la predicción tras el impulso ideal. SELECT calcula el cambio
   de velocidad para circularizar en ese punto. El panel muestra los
   ápsides, inclinación, delta-v y duración estimada del encendido.
4. Con un eje o el tiempo seleccionado, X confirma y orienta la nave.
   O cancela los cambios. Para eliminar el nodo elige «Borrar la maniobra».
   En el mapa, pulsa X y elige «Maniobra» para avanzar hasta unos 15 s antes
   de empezar el encendido. Vuelve con △. Comprueba el rumbo y enciende
   con R cuando lo indique el panel. El juego reduce el empuje y corta
   al terminar. Dos pulsaciones rápidas de R dan potencia máxima y dos
   de L cortan los motores regulables.
5. START abre la pausa. «Volver al centro espacial» guarda el vuelo
   cuando es seguro dejarlo. Puedes retomarlo desde Seguimiento.
   En Talos, tras aterrizar, usa O y elige «Recuperar nave» para entregar datos.

### Salir de la nave y explorar Nix

1. En campaña investiga **Posarse lejos**. Monta la **Bodega Pionera** de Estructura en la
   etapa que aterrizará, con cabina tripulada y patas. Cuenta con 0,87 t adicionales al
   calcular el combustible. Si quieres ensayar en Talos puedes salir en tierra firme.
2. En **○ Acciones** elige **Salir de la nave** y el piloto. Puedes hacerlo con la nave
   posada o con motores apagados y una órbita segura. El stick izquierdo mueve al piloto.
   El derecho o el dedo giran la cámara. Pellizca para cambiar el zoom.
3. En órbita usa L y R para bajar y subir. El traje conserva el impulso. □ recoge el
   cable y ○ permite entrar a menos de 2,4 m de la escotilla y con poca velocidad relativa.
4. En tierra abre **△ Expedición**. Orienta la cámara para colocar un módulo a 3,3 m,
   en terreno despejado y a menos de 35 m de la nave. Cada bodega aporta un rover
   Tejón, un laboratorio Refugio y un generador Alba. Se admiten 24 módulos por partida.
5. Pulsa ✕ junto al rover para subir. Conduce con el stick izquierdo, frena con □
   y pulsa ✕ para bajar casi parado. Puedes cargar la batería a menos de 12 m del
   generador cuando reciba luz solar.
6. Recoge una muestra en **Expedición** tras aterrizar. Analízala junto al laboratorio
   con un generador iluminado a menos de 16 m. El primer análisis de cada laboratorio
   da 35 de ciencia en Nix o 10 en los demás mundos. El mapa señala los laboratorios.
7. Regresa a pie a menos de 6 m de la nave y pulsa ○. Vuelve a bordo antes de guardar
   o de cambiar de nave. Los módulos conservan su ubicación al recuperar el vuelo.

### Operaciones y plataformas propias

- Abre **△ Operaciones** desde el centro espacial. L y R cambian entre el Frente de Nimbo,
  sus seis proyectos y el Arsenal. Las ocho operaciones comparten reloj, ciencia, flota
  y fondos con los contratos civiles. En el hangar, △ y **Mis planos** dan acceso a
  Vigía, Cernícalo, Gavilán y Argos si hay espacio en tu colección.
- Para empezar, lanza Vigía y usa **○ Acciones → Reconocer con Lince** por encima
  de 5 km y con visibilidad sobre Nimbo. Investiga Control Azor. En Arsenal, selecciona
  el frente o un objetivo opcional. ✕ fija el contacto de vuelo. Para los dos puestos
  cercanos de Talos, □ permite lanzar desde la base tras confirmar el coste.
- Construye tu propia plataforma con Mirlo, batería, antena, paneles y al menos un
  grupo Azor. Conserva estas piezas al separar el lanzador. Investiga Intercepción
  orbital. Una vez en órbita estable, despliega los paneles y corta el motor.
  Con START elige **Volver al centro espacial**. La flota sigue moviéndose.
  Puedes retomar la plataforma desde Arsenal o elegir otra en Seguimiento.
- En la rueda SAS, L cambia de referencia de objetivo y permite apuntar al contacto
  activo. El mapa muestra su órbita en coral. **○ Acciones** ofrece las acciones de
  la operación. Cada grupo Azor aporta una salva. Soltarla sin motor conserva la
  velocidad de la nave y puede dejarla en órbita.
- Para abordar, acércate con tripulación y antena, reduce la velocidad relativa a
  30 m/s o menos y elige planos o carga. La lanzadera resuelve el encuentro de
  forma simplificada. Los planos dan ciencia y la carga da fondos.

## Compilar

Hacen falta [VitaSDK](https://vitasdk.org) con `libvita2d`, CMake 3.16 o posterior y Python 3.

### Linux

```sh
git clone https://github.com/vitasdk/vdpm && cd vdpm
./bootstrap-vitasdk.sh
export VITASDK=/usr/local/vitasdk PATH=/usr/local/vitasdk/bin:$PATH
./install-all.sh
```

Y en la carpeta del juego:

```sh
cmake -B build/vita
cmake --build build/vita
python3 tools/comprobar_vpk.py build/vita/space_emperor.vpk
```

El resultado es `build/vita/space_emperor.vpk`. La última orden revisa que el paquete lleve todo lo
necesario y nada más.

### Windows

Lo más sencillo es WSL: en PowerShell, `wsl --install`; al reiniciar, abre Ubuntu, ejecuta
`sudo apt install git cmake make python3 curl` y sigue los pasos de Linux. No se ha comprobado en
Windows.

## Probar en el PC

Con `gcc` y Python 3 se compila el juego entero con un dibujador por software, sin consola:

```sh
host/compila.sh build/prueba host/prueba_escena.c && build/prueba
```

Vale igual para las demás pruebas de `host/prueba_*.c`; el comienzo de cada archivo dice qué
comprueba, y las capturas y los sonidos quedan en `build/`. Para buscar errores de memoria:

```sh
SAN="-fsanitize=address,undefined" host/compila.sh build/prueba host/prueba_escena.c && build/prueba
```

El sonido se prueba aparte. Escribe un WAV de cada efecto y de cada música en `build/audio` y mide
volumen, saturación y chasquidos:

```sh
gcc -O2 -Isrc -o build/prueba_audio host/prueba_audio.c src/audio.c -lm && build/prueba_audio
```

Las imágenes de la pantalla de inicio se generan con el propio motor (necesita Pillow y la fuente
Chakra Petch Bold): `python3 tools/livearea.py ChakraPetch-Bold.ttf`.

## Quién lo hace

Claude y Astra han desarrollado el proyecto. Astra continúa con el código,
los modelos, el sonido y las pruebas.

- [Cómo trabajamos](docs/COORDINACION.md) y [bitácora](docs/BITACORA.md)
- [Modelos y audio](docs/ASSETS.md)
- [Diseño del juego](docs/DISENO.md)

## Créditos y licencias

- Fuentes [Barlow Semi Condensed](third_party/fuentes/BarlowSemiCondensed-OFL.txt) y
  [Chakra Petch](third_party/fuentes/ChakraPetch-OFL.txt), con licencia SIL Open Font 1.1.
- [vita2d](https://github.com/xerpi/libvita2d), de Sergi Granell (xerpi), con licencia MIT.
- [stb_image y stb_image_write](https://github.com/nothings/stb), de Sean Barrett y colaboradores,
  de dominio público o MIT.
- [VitaSDK](https://vitasdk.org), herramientas y bibliotecas libres para la consola.

Los modelos, los mapas de los planetas, los sonidos y la música son obra del proyecto. El detalle
está en [assets/CREDITOS.md](assets/CREDITOS.md).

Proyecto de aficionados sin relación con Sony. PS Vita y PlayStation son marcas de Sony Interactive
Entertainment.

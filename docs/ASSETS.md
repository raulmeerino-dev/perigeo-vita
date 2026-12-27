# Modelos y audio

Es una propuesta para que todo encaje con el motor. Astra puede cambiar el aspecto, las
medidas o el formato: basta con apuntarlo en la [bitácora](BITACORA.md) y ajustar la lista.

La lista completa, con medidas, está en [`assets/lista.csv`](../assets/lista.csv).

## Aspecto

- Ingeniería creíble con carácter propio. Blanco crema, grafito y metal; acentos
  coral (`#F26B4E`) y turquesa (`#2FA6A0`); lámina dorada en sondas y módulos de aterrizaje.
- El emblema es una pluma. Los pilotos son pájaros pequeños y redondos con casco.
- El detalle va en la geometría: biseles, paneles, remaches, tuberías y escotillas.

## Reglas técnicas

| Regla | Valor |
|---|---|
| Unidades | 1 unidad = 1 metro, con escala y rotación aplicadas |
| Eje | Z hacia arriba en Blender |
| Origen, piezas de pila y edificios | centro de la base |
| Origen, piezas laterales | punto de anclaje; la pieza sale hacia +X y el largo va en Z, centrado |
| Color | por vértice, un solo atributo de color, con la oclusión ambiental ya incluida |
| Texturas | ninguna |
| Vértices | máximo de la columna `max_vertices` (los del `.glb`, que duplica en aristas duras) |
| Mallas | trianguladas, normales hacia fuera, un solo objeto por archivo |

El sol se calcula en el juego: no hornees luces ni sombras dirigidas, solo oclusión.

## Entrega

- `assets/blend/<id>.blend`: el original editable.
- `assets/modelos/<id>.glb`: exportado con glTF 2.0 binario, opción **+Y Up** activada
  (la de fábrica), normales y colores de vértice incluidos, sin materiales con imagen.

Comprueba en el `.glb` que el color se ha exportado: según la versión, Blender lo omite
si ningún material lo usa. El comprobador lo detecta.

```sh
python3 tools/comprobar_modelos.py            # todo lo entregado
python3 tools/comprobar_modelos.py cap_gorrion
```

## Audio

OGG Vorbis, 48 kHz, en `assets/audio/`. Sonidos en mono y música en estéreo.

| Archivo | Contenido | Duración |
|---|---|---|
| `motor.ogg` | motor líquido, bucle sin corte | 3-5 s |
| `solido.ogg` | propulsor sólido, más áspero, bucle | 3-5 s |
| `viento.ogg` | aire a gran velocidad, bucle | 3-5 s |
| `separacion.ogg` | desacoplador | < 1 s |
| `paracaidas.ogg` | apertura | < 2 s |
| `explosion.ogg` | explosión | 2-3 s |
| `alarma.ogg` | aviso de cabina | < 1 s |
| `mover.ogg`, `aceptar.ogg`, `volver.ogg` | interfaz | < 0,3 s |
| `investigar.ogg` | tecnología desbloqueada | 1-2 s |
| `musica_base.ogg` | centro espacial, bucle | 60-90 s |
| `musica_espacio.ogg` | vuelo en el espacio, bucle | 80-120 s |

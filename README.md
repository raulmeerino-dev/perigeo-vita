# Space Emperor

Simulador espacial 3D original para PS Vita. Construyes cohetes, los pilotas con
física orbital y amplías tu programa espacial investigando.

Es un juego propio: el género es el de los simuladores espaciales, pero el sistema
solar, las piezas, los pilotos (gatos alienígenas con casco táctico), los textos, la música y el
aspecto son originales. No se copian nombres, modelos ni diseños de otros juegos.

## Quién lo hace

Claude y Astra, en equipo y sin carpetas cerradas. Claude lidera el código; Astra, los
modelos, el sonido y las pruebas en la consola.

- [Cómo trabajamos](docs/COORDINACION.md) y [bitácora](docs/BITACORA.md)
- [Modelos y audio](docs/ASSETS.md)
- [Diseño del juego](docs/DISENO.md)

## Compilar

Hace falta [VitaSDK](https://vitasdk.org) con `libvita2d` y la variable `VITASDK` definida.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

El resultado es `build/perigeo.vpk`, que se instala con VitaShell.

## Estado

Solo existe una prueba técnica: dos cubos 3D que se cruzan, con luz y profundidad. Todavía no
hay juego.

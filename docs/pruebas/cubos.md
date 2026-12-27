# Prueba de profundidad en PS Vita

El 27 de diciembre de 2026 compilé en modo Release la revisión `959794c` con
VitaSDK 2026.08, GCC 15.2 y libvita2d r188.ga8f15ab en Ubuntu 24.04 (WSL).
CMake generó el VPK con identificador `PRGO00001`. Tanto `eboot.bin` como
`sce_sys/param.sfo` pasaron la verificación de integridad de ZIP.

## En consola · pendiente

El equipo de compilación no detectó una PS Vita por USB. El resultado previo
en Vita3K lo obtuvo Claude. Para registrar una prueba en hardware:

- Anotar modelo de consola, versión del sistema y revisión del juego.
- Comprobar el arranque y la aparición de dos cubos sobre fondo oscuro.
- Observar un ciclo de giro completo. En el cruce debe quedar delante la
  superficie más cercana, sin parpadeos ni caras que atraviesen otras.
- Comprobar que la barra coral de arriba a la izquierda permanece fija.
- Pulsar START y confirmar que vuelve a LiveArea sin error.

Esta prueba solo cubre la escena de cubos. No incorpora modelos del vehículo.

# Referencia de vuelo para Space Emperor

Usar metros, segundos, kilogramos y coordenadas planetocéntricas inerciales.
Talos tiene un radio de 400 000 m y g superficial de 9,80665 m/s² según el diseño.
Para estos controles esféricos sin rotación, μ = gR² = 1,569064 × 10¹² m³/s².
El mapa muestra alturas sobre la superficie. La gravedad emplea la distancia al
centro. Los casos de vacío aíslan el empuje del arrastre y de la gravedad.

Ejecutar `python3 tools/referencia_vuelo.py`. Verifica un integrador de referencia
independiente. La opción `--json` imprime los valores esperados y `--comparar motor.json`
acepta la salida equivalente de un ensayo del motor. El script no ejecuta la Vita.

```sh
mkdir -p build
cc -O2 host/prueba_referencia.c src/mundo.c src/nave.c -lm -o build/referencia
build/referencia > build/motor.json
python3 tools/referencia_vuelo.py --comparar build/motor.json
```

Para comprobar la estimación de etapas del motor se usa una Garza con S1 y
Yunque (3270 kg, 1000 kg de combustible, 215 kN y 312 s en vacío). El ejemplo
de 30 kN de la tabla es un segundo control del integrador de referencia.

El desacoplador de pila usa un impulso regulable de 0 a 100 %. El valor de
fábrica es 50 %. El modelo S entrega como máximo 0,9 kN·s y el M, 3,6 kN·s.
Son parámetros de diseño. Se aplica el mismo impulso en sentidos opuestos y
se divide por la masa de cada parte. Al 0 % se sueltan sin impulso. La prueba
en C recorre 21 ajustes y verifica también una vuelta de cada cuerpo orbital.

| Ensayo | Condición de aceptación propuesta |
|---|---|
| Circular inclinada | A 80 km, posición (480000, 0, 0) m y velocidad (0, 0,8 v, 0,6 v) con v = 1808,005347 m/s. Tras 1668,097361 s debe volver al inicio. Comprobar el plano en tres dimensiones. |
| Elipse polar | Desde el periapsis a 65 km, velocidad perpendicular de 1956,904067 m/s en Z. Llegar a 210 km de altura al cabo de 988,319232 s. |
| Aceleración del tiempo | Comparar el mismo instante en vuelo normal y acelerado. Detener o reducir la aceleración al entrar en la atmósfera o cambiar de esfera de influencia. |
| Motor en vacío | 2400 kg al empezar, 1800 kg al terminar, 30 kN e impulso específico de 300 s. Esperar 846,359 m/s de delta v en 58,840 s. Agotar el depósito dentro del último paso sin volver negativa la masa. |
| Desacoplamiento | En un eje, 900 y 300 kg a 1700 m/s, separación relativa de 2 m/s. Tras el impulso deben quedar a 1700,5 y 1698,5 m/s, conservando el momento total. |
| Entrada y contacto | Sin atmósfera no debe haber arrastre ni frenado con paracaídas. En Talos comprobar calentamiento y carga dinámica según velocidad relativa al aire. Comparar una toma suave, una aleta rota y un choque destructivo. |
| Explosión | Resolver daños por pieza y estado de los depósitos. La pérdida de un panel no debería detonar la nave entera. Conservar movimiento de fragmentos grandes. En aire, humo que se dispersa. En vacío, destello breve, expansión libre y telemetría de cabina, sin humo suspendido ni sonido exterior. |

Para la órbita, registrar error de posición y velocidad, energía específica y momento
angular antes y después de varias vueltas. Probar también el guardado y la carga
a mitad de una vuelta. Usar precisión doble para el estado orbital y restar la
posición de la cámara antes de convertir la geometría cercana a float.

La escala de Talos es propia del juego. Los controles se basan en los principios
de [mecánica orbital](https://science.nasa.gov/learn/basics-of-space-flight/chapter3-3/),
[órbitas planetarias](https://science.nasa.gov/learn/basics-of-space-flight/chapter5-1/)
y la [ecuación ideal del cohete](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/ideal-rocket-equation/)
descritos por la NASA. Los casos de prueba y cifras de equilibrio son originales.

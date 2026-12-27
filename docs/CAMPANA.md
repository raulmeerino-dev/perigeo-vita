# Talos bajo vigilancia

Propuesta de campaña para contrastar con [el diseño base](DISENO.md). Los nombres
de facciones y las cifras de equilibrio son provisionales. Este documento describe
la experiencia buscada. Las funciones todavía requieren integración en el juego.

## Un mundo con dos programas espaciales

Los pilotos de la Liga del Viento y del Pacto del Eclipse son felinos alienígenas.
Comparten Talos y compiten por llegar a Nix. Mientras la Liga prepara su primer
vuelo, el Pacto ya anuncia una sonda polar. El jugador puede seguir su propio
calendario. Perder una primicia cambia las noticias, los encargos y el presupuesto,
pero la partida continúa.

El centro espacial ofrece el hangar, el archivo científico, investigación, el
mapa y un tablón de contratos. Se puede despegar sin encargos. Los contratos
financian el avance y abren proveedores por reputación. Aceptar uno registra
objetivos en la partida actual. Nunca reinicia el mapa ni impone una nave.
Los satélites permanecen en sus órbitas al volver al hangar o cambiar de vehículo.

### Tripulación

Cada partida nueva empieza con Mancha y Frega. Si al embarcar no hay
suficientes pilotos disponibles, la agencia recluta a otros felinos de Talos.
Las doce plazas comparten dos modelos y se distinguen por el color del pelaje,
el iris y las insignias. La partida guarda los nombres, el estado y los vuelos
de cada piloto.

### Un mismo vuelo, varias decisiones

1. Aceptas medir la alta atmósfera de Talos y cartografiar una costa. Añades un
   termómetro y una cámara Lince. La carga adicional cambia la masa y el alcance.
2. Durante el ascenso registras temperatura y presión si llevas ambos instrumentos.
   En órbita, el campo de visión de Lince cruza una costa. La imagen revela un
   puesto Nimbo. El mapa guarda su posición estimada con la fecha de la pasada.
3. Queda poca batería. Puedes enviar una versión comprimida o regresar con el
   registro completo. Si ya transmitiste una parte, al recuperar la cápsula
   cobras solo la diferencia. Una mala reentrada puede destruir el registro.
4. Con el pago eliges entre otra etapa para Nix o un relé Mirlo. Si dejas una
   sonda en órbita, su siguiente pasada puede detectar cambios en el puesto.
   Los dos contratos se cierran aunque ambos los resuelva el mismo vuelo.

## Lo que se conserva al guardar

| Registro | Qué produce | Con qué se relaciona |
|---|---|---|
| Experimento | Ciencia para investigar | Instrumento, cuerpo, zona, régimen de vuelo y fracción ya entregada |
| Muestra física | Análisis de alto valor tras recuperación | Masa a bordo, procedencia y estado del contenedor |
| Informe de inteligencia | Identidad, actividad y certeza sobre un contacto | Sensor, cobertura, fecha y calidad. La certeza sobre actividad disminuye con el tiempo |
| Contrato | Fondos y reputación | Ofertante, hitos completados, recompensa ya pagada y vencimiento si procede |
| Flota | Cobertura y capacidad operativa | Identificador, época, posición, velocidad, piezas, recursos, daños y datos sin transmitir |
| Rivalidad | Noticias, ofertas y reacción diplomática | Primicias, instalaciones, pérdidas, tensión y próximos acontecimientos |

La inteligencia informa decisiones. Desbloquear un motor requiere investigación
científica. Destruir un objeto no concede puntos científicos por sí solo.

## Progresión incremental

- El primer registro completo de cada situación tiene el mayor valor. Para una
  misma clave se propone un rendimiento de 100 %, 35 % y 10 % por campañas de
  observación distintas. Pulsar dos veces el botón no crea datos nuevos.
- Una órbita de observación genera datos al atravesar zonas nuevas con energía,
  memoria y visibilidad. El laboratorio procesa lotes con tiempo de simulación.
  Al agotarse los datos deja de producir. Acelerar el tiempo también avanza al rival.
- Un contrato básico de observación se mantiene disponible para salir de una
  crisis de fondos. El préstamo de una nave de prácticas evita un bloqueo.
- El jugador puede financiar una carrera íntegramente científica. En paralelo,
  los contratos de reconocimiento, defensa y conflicto abren otras decisiones.

## Guerra fría

Los encuentros suceden en el mismo sistema que los vuelos de ciencia. Un relé
perdido deja una sombra de cobertura. Los restos de un satélite pueden acabar
en otra órbita y los incidentes elevan la tensión. La escalada abre contratos de
defensa, negociaciones, rescate y vigilancia. El observatorio y las sondas
permiten descubrir proyectos rivales antes de que aparezcan en las noticias.

Los interceptores Azor son piezas de ficción para enfrentamientos con satélites
y posiciones del rival. La pérdida de un puesto cambia la cobertura del mapa.
Un evento sísmico extraordinario en Nix dejaría una anomalía persistente
que se puede estudiar con instrumentos desplegados con antelación.
La licencia de ciencia ficción se limita al evento. El viaje, el consumo y
la recuperación siguen las reglas físicas del resto de vehículos.

## Qué probar primero en Vita

Una cápsula despega, guarda una medición, separa etapa y vuelve con paracaídas.
El pago permite mejorar el siguiente diseño. En el segundo ciclo se deja una
sonda en órbita, se vuelve al centro, se guarda, se carga y se verifica su
siguiente pasada. Después se añade la cámara y se comprueba que una fotografía
puede alimentar dos registros sin pagar dos veces el mismo dato.

Medir el coste por fotograma antes de ampliar el número de naves simultáneas.
Reservar la simulación detallada para el entorno cercano y propagar los
objetos lejanos con cónicas hasta el próximo evento físico.

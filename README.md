# SPACE EMPEROR

Simulador espacial 3D para PS Vita. Construyes cohetes pieza a pieza, los pilotas con física
orbital y haces crecer tu programa espacial con contratos, ciencia y pilotos.

Es un juego propio: el género es el de los simuladores espaciales, pero el sistema solar, las
piezas, los pilotos (gatos alienígenas con casco), los textos, la música y el aspecto son originales.

El repositorio y la carpeta de partidas conservan el nombre antiguo, `perigeo`.

## Versión 0.22

Al salir al espacio, el traje arranca en **Estable**. Suelta los mandos
para frenar respecto a la nave o pulsa **△** para viajar por inercia.
En el mapa puedes marcar una zona de Nix o Sira y enviar distintas
naves al mismo lugar.

### Campaña

Pulsa **△ en la base** para abrir **Campaña**. Elige contratos de exploración,
sigue la historia de Nimbo o escoge un encargo libre. Puedes combinar las tres
actividades en un mismo vuelo. Los fondos y la ciencia se suman al completar
los objetivos. Los premios de los hitos se recogen en **Hitos y premios**.

**Investigación** reúne las tecnologías civiles y militares en un solo árbol.
En **Instalaciones** puedes invertir fondos en el hangar y la rampa.
En modo libre, △ abre las operaciones directamente.

El mapa permite comparar la trayectoria de una maniobra con la órbita de otra
nave o del satélite de una operación. En el hangar puedes montar un jet por
piezas, añadir una torreta y salir con dos escoltas.

Se ha probado en PC y empaquetado con VitaSDK. Falta comprobar reposo,
batería, rendimiento y memoria en una PS Vita física.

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
| Cruceta | ◄ ► alabeo, ▲ ▼ velocidad del tiempo | ◄ ► potencia, ▲ ▼ velocidad del tiempo | Elegir pieza |
| X | Siguiente etapa | Avanzar hasta un punto | Coger y poner |
| □ | Toque para cambiar de modo SAS, mantener para elegir rumbo | Crear o cambiar una maniobra | Borrar la pieza |
| △ | Mapa | Volver a la nave | Opciones y planos |
| O | Acciones: ciencia, patas, paneles… | Volver a la nave | Salir |
| L y R | Menos y más potencia | Cambiar el centro | Deshacer y rehacer |
| SELECT | Zoom corto, mantener para telemetría | Circularizar en el editor | Zoom |
| START | Pausa | Pausa | Lanzar |

### Tiempo, guardado y reposo

Pulsa **START** en vuelo. Toca uno de los dos botones de arriba o usa □ o △.

| Atajo | Acción |
|---|---|
| START y □ | Abrir Tiempo y guardado |
| START y △ | Abrir Piloto automático |
| □ tras perder la nave | Elegir un instante anterior o cargar el vuelo rápido |
| SELECT en el centro espacial | Cargar el vuelo rápido de este modo |
| △ y después X en vuelo | Elegir un suceso al que avanzar desde el mapa |

**Antes de una maniobra difícil**, pulsa START, □ y «Guardado rápido».
Hay una ranura persistente para campaña y otra para libre, independientes del
guardado normal. Confirma con X otra vez para sobrescribir o cargar. Una partida
nueva vacía la ranura de ese modo. Al cargar, vuelves en pausa y puedes revisar la
potencia antes de reanudar. Volver a la rampa deja de estar disponible tras cargar
desde disco. Para guardar durante una salida, operación, acoplamiento asistido
o encendido de nodo, termina primero esa acción.

**Rebobinar** muestra hasta ocho instantes en memoria del vuelo actual.
El juego toma una copia aproximadamente cada 12 segundos simulados cuando es
posible, y antes de cambiar de etapa o dar una orden. Elige por tiempo, astro
y altitud. Confirma para recuperar también combustible, pilotos, instalaciones,
flota, ciencia y fondos de ese momento. Se descartan los puntos posteriores.
La aceleración alta recorre más tiempo entre muestras. Al terminar el vuelo
o cerrar el juego se pierde este historial. El guardado rápido sigue en disco.

**Avanzar** permite saltar 30 segundos o cinco minutos con el motor cortado.
Se mantienen los límites de la simulación y las paradas por eventos importantes.
La consola puede entrar en reposo según sus ajustes. Al recibir el aviso de
suspensión se interrumpen dibujo y mezcla de audio. Al despertar, el vuelo
queda en pausa a velocidad normal. Usa el guardado rápido antes de cerrar el juego.

### Llévame a Nix

1. Pon la nave en órbita baja de Talos. Puedes usar **Golondrina** en modo libre.
   Intenta que el Ap y el Pe queden entre 70 y 85 km. Reserva la etapa superior
   con su motor líquido activado y corta la potencia con dos toques de L.
2. Guarda el vuelo con **START y □**. Si tienes una maniobra pendiente,
   ejecútala o bórrala en el mapa.
3. Pulsa **START y △** y elige
   **Llévame a Nix** con X o toca la fila.
   La primera cifra estima los m/s necesarios con margen y la segunda
   indica los disponibles en la etapa. Por ejemplo, la Golondrina de prueba
   tenía unos 2321 m/s disponibles al salir de Talos.
4. El piloto corrige la inclinación si hace falta, espera la ventana de salida
   y ejecuta el encendido. Recalcula la trayectoria, ajusta el paso por Nix,
   frena para entrar en órbita y después inicia el descenso. Despliega los
   paneles y las patas si la nave los lleva. △ permite consultar el mapa.
   **O cancela el viaje y corta la potencia.** START pausa el vuelo.

La orden está pensada para una sola etapa con suficiente combustible y empuje.
La órbita inicial admite excentricidad hasta 0,22, Pe desde 50,5 km y Ap hasta
1500 km. Monta paneles y batería en las sondas. El cálculo de consumo es una
estimación. Un vehículo inestable o una pendiente pueden complicar el aterrizaje.
Por debajo de 1100 m, el piloto compara 37 puntos en un radio de 45 m.
Mide el desnivel a 3 y 12 m y muestra la pendiente prevista. Puede quedar
deriva o terreno irregular. Una carga rápida restaura la nave con el piloto
automático desactivado. Guarda antes de salir.

### Volver desde Nix a Talos

1. Si quieres hacer la ida y la vuelta, elige **Cigüeña** en el hangar del
   modo libre. Despega y ponla en órbita baja de Talos. Separa las etapas
   inferiores hasta quedarte con la etapa lunar, la de las patas y los paneles.
   Activa su motor Chispa y corta la potencia. En la prueba desde la rampa
   quedaban 3395 m/s al comenzar la ida y 1648 m/s al llegar a Nix.
2. Usa **Llévame a Nix**. Tras el alunizaje puedes explorar antes de volver.
   Sube a bordo, conserva el motor activo a potencia cero y guarda con
   **START y □**. Mantén el escudo con material y un paracaídas cerrado
   en la cápsula. La siguiente etapa debe soltar el módulo de servicio
   con un desacoplador central justo bajo el escudo.
3. Pulsa **START y △** y confirma **Volver a Talos** con X o toca su fila. El menú pide al menos 1120 m/s
   en superficie o 440 m/s desde una órbita de Nix con Pe sobre 6,2 km.
   Son mínimos orientativos. El coste real depende de la órbita y la nave.
4. Desde el suelo, el piloto despega y circulariza. Calcula la salida de Nix,
   corrige la aproximación a Talos y apunta a un Pe de 25 km. A unos 300 km
   de altura **separa el módulo de servicio** si la trayectoria es válida.
   Orienta el escudo y activa el paracaídas cuando la velocidad y la altura
   lo permiten. **O cancela** la orden. El lugar de llegada depende del vuelo.
5. Tras tocar tierra o agua pulsa **O** y confirma **Recuperar la nave** con X
   para recuperar a la tripulación y entregar los datos de los experimentos.

### Aterrizar cerca de una base

1. En el sistema de Talos, con el piloto en manual y fuera del editor de
   maniobras, abre **△ Mapa** y pulsa **SELECT** o toca **Aterrizaje**.
   El tiempo se detiene mientras eliges el lugar.
2. Cambia entre **Nix** y **Sira** con **L/R**. Arrastra para girar el
   globo y pellizca para acercar la vista. Toca la superficie o un cuadrado
   turquesa para apuntar a un módulo o a una nave posada. **SELECT** marca
   el centro de la pantalla. Ajusta la posición con la cruceta en pasos de 20 m.
3. Pulsa **✕ Guardar zona** para compartir una marca por luna entre las
   naves de la partida. Si el juego avisa de que falta guardar el vuelo,
   hazlo cuando la nave esté a salvo. **□ Auto** y luego **✕** borran
   la marca de esa luna. **○** descarta los cambios.
4. Si ya estás en órbita, usa **△ Ir a zona** y confirma el viaje o el
   descenso. Desde la órbita de la propia luna necesitas un periapsis por
   encima de 12 km. También puedes usar la marca guardada desde **Viajes y
   encuentros → Suelo** o **Bajar a la marca**. La orden independiente
   **Llévame a Nix** sigue eligiendo el terreno automáticamente.

El planificador tiene en cuenta la rotación de la luna. Da preferencia al
terreno llano y despejado en un radio de 45 m. El desvío que ves en el
mapa es una previsión. El punto de contacto final depende de la nave y de
la maniobra. Un cambio grande de plano puede exigir más combustible.

### Sira, ida y vuelta

1. Desde una órbita baja de Talos, deja el motor líquido activo a potencia
   cero. La etapa lunar de **Cigüeña** sirve de referencia. Lleva paneles,
   al menos tres patas que sobresalgan por debajo de la tobera y suficiente
   combustible para el regreso. Para traer a tu piloto a casa lleva también
   el escudo, el desacoplador central y el paracaídas de la cápsula.
2. Pulsa **START → △ → Viajes y encuentros**. Si ves la lista de naves,
   pulsa **□** o toca **Órbitas**. Elige **Sira → Suelo → Viajar y aterrizar**.
   El mínimo indicado cubre la ida. Reserva combustible extra para despegar.
   El piloto corrige el plano, entra en órbita a unos 40 km y comprueba la
   etapa de nuevo antes de iniciar el descenso. Si falta margen, se detiene
   en órbita. Con **O** puedes cancelar la orden.
3. Si ya orbitas Sira o Nix con el periapsis por encima de 12 km, elige
   **START → △ → Bajar a superficie**. El piloto busca entre 37 puntos
   cercanos y compensa la deriva. Con las patas desplegadas y batería,
   las luces de trabajo iluminan el suelo en la oscuridad. Comprueba los
   apoyos en el indicador **TREN** antes de explorar.
4. En la superficie usa **Acciones** para hacer un experimento, por ejemplo
   una lectura de temperatura. Conserva los datos a bordo. En campaña,
   **Pisadas en Sira** premia el contacto de tres o más patas y **El frío de
   Sira** premia la recuperación en Talos de datos de superficie con valor
   científico. Cobra ambos en **Campaña → Hitos y premios**.
5. Con el piloto a bordo y el motor activo pulsa **START → △ → Despegar a
   órbita**. El piloto recoge las patas y circulariza cerca de 24 km. La
   orden pide al menos 350 m/s. Una vez en órbita elige **Volver a Talos**
   para regresar en cápsula. Esta orden pide al menos 440 m/s y separa el
   módulo de servicio antes de entrar en la atmósfera. Al llegar, pulsa
   **O → Recuperar la nave** para entregar los datos. Si prefieres conservar
   la nave en el espacio, elige **Viajes y encuentros → Órbitas → Talos**.

### Piloto automático

Con un motor líquido ya activado y combustible, pulsa **START y △**.
Elige con la cruceta y X o toca la orden. **O cancela y corta la potencia**.
El piloto utiliza el SAS y los motores que llevas. Separa las etapas a mano salvo en la reentrada de «Volver a Talos».

- **Ejecutar maniobra** orienta la nave, acerca el reloj al encendido y aplica el
  impulso del nodo que aceptaste en el mapa.
- **Entrar en órbita** calcula y ejecuta la circularización. En un ascenso con
  apogeo seguro utiliza el Ap. Si la trayectoria ya entra en la esfera de otro
  astro, muestra su nombre y frena en el Pe. Para que prepare también
  el encuentro con Nix y el alunizaje, elige «Llévame a Nix».
- **Frenar 50 m/s** aplica un impulso retrógrado usando la referencia de velocidad
  seleccionada. Puedes repetirlo. La gravedad sigue actuando.
- **Aterrizar** regula el descenso final bajo 12 km, compensa la deriva y despliega
  las patas disponibles. Llega sobre una zona llana con poca velocidad lateral,
  combustible y empuje superior al peso. Si llegas demasiado rápido o el terreno
  es abrupto, puedes perder la nave. El paracaídas conserva sus controles.

Al editar un nodo, el aviso superior distingue un sobrevuelo de una órbita
cerrada e indica el astro, la entrada prevista y la altura del Pe cuando hay
encuentro. Un sobrevuelo deja escapar la nave. Ajusta la maniobra para pasar
sobre el terreno y la atmósfera, y reserva combustible para frenar al llegar.

### Encuentros automáticos

1. Pon la nave en una órbita estable y corta el gas. Resuelve o borra los
   nodos pendientes. Para trayectos largos lleva un motor regulable, depósitos
   conectados y batería. Los paneles se despliegan solos si los hay.
2. Pulsa **START → △ → Viajes y encuentros**. Elige un contacto con la
   cruceta o toca una fila. Usa L y R para pasar de página si hay más de
   cinco destinos. Si estás en el sistema de Talos y no hay contactos,
   verás directamente la lista de órbitas.
3. Comprueba el astro, la altitud, la distancia y la velocidad relativa. Para
   transferencias locales, compara el coste previsto en m/s con el disponible
   en tu etapa y deja margen para las correcciones. La hora de llegada indica
   el frenado previsto. El ajuste final requiere algo más de tiempo y combustible.
4. Confirma con **X**. El piloto espera la oportunidad de salida, orienta la
   nave, enciende el motor, corrige el rumbo cuando hace falta y frena para
   igualar la órbita. Acelera el reloj entre maniobras. **△** permite ver
   el mapa durante el viaje. **O** interrumpe la transferencia y corta el motor.
5. Con el objetivo a menos de 25 km y 90 m/s relativos puede pasar directamente
   a los propulsores de traslación. En esta fase usa **O → Cancelar aproximación**
   para interrumpir. Al llegar, la cámara intenta mostrar ambos vehículos.
   Puedes volver a moverla con el stick derecho o el dedo.
6. La meta es quedar a unos **150 m** en la misma órbita, por delante o por
   detrás del objetivo. Para acoplar, escanear o abordar debes dar otra orden.

El selector incluye las naves de tu flota que vuelan sin acoplar, el contacto
orbital de la operación activa y los encargos orbitales disponibles. Al pulsar
**Fijar encargo y viajar**, ese contacto pasa a ser el objetivo de la operación.
Puedes revisar otros destinos sin cambiar de encargo. Los requisitos de
investigación y el avance de la historia se mantienen.

El planificador busca transferencias elípticas
alrededor del mismo astro. Si encuentra una espera más económica puede dejar
pasar varias vueltas. Con poco combustible o una trayectoria insegura te avisará.
El piloto puede activar una etapa de encendido simple y conserva los separadores.
Si se agota la energía o cambia la órbita del destino, comprueba los avisos.

### Viajar a otra órbita

Desde una órbita baja de Talos o una órbita estable de Nix o Sira, corta el
gas y abre **START → △ → Viajes y encuentros**. Si estás en la lista de naves,
pulsa **□** o toca **Órbitas**. Elige el astro con arriba y abajo y la altitud
con izquierda y derecha. También puedes tocar la fila y la altura.

| Llegada | Altitudes disponibles |
| --- | --- |
| Talos | 85, 100, 150 o 250 km |
| Nix o Sira | 25, 40, 75 o 120 km |

Confirma con **X → Viajar y orbitar**. El piloto ajusta el plano, espera la
ventana de salida, corrige el rumbo y frena en la órbita elegida. La altitud
es aproximada porque cada encendido dura un tiempo y consume combustible.
Para ir de una luna a otra, el piloto entra primero en órbita de Talos y
calcula la siguiente salida. Con **O** puedes interrumpir el viaje.

Lleva paneles solares para los viajes largos y revisa los m/s de la etapa
activa. La reserva mínima es una estimación con margen para la captura.
Si elegiste una nave o un satélite, el piloto calcula el encuentro al llegar
con el combustible restante. Si falta margen, retomas el control en la
órbita alcanzada. Para reunirte en torno a otros planetas, llega primero
al mismo astro que el objetivo.

**Viajar y orbitar** termina en el espacio. Para aterrizar en Nix o Sira,
elige **Suelo** en lugar de una altitud. Sigue disponible la orden
independiente **Llévame a Nix** para la ruta original desde Talos.

### Planificar a mano en el mapa

1. Para buscar una nave de tu flota, pulsa **O → Buscar nave en órbita**.
   Con **Otro destino** cambias de nave. Si quieres seguir al satélite de la
   operación activa, usa **Dejar de seguir** para soltar la referencia de la flota.
2. En **△ Mapa → □ Maniobra**, toca la tarjeta inferior o pulsa **L y R a la vez**
   para cambiar de contacto. X confirma la selección en el mismo astro. O deshace
   la edición. Con un impulso de cero puedes marcar un destino sin dejar un nodo.
3. La curva coral representa tu vuelo después del impulso. La curva turquesa
   corresponde al contacto. El punto dorado y el recuadro turquesa muestran dónde
   estará cada nave **en el mismo instante**. Ajusta la hora y los tres ejes
   hasta reducir tanto la distancia como la velocidad relativa. Las cifras se
   vuelven turquesas dentro de los límites de aproximación directa. En vuelo
   automático, el mapa muestra el paso previsto tras la maniobra en curso.
   Todavía puede quedar pendiente el frenado para igualar velocidades.
4. El cálculo usa un impulso instantáneo y busca el paso más cercano en el
   tramo previsto, hasta una vuelta propia o dos del contacto. Una entrada en
   la atmósfera o un cambio de esfera pueden acortarlo. Tras el encendido real,
   comprueba de nuevo la distancia.
5. Para delegar el resto del encuentro, corta el gas y ejecuta o borra el nodo.
   Abre **START → △ → Viajes y encuentros** y confirma el destino.

### Acoplamiento y observatorios

1. Investiga «Energía a bordo». En el hangar libre, coloca un **Puerto Nexo**
   en la punta de cada nave. Usa paracaídas laterales si los necesitas.
2. Deja una nave en una órbita estable y vuelve al centro. Con la otra en el
   mismo astro, pulsa O y elige «Buscar nave en órbita». Consulta la órbita
   turquesa en el mapa y apunta con el SAS en modo Objetivo.
3. Acércate a 5 km o menos y reduce la velocidad relativa a 30 m/s o menos.
   Corta los motores, quita los nodos pendientes y comprueba las baterías y
   el combustible líquido. Pulsa O y elige «Acoplamiento asistido».
4. En «Servicios de puerto» envía o recibe hasta 500 kg por pulsación.
   Puedes dejar la pareja en Seguimiento y retomarla desde cualquiera de las
   dos naves. Desacopla antes de volver a encender. Cada pareja admite dos naves.

Abre **Campaña → Hitos y premios**. Si hay premios pendientes, □ en la base es un atajo.
Completa los catorce hitos en el orden que prefieras y cobra cada recompensa una vez.
Cada nave con Nexo en la punta, antena y paneles desplegados que dejes en la
flota en órbita estable de Talos genera un punto de ciencia por día simulado
de Talos. Cuentan hasta tres observatorios. Recoge los puntos enteros en Hitos y premios
antes de llegar al límite de 12. El reloj se detiene durante el reposo.

Entra en **Campaña → Instalaciones** para ampliar la base. El hangar admite
24, 64 o 128 piezas según el nivel. La rampa admite 38 t, 100 t y finalmente
cualquier masa. Si te pasas del límite de tu instalación, puedes pagar un
refuerzo para ese lanzamiento. La primera mejora cuesta 5 600 y la segunda
16 500 por instalación. En modo libre cuentas con la capacidad máxima.

Para el **Archivo Ámbar** lleva termómetro y escudo expuesto en la base.
Al volver a Talos por encima de 900 m/s, las tres marcas del escudo
registran las franjas de 50 a 35, de 35 a 25 y de 25 a 15 km. Recupera la nave.

### Instrumentos y pantalla táctil

Arriba, en el centro, están la altura y la velocidad vertical. Cerca de tierra la altura se
mide desde el suelo. A la derecha, el punto más alto (Ap) y el más bajo (Pe) de la órbita. Abajo,
la etapa activa, la velocidad junto a la esfera de actitud y la barra de potencia.
La brújula compacta conserva los grados y los puntos cardinales. Al pilotar
con el dedo se amplía. En tierra queda visible la escala de rumbo.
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

En Ajustes → Gráficos puedes elegir **Equilibrado**, **Fluido** o **Detalle**.
Fluido reduce el detalle de terreno y nubes. La simulación física es la misma.

**Potencia en el mapa.** Con el motor líquido activado, pulsa △. Un toque
de ◄ o ► ajusta un punto porcentual y mantenerlo cambia la potencia de
forma continua. También puedes arrastrar la barra, tocar CORTAR o MÁXIMO.
El ajuste se oculta al editar una maniobra, durante la guía automática y al
usar solo propulsores sólidos. L y R cambian el centro del mapa.

**Grupos de acciones.** Pulsa O y después △. Con L y R elige G1, G2 o G3.
Pulsa X o toca cada acción para activarla y elige «Ejecutar grupo». Puedes
combinar corte, orientación SAS, patas, paneles, registro y transmisión.
El reloj se detiene mientras configuras un grupo.

### Construye tu avión

Investiga **Vuelo estable** para montar las alas y el tren por separado.
En **Crear desde cero**, coloca una cabina, un tramo de **Tren Rodal**, un
depósito S3, otro Rodal y un **Jet Boreal**. Añade dos **Alas Milano** a los
lados del depósito en simetría. Ajusta la posición de las alas en edición libre.
Cada Rodal incluye dos ruedas. Su posición determina los apoyos en la pista.
El empuje del reactor varía con la velocidad y la densidad del aire. En el vacío
se queda sin empuje y deja de gastar combustible. **Milano** es un plano editable
de ejemplo con cabina Garza, que se desbloquea en **Posarse lejos**.

Para probar un avión con ala y tren integrados, usa Vencejo.

1. En el hangar pulsa △ y elige **Crear desde cero**. En modo fácil
   coloca una cápsula Gorrión, selecciona **Ver Ala Vencejo** o entra en
   **Tanques y alas**, y coloca el ala con X. Incluye tren fijo y un depósito
   de 3,8 t. En campaña se investiga en Vuelo estable.
2. Prueba el motor Yunque y un cono o un paracaídas en la punta. Elige un
   astro en la ficha para comparar el empuje y el impulso específico con el vacío.
   Puedes añadir cámaras Lince o cargas Azor. La vista del hangar es vertical.
3. Pulsa **START · A pista**. Antes de arrancar, pulsa
   **O → Formar escuadrilla** si quieres dos escoltas de tu mismo diseño.
   Usan una simulación simplificada con combustible propio y duran ese vuelo.
   Se retiran al cambiar de configuración por etapas, al rebobinar o si se alejan demasiado.
4. Con X enciende el motor. En el montaje anterior deja que acelere hasta
   unos 150 m/s y tira suavemente del stick izquierdo. La velocidad necesaria
   cambia con la carga. Corta el gas al tomar tierra para frenar.

### Escuadrilla y torreta

- En campaña, **Formar escuadrilla** cuesta dos copias más de tu avión. Si
  disuelves el grupo antes de arrancar, recuperas ese dinero. En libre es gratis.
  Elige un encargo de ataque y monta Azor. Ya en vuelo, **O → Salva en formación**
  lanza una salva por avión, con consumo independiente. Un fallo gasta las cargas.
  Un acierto del grupo da una sola recompensa.
- Investiga **Tripulación grande** y añade una **Torre Centella** lateral.
  Embarca a dos pilotos en Garza o Albatros. Con un contacto de ataque a menos
  de 7 km, usa **O → Ráfaga Centella**. El segundo tripulante opera la torre
  mientras mantienes el SAS. Cada ráfaga consume 12 unidades de batería.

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
3. En órbita usa **L** para bajar y **R** para subir. En **Estable**, al soltar
   los mandos el traje gasta gas para frenar y mantener la posición respecto
   a la escotilla. Deja espacio para frenar. Pulsa **△** o toca **Traje**
   para cambiar a **Inercia** y conservar el impulso. Vuelve a pulsar para
   estabilizarte. **□** recoge o suelta el cable, que también funciona sin gas.
   Para entrar pulsa **○** a menos de 2,4 m y con poca velocidad relativa.
4. En tierra abre **△ Expedición**. Orienta la cámara para colocar un módulo a 3,3 m,
   en terreno despejado y a menos de 35 m de la nave. Cada bodega aporta un rover
   Tejón, un laboratorio Refugio y un generador Alba. Se admiten 24 módulos por partida.
5. Pulsa ✕ junto al rover para subir. Conduce con el stick izquierdo. Pulsa □
   o toca **Freno** para dejarlo puesto hasta que aceleres o des marcha atrás.
   Pulsa ✕ para bajar casi parado. Puedes cargar la batería a menos de 12 m del
   generador cuando reciba luz solar.
6. Recoge una muestra en **Expedición** tras aterrizar. Analízala junto al laboratorio
   con un generador iluminado a menos de 16 m. El primer análisis de cada laboratorio
   da 35 de ciencia en Nix o 10 en los demás mundos. El mapa señala los laboratorios.
7. Regresa a pie a menos de 6 m de la nave y pulsa ○. Vuelve a bordo antes de guardar
   o de cambiar de nave. Los módulos conservan su ubicación al recuperar el vuelo.

### Operaciones y plataformas propias

- Abre **△ Campaña → Historia de Nimbo** o **Encargos libres**. L y R cambian
  entre ambos. Las ocho operaciones de la historia comparten reloj, ciencia,
  flota y fondos con los contratos civiles. En el hangar, △ y **Mis planos**
  dan acceso a Vigía, Cernícalo, Gavilán y Argos si queda espacio.
- Para empezar, lanza Vigía y usa **○ Acciones → Reconocer con Lince** por encima
  de 5 km y con visibilidad sobre Nimbo. Investiga **Volver enteros** para usar Azor.
  En Encargos libres, selecciona
  el frente o un objetivo opcional. ✕ fija el contacto de vuelo. Para contactos cercanos
  en la superficie de Talos, □ permite lanzar desde la base tras confirmar el coste.
- En Encargos libres pulsa **SELECT** o toca la pestaña para cambiar de sector.
  Puedes seleccionar encargos de reconocimiento, ataque o abordaje sin
  completar la historia de Nimbo. El visor estima hasta 180 s de caída libre.
  Los impactos en terreno deformable dejan hasta 24 cráteres. Tres impactos
  próximos en el mismo cráter muestran lava como efecto de ficción.
- **Caravana Duna** recorre Talos y **Columna Ópalo** patrulla Nix. El mapa
  señala su recorrido previsto. La campaña recuerda qué patrullas se han
  neutralizado. Cada recompensa se cobra una vez.
- **Telecontrol**. Tras disparar un Azor desde una nave, pulsa SELECT o toca
  el panel del contacto para ver la cámara del misil. El stick izquierdo o el
  dedo en la zona central desvían el vuelo. Suelta para recuperar la asistencia.
  En telecontrol usa **L y R** o **− y +** para cambiar entre 1×, 4×,
  16×, 64× y 256×. Toca el aumento para volver a 1×. El stick derecho
  mueve la cámara y al soltarlo se centra el contacto. Una flecha muestra
  por dónde buscar el objetivo si se sale de la pantalla. Los cambios de
  lente dejan intacto el acelerador de la nave.
  O o SELECT devuelven el control a tu nave. La carga de caída libre carece de
  telecontrol. En el silo el enlace se abre tras los primeros diez segundos
  simulados. El guiado del Azor es una asistencia simplificada del juego.
- Construye tu propia plataforma con Mirlo, batería, antena, paneles y al menos un
  grupo Azor. Conserva estas piezas al separar el lanzador. Investiga **Energía a bordo**
  para la intercepción orbital. Una vez en órbita estable, despliega los paneles y corta el motor.
  Con START elige **Volver al centro espacial**. La flota sigue moviéndose.
  Puedes retomar la plataforma desde Encargos libres o elegir otra en Seguimiento.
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

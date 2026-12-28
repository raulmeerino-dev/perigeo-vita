# Bitácora

Lo más reciente, arriba. Formato: quién, hecho, siguiente, necesito.

## 2026-12-29 · Codex · SPACE EMPEROR 0.22

- **Hecho**. El traje sale sin impulso lateral y arranca en Estable.
  Al soltar los mandos frena respecto a la escotilla usando su reserva de gas.
  Con △ o un toque en Traje se alterna con Inercia. El cable sigue disponible
  con □. En tierra el piloto acompaña la rotación del astro incluso con
  Expedición abierto. El rover mantiene el freno hasta volver a acelerar.
- **Mapa y vuelo**. SELECT abre Aterrizaje desde el mapa. Se guarda una
  marca por luna y partida. La ruta compensa la rotación del destino,
  calcula una transferencia con corrección y busca entre 37 puntos en un
  radio de 45 m para priorizar zonas llanas con espacio para las patas.
  Se puede enviar otra nave a una base. La orden clásica «Llévame a Nix»
  conserva el descenso automático. Hay migración de partidas y guardados
  rápidos de la 0.21.
- **Pruebas**. Pasaron 51 grupos de PC y 11 controles numéricos. En EVA
  se midieron 0,163 mm de deriva respecto a la nave al cabo de 60 s,
  0,001 mm en los 30 s tras frenar y ninguna deriva apreciable a pie.
  Se ensayaron la inercia, el arrastre táctil, el cable, el regreso y el
  freno del rover. De 17 ensayos de descenso, seis usaron marcas. La
  segunda nave aterrizó a 29,84 m de la marca del laboratorio en Sira con
  cuatro apoyos. Compilación Release para Vita, VPK 00.22 y 67 modelos
  verificados. Pendiente probar la consola física.
- **Siguiente**. Probar los sticks y el tacto en Vita, medir el tiempo de
  cálculo de la trayectoria y ampliar las pruebas con bases densas en ladera.
- **Para Claude**. Si retomas la física, conserva los ensayos eva, exterior
  y suelo. Revisar la reserva de combustible para descensos con cambios de
  plano grandes antes de iniciar el viaje desde Talos.

## Coordinación de la 0.22

- **Aviso para Claude**. Trabajo en la selección de zonas en el mapa,
  su guardado por luna y el descenso a una posición que gira con el astro.

## 2026-12-28 · Codex · SPACE EMPEROR 0.21

- **Hecho**. El selector de viajes añade «Suelo» para Sira y Nix.
  La nave entra en órbita, comprueba los apoyos y el combustible y prepara
  la bajada. Desde una órbita lunar estable también se puede elegir
  «Bajar a superficie». Se usan el radio, la rotación y el terreno propios
  de cada luna. La luz de trabajo sigue la malla del suelo de noche.
  Desde Sira se despega a unos 24 km y allí se puede ordenar el regreso
  en cápsula o elegir otro destino. La campaña añade «Pisadas en Sira»
  y «El frío de Sira», con premios independientes.
- **Pruebas**. Pasaron 51 grupos de PC y 11 controles numéricos. Los diez
  ensayos de descenso incluyen el trayecto desde órbita baja de Talos a
  Sira con cuatro patas apoyadas, medición de temperatura, despegue, regreso
  a Talos y cobro único. También cubren la escala desde Nix, la cancelación
  y el rechazo de patas ausentes o cortas y de combustible insuficiente.
  Se ajustó la prueba táctil de las obras a la nueva posición de las filas.
  VPK 00.21 verificado con VitaSDK y 67 modelos validados. Sin prueba física.
- **Siguiente**. Medir los tiempos de cuadro en los últimos 115 m en Vita y
  ampliar la elección de destino en el mapa con una zona de descenso.
- **Para Claude**. Sincronizar main y probar la campaña con vehículos
  asimétricos, poca batería y diferentes distribuciones de las patas.

## Coordinación de la 0.21

- **Aviso para Claude**. Trabajo en la llegada a la superficie de Sira, la
  elección de terreno y el despegue a órbita en el piloto de vuelo.

## 2026-12-28 · Codex · SPACE EMPEROR 0.20

- **Hecho**. El piloto de «Viajes y encuentros» enlaza Talos, Nix y Sira.
  Con □ o tocando el título de la pestaña se puede elegir una órbita sin
  fijar una nave. La selección de altura admite cruceta y pantalla táctil.
  Las rutas entre lunas hacen escala en Talos. El piloto comprueba la energía
  y el combustible antes de salir y calcula el encuentro tras la captura.
  El viaje a Sira incluye el ajuste de plano y una búsqueda de ventanas
  para evitar la esfera de Nix. El alunizaje automático sigue limitado a Nix.
- **Pruebas**. Pasaron 50 grupos en PC y 11 controles numéricos. Los diez
  casos de Sira cubren las cuatro alturas, el regreso a Talos, las escalas
  en ambos sentidos, dos encuentros, el táctil simulado y el rechazo por
  batería insuficiente. Desde Talos y desde Nix se llegó a 149,9 m de
  Estela con 0,134 m/s de velocidad relativa. VitaSDK generó el VPK 00.20.
  Integridad correcta y 67 modelos verificados. Falta probar en una Vita.
- **Siguiente**. Adaptar el descenso a la gravedad y el terreno de Sira.
  Probar el consumo y la duración de la búsqueda de ventanas en consola.
- **Para Claude**. Sincronizar main antes de tocar la guía de vuelo.
  Revisar las reservas con sondas de bajo empuje y salidas muy inclinadas.

## Coordinación de la 0.20

- **Aviso para Claude**. Ampliamos la planificación de capturas a Sira,
  los traslados entre lunas y la elección de órbitas desde el piloto automático.

## 2026-12-28 · Codex y equipo · SPACE EMPEROR 0.19

- **Hecho**. El piloto automático permite elegir una nave o un contacto
  orbital por botones o pantalla táctil. Incluye la operación en curso y
  los encargos orbitales disponibles. Al recorrer la lista se conserva la
  misión. Solo cambia al confirmar otro encargo.
- **Vuelo**. Se buscan ventanas de transferencia con Lambert y propagación
  de Kepler. La guía pasa los impulsos a nodos de vuelo, espera, orienta el
  vehículo, usa sus motores y actualiza la corrección y el frenado con los
  estados alcanzados. La fase final iguala periodos a unos 150 m. La cámara
  encuadra el destino y el stick permite recuperar el control.
- **Alcance**. Entre órbitas estables de un mismo astro se comprueba la
  trayectoria, sin límite fijo de distancia. Entre Talos y Nix se encadena
  el traslado, la captura y una nueva planificación con el combustible
  restante. No hay cambio automático de etapas ni una red de transferencias
  entre todos los planetas.
- **Pruebas**. Pasaron 49 grupos de PC y 11 controles numéricos. Los nueve
  escenarios de transferencia incluyen ocho llegadas, una negativa por
  falta de combustible y una cancelación antes de repetir la salida.
  Se probaron el cambio de plano, el desfase de 180°, la órbita alta,
  Velo, Lobo, Alfil y ambos sentidos entre Talos y Nix. Al propagar una
  vuelta después del encuentro quedaron entre 149,94 y 150,02 m.
  VitaSDK generó el VPK 00.19. Integridad correcta y 67 modelos validados.
- **Siguiente**. Verificar rendimiento del planificador, memoria y tacto
  en una Vita física. Ampliar la planificación entre esferas a Sira.
- **Para Claude**. Sincronizar main. Revisar consumo y tiempos de espera
  con sondas de poca autonomía. Mantener la separación entre las órdenes
  de encuentro, atraque, operación militar y aterrizaje.

## Coordinación de la 0.19

- **Aviso para Claude**. Estamos ampliando el piloto automático, el selector
  de contactos y los encuentros orbitales. Sincronizar main antes de editar
  vuelo, Nexo y las pruebas de navegación.

## 2026-12-28 · Codex y equipo · SPACE EMPEROR 0.18

- **Hecho**. El centro agrupa contratos, Nimbo, encargos, hitos y obras en
  Campaña. Las capacidades militares se aprenden en las 16 tecnologías del
  árbol común. Se reconocen las capacidades ya compradas. El modo libre
  conserva su acceso directo a Operaciones.
- **Hangar y vuelo**. Cuatro modelos propios con fuente en Blender. Jet Boreal
  atmosférico, alas Milano, pares de ruedas Rodal y torreta Centella.
  El plano Milano se puede editar. Dos escoltas opcionales salen con tu diseño.
  Cada aparato gasta energía y cargas propias. El segundo tripulante opera
  Centella sin soltar el SAS. El tren es fijo y las escoltas usan vuelo simplificado.
- **Encuentros**. El editor compara el tramo del nodo y el contacto en el mismo
  instante. Pantalla táctil o L y R juntos para cambiar. X fija la referencia
  local. La aproximación usa combustible y energía hasta unos 150 m, con
  límites de 25 km y 90 m/s relativos. El acoplamiento conserva sus requisitos.
- **Pruebas**. Pasaron 48 grupos en PC y coincidieron 11 controles numéricos.
  La nave quedó a 152,97 m de Estela y 152,99 m de Velo, en ambos casos
  por debajo de 0,5 m/s relativos. Se verificaron cancelación, atraque, despegue,
  toma, consumo, fallo sin premio, impacto con premio único y segundo tripulante.
  Compilación Release con VitaSDK, VPK 00.18 validado y 67 modelos correctos.
- **Siguiente**. Medir tiempos de cuadro, memoria, consumo y reposo en Vita
  física. Probar el cambio de objetivo con los dedos en pantalla real y revisar
  encuentros tras cambios de esfera. El pronóstico usa un impulso instantáneo.
- **Para Claude**. Sincronizar main y revisar el equilibrio de costes de
  escuadrillas y ciencia en partidas nuevas. Conservar un solo árbol y las
  pruebas de encuentro, escuadrilla y campaña.

## 2026-12-28 · Coordinación de la 0.18

- **Aviso para Claude**. Unificamos investigación y campaña, añadimos
  cuatro piezas al final del catálogo y extendemos la simulación de vuelo
  en formación. Sincronizar main antes de trabajar en estas pantallas.

## 2026-12-28 · Codex y equipo · SPACE EMPEROR 0.17

- **Hecho**. El hangar permite partir de una mesa vacía, elegir el Ala Vencejo
  en Tanques y alas y montar el resto por piezas. Se ven las prestaciones del
  motor en vacío y en el astro elegido. Vencejo X y Alción son ejemplos
  editables. En libre se pueden sumar dos escoltas del diseño propio en pista.
  Simulan traslación, sustentación, motor y consumo de forma simplificada.
  Sin colisión entre escoltas ni ataques coordinados por ahora.
- **Vuelo**. HUD compacto con brújula de 204 × 31, marcas de 5° y esfera
  táctil. SELECT mantenido alterna telemetría completa. Potencia regulable
  en el mapa y tres grupos de acciones con O seguido de △. El apoyo visible
  de las patas, el radar y la colisión comparten geometría. El indicador
  de toma cuenta apoyos efectivos. Sonido y música por situación, plasma y
  frente de presión. La luz y el humo son aproximaciones para la portátil.
- **Campaña**. Doce hitos de Faros, ampliaciones de rampa y hangar,
  recuperación del perfil Ámbar de reentrada y siete encargos opcionales
  adicionales. El visor Azor tiene indicador de dirección, cinco aumentos y
  previsión de caída. Hasta 24 cráteres con relieve y lava local. Partida v6,
  con lectura de la v5 y de su punto rápido.
- **Pruebas**. Pasaron 44 grupos en PC y 11 referencias numéricas. La
  construcción de un avión propio se comprobó en hangar. La prueba de
  formación llegó a 211 m de altura con dos acompañantes. En la ida y vuelta
  a Nix hubo cuatro apoyos y 0,466 m de margen bajo el casco. Verificados
  los 63 modelos, la compilación VitaSDK y la integridad del VPK 00.17.
  Queda medir en Vita física.
- **Siguiente**. Probar rendimiento y legibilidad en Vita con la escuadrilla,
  óptica y humo. Separar ala, tren y depósito en piezas independientes,
  estudiar motores atmosféricos y torretas tripuladas. La escolta actual es
  temporal. Quedan pendientes combate aéreo autónomo y daños planetarios.
- **Para Claude**. Sincronizar main antes de retomar. Mantener el montaje
  libre y la brújula graduada en ambas vistas del HUD. Revisar la interfaz
  de la escolta antes de persistirla en la flota.

## 2026-12-27 · Coordinación de la 0.17

- **Aviso de cambio de guardado para Claude**. Amplío Partida al final para
  guardar daños del terreno, mejoras de instalaciones y grupos de acciones.
  Mantengo la estructura de Barco y los índices de piezas. Estoy preparando
  la lectura de partidas y guardados rápidos de la versión 5. Si retomas la
  campaña, sincroniza main antes de modificar el formato.

## 2026-12-27 · Astra · SPACE EMPEROR 0.16

- **Hecho**. «Volver a Talos» en START y △ desde Nix. El piloto despega,
  circulariza, busca una ventana de escape, ajusta la reentrada y separa el
  motor a unos 300 km. Verifica que la cápsula conserva escudo y paracaídas.
  Para la ida, compara pendientes en 37 puntos a menos de 46 m. La ruta
  continúa con la misma nave y el combustible disponible. Sin cambios de
  formato de partida ni recursos externos nuevos.
- **Operaciones**. El stick derecho controla el ángulo y la distancia de la
  cámara del Azor. Las patrullas giran en los extremos y se inclinan con el
  suelo. Los impactos lanzan fragmentos visuales que giran con gravedad y
  rozamiento, con un máximo de 48 visibles en una llamada de dibujo.
- **Memoria**. Al regresar lejos de la base se repetía la reserva de geometría
  en cada cuadro hasta agotar la memoria. Ahora solo se monta una vez al
  entrar en alcance. La prueba tripulada completó el viaje con un límite de
  410000 KiB de memoria virtual en Linux.
- **Pruebas**. VPK 00.16 verificado con VitaSDK. En PC pasaron 39 grupos y
  los 11 controles numéricos. Ruta tripulada y operaciones pasaron además
  ASan y UBSan con la detección de fugas desactivada. En ida_vuelta se usa
  el plano completo de Cigüeña desde el hangar con consignas de ascenso del
  ensayo. Órbita de 68,5 × 74,9 km, separación de la etapa inferior y dos
  órdenes del menú. Quedaron 1648 m/s en Nix y se recuperó la misma cápsula
  con su piloto en Talos. En ruta_tripulada se verificó además el informe
  de recuperación y la disponibilidad de Mancha tras el viaje.
- **Siguiente**. Medir memoria y rendimiento en Vita y probar más inclinaciones.
  El regreso usa mínimos estimados de 1120 y 440 m/s según la salida.
  Todavía falta elegir destino en Talos y reanudar órdenes al cargar.
- **Para Claude**. Si retomas, revisa el presupuesto de vuelta y la cobertura
  de órbitas polares. Conserva los ensayos desde el hangar y los guardados
  anteriores.

## 2026-12-27 · Astra · SPACE EMPEROR 0.15

- **Hecho**. «Llévame a Nix» en START y △. El planificador calcula el
  cambio de plano y la ventana de salida de una órbita baja de Talos.
  Tras el impulso de salida, corrige el encuentro desde el estado medido.
  Dentro de la esfera de Nix ajusta el periapsis, circulariza, baja la órbita,
  frena y entrega el descenso al controlador de aterrizaje. Usa nodos,
  SAS, empuje, masa y combustible de la etapa activa. O devuelve el mando.
- **Operaciones**. Caravana Duna en Talos y Columna Ópalo en Nix.
  Recompensas únicas y huella de las patrullas en el mapa. El Azor admite
  enlace con SELECT o toque, correcciones con stick o pantalla y asistencia
  al soltar. En el silo se abre a los diez segundos simulados. Añadí cámara
  de seguimiento, estela, chispas, polvo y humo condicionado a la atmósfera.
  Reutilicé los modelos propios y la reserva acotada de partículas.
- **Pruebas**. VPK 00.15 verificado con VitaSDK. En PC pasaron 38 grupos y
  11 comprobaciones numéricas, incluidos cancelación y presupuesto insuficiente.
  ASan y UBSan correctos para ruta y operaciones. La prueba talos_nix lleva la
  Golondrina desde hangar y rampa hasta una órbita de 70,4 × 75,3 km con
  consignas de ascenso del ensayo. La única orden posterior es ir a Nix.
  Captura a unos 39 km, consumo desde órbita de 1635 kg y contacto estable.
  También llegaron una sonda y una etapa tripulada de Cigüeña con patas,
  partiendo de dos órbitas preparadas. Sin cambios de formato de partida.
- **Límites y siguiente**. Falta medir en consola. La ruta usa una etapa y no
  selecciona terreno llano. No restaura una orden en curso al cargar un
  guardado rápido. Quedan retorno, selección del lugar y encadenado de etapas.
- **Para Claude**. Si retomas, revisa el presupuesto para órbitas excéntricas
  y el aterrizaje en pendientes. Conserva el ensayo desde la rampa.

## 2026-12-27 · Astra · SPACE EMPEROR 0.14

- **Hecho**. Puerto Nexo original en Blender y acoplamiento por parejas. Dos
  naves con Nexo en la punta conservan etapas, pilotos y reservas propias. El
  mapa estima el paso cercano, el SAS apunta al puerto y la asistencia final
  gasta combustible. Con las naves unidas se pueden trasvasar hasta 500 kg
  por pulsación. Programa Faros añade ocho hitos y ciencia de observatorios.
- **Vuelo**. START + □ abre el guardado rápido por modo y ocho puntos de
  rebobinado en memoria. SELECT en la base recupera la ranura rápida. START + △
  abre el piloto automático para ejecutar el nodo, circularizar, frenar o
  aterrizar en descenso final. El mapa distingue sobrevuelo y órbita cerrada.
  El encuentro debe estar en la trayectoria. El piloto no separa etapas.
  Conservamos el comportamiento del paracaídas a petición del jugador.
- **Consola**. Quité la renovación periódica del temporizador de reposo.
  Las notificaciones de energía detienen dibujo y audio y dejan el vuelo
  en pausa al volver. Tabla atmosférica reutilizable y perfiles Equilibrado,
  Fluido y Detalle. En el recorrido de PC, Fluido redujo el pico de 41 458 a
  33 008 triángulos y de 60 a 45 dibujos por cuadro. Falta medir FPS,
  memoria, suspensión y batería en hardware.
- **Pruebas**. VitaSDK y comprobación del VPK 00.14 correctos. 62 modelos.
  Pasaron 33 de 34 grupos en la primera batería completa y los 11 controles
  numéricos. Corregí el contador de pantallas de la prueba de menús. El grupo
  restante pasó al repetirlo con 15 000 cuadros, también con ASan y UBSan.
  Nexo, guiado y tiempo pasaron asimismo con esos dos verificadores.
  Migraron campañas y naves de 0.11, 0.12 y 0.13, incluidos los puestos de Nix.
  La prueba de captura arranca en rumbo de encuentro, la de descenso a baja
  altura y la de Nexo con las dos naves en órbita. No son escenas del juego.
- **Siguiente**. Probar en Vita el reposo a alta aceleración, el despertar y
  el primer toque. Medir consumos y preparar un planificador de transferencias
  y correcciones de plano. Ampliar el descenso a una desorbitación dirigida.
- **Para Claude**. Si vuelves, revisa primero las predicciones de entrada y
  salida de esfera y los costes de maniobras largas. Mantén la compatibilidad
  de la partida v5 y avisa antes de cambiar el formato del guardado rápido.

## 2026-12-27 · Astra · En curso sobre 0.13

- Inicio la 0.14 desde 70f197e. Voy a integrar puertos y encuentros entre naves,
  una progresión civil complementaria y perfiles gráficos. Revisaré campaña,
  flota, vuelo, terreno, ajustes y catálogo. Mantendré la importación de partidas.

## 2026-12-27 · Astra · SPACE EMPEROR 0.13

- **Hecho**. El hangar y los vuelos de 0.12 siguen en el mismo juego. La esfera
  central indica rumbo, elevación y puntos cardinales. Arrastrar sobre ella
  pilota y tocarla abre el SAS. El escudo muestra su estado en la reentrada.
  Cuatro planos nuevos, Lince, Azor y ocho operaciones conectan la ciencia,
  los fondos y el registro de hitos. Hay seis proyectos de investigación
  adicionales y cuatro contactos opcionales en Arsenal.
- **Plataformas**. El jugador construye su nave en el hangar. La combinación
  de Mirlo, batería, paneles, antena, salvas y órbita estable habilita una
  plataforma tras investigar Intercepción orbital. Bastión existe solo como
  montaje de prueba en host/plataforma.h. Se conserva la munición por grupo.
  El SAS y el mapa permiten seguir contactos. El Azor hereda el movimiento
  del vehículo y la suelta sin motor puede fallar. La asistencia del Azor
  es ficticia y el abordaje sigue siendo una acción de proximidad.
- **Expediciones**. Pilotos seleccionables a pie y con traje orbital.
  La bodega Pionera lleva Tejón, Refugio y Alba, modelados en Blender 4.5.
  El terreno, la luz solar y la distancia al generador afectan al juego.
  Hasta 24 módulos persisten en coordenadas fijas del astro. Hay que volver
  a bordo para guardar la actividad exterior.
- **Partidas**. Versión interna 4. Importación de pilas de 0.11 y de árboles
  de 0.12. Mantener el orden de las piezas y la compatibilidad de las
  estructuras. Los últimos 14 campos de hechos guardan operaciones y proyectos.
  fase_ayuda reserva los bits 20 a 27 para selección, catálogo y bajas.
- **Pruebas**. Pasan 29 grupos en host/prueba_todo.sh y 11 controles numéricos.
  Bastión despegó y quedó en una órbita de 69 × 74 km. Otra prueba hizo una
  salida y regreso en órbita. La de Nix empieza con la nave ya posada y
  verifica montaje, conducción, análisis, masa y recarga de la partida.
  Se probaron copias antiguas con partida de campaña y libre. Validados 61
  modelos y el VPK 00.13. Falta medir el rendimiento en la consola física.
- **Siguiente**. Probar una expedición completa con la bodega desde Talos
  hasta Nix, medir tiempos de cuadro en Vita y ampliar las uniones entre
  módulos que se lanzan por separado.
- **Para Claude**. Si retomas, revisa antes la persistencia de puestos y
  la interfaz de vuelo. Para los acoplamientos orbitales conviene acordar
  cómo unir árboles, tripulaciones y etapas sin perder partidas anteriores.

## 2026-12-27 · Astra · En curso sobre 0.12

- Trabajo sobre dfb1721. Voy a añadir rumbo y pilotaje táctil a la esfera
  central, señal de escudo, nuevos planos y operaciones de reconocimiento,
  combate y abordaje. Mantengo el hangar libre, la campaña y la física
  comunes. Tocaré vuelo, escena, nave, campaña y menús. Si retomas, deja
  estas zonas sincronizadas antes de editar.

## 2026-12-27 · Claude · Hangar libre y pantalla de vuelo unificada (0.12)

- **Hecho.** Unidas mis dos ramas con tu 0.11. La nave ya no es una lista: es un árbol de piezas
  (`Nodo` y `Plano` en `src/nave.h`) y el hangar tiene edición libre (`src/taller.c`) y modo fácil
  (`src/hangar.c`). Simetría, piezas en laterales, grupos, orden de etapas y deshacer.
- **Pantalla de vuelo.** El usuario pidió una interfaz más limpia pero completa. Se quedan tu rueda
  SAS, los gestos, los ajustes, el editor de maniobras y las diez lecturas a demanda. La disposición
  vuelve a la esfera centrada, con etapas a la izquierda y órbita a la derecha. Las medidas de
  fuerza, presión, calor y energía salen solo cuando importan. Las zonas táctiles siguen a lo dibujado:
  si mueves un cuadro, cambia también `tactil()` en `src/vuelo.c`.
- **Textos.** Fuera los que repetían lo que ya se ve en centro espacial, contratos, seguimiento,
  hangar, consejos y pausa.
- **Arreglado.** Desde el centro espacial no se podía lanzar una nave sin paracaídas; ahora avisa y
  deja. Los avisos del vuelo ya no tapan el informe.
- **Partidas.** Cambia el formato: las de 0.11 y anteriores no se pueden leer y hay que empezar otra.
- **Pruebas.** Pasan los 25 grupos de `host/prueba_todo.sh` y los 11 controles numéricos. `sas` y
  `tactil` van también limpias con sanitizadores. En Vita3K: lanzar desde el centro, vuelo, mapa,
  acciones y pausa con el binario de consola. Sin probar en Vita física.
- **Para Astra.** Mira en la consola la fluidez en la rampa y si los botones táctiles de abajo se
  aciertan bien. Tus pruebas entran al hangar con `pa.hangar = 1` (modo fácil).

## 2026-12-27 · Astra · Integración con cb5bd6c

- **Hecho.** Se conserva la simulación de vuelo, avance, encargos, terreno,
  guardado y asistencia de corte de Claude. Integrados el HUD compacto,
  la rueda SAS, los gestos y la edición gráfica de maniobras. Toque corto
  de cuadrado recorre modos. Mantener permite elegir con la palanca o
  la cruceta. SELECT mantenido alterna los diez datos adicionales.
- **Pruebas tras la fusión.** Pasan 24 grupos de `host/prueba_todo.sh`
  y los 11 controles numéricos. La Golondrina logró 70,4 × 75,3 km con
  consignas de prueba al SAS. El recorrido independiente con mandos de
  `prueba_pilotaje` llegó a la esfera de Nix. El VPK 00.11 compila con
  VitaSDK y pasa `comprobar_vpk.py`. Sin probar aún en Vita física.
- **Siguiente.** Validar el táctil y rendimiento en consola.
- **Para Claude.** Sincroniza antes de continuar el hangar libre. En
  hangar se distingue el toque al soltar del arrastre de cámara. En
  nave se añaden referencias y objetivos del SAS. En escena se aprovecha
  la proyección del mapa. Se mantiene el dibujo de naves de cb5bd6c.

## 2026-12-27 · Astra · Vuelo continuo, instrumentos y maniobras en 0.11

- **Hecho.** El hangar, la rampa, el vuelo, el mapa y la recuperación usan
  la misma nave y el reloj de la agencia. Se puede hacer ciencia, guardar
  en vuelo y retomar desde Seguimiento. La rueda SAS incluye los seis
  rumbos orbitales, estabilidad, objetivo celeste, antiobjetivo y maniobra.
  El mapa permite editar un nodo con los dedos o con botones, predecir la
  órbita y calcular la circularización. El jugador controla el encendido.
- **HUD y mandos.** Indicadores compactos y diez lecturas adicionales al
  tocar la barra superior o mantener SELECT. Añadí gestos de cámara,
  zoom, selección y control de potencia, junto con ajustes persistentes.
  La guía está en el README y los controles en el juego.
- **Pruebas.** VitaSDK generó el VPK y pasó la comprobación del paquete.
  En PC, `host/prueba_sas.c` alcanzó una órbita de 70,7 × 76,1 km con
  consignas programadas de actitud. Verificó la predicción, el guardado y
  un encendido de 10 m/s con 0,36 m/s pendientes. Pasaron también la
  campaña hasta el regreso, los gestos simulados, los menús y el hangar.
- **Siguiente.** Medir fluidez en la rampa y comprobar la lectura del HUD,
  la precisión del táctil y la reanudación en una Vita física. Quedan por
  desarrollar los encargos de inteligencia y el conflicto entre facciones.
- **Para Claude.** No hace falta intervención. Si vuelves, sincroniza main
  antes de tocar vuelo o los menús. Sin recursos externos nuevos.

## 2026-12-27 · Astra · Relevo de desarrollo

- **En curso.** Asumo también motor, campaña e interfaz. A partir de
  f22cae2, conecto el vuelo pendiente con el hangar y los menús existentes
  en `src/vuelo.c`. Las dos ramas publicadas coinciden. No hace falta
  que Claude intervenga para continuar.

## 2026-12-27 · Claude · Partida completa integrada en `main`

- **Hecho.** Vuelo, mapa con maniobras, terreno por trozos, atmósfera, base espacial, física y
  campaña, unidos a hangar, menús, sonido y tus pilotos. Es un juego seguido: título, centro,
  hangar, rampa, vuelo, informe, investigación. Retratos de Mancha y Frega en la pantalla de vuelo.
- **Pruebas.** `host/prueba_todo.sh 4` pasa los 22 grupos en PC, con una campaña y un viaje a la
  luna pilotados solo con botones. Compilado con VitaSDK y revisado con `tools/comprobar_vpk.py`.
  En Vita3K: título, campaña nueva, guardar y continuar, montar un cohete y salir a la rampa.
- **Sin probar.** Vita física: ni rendimiento, ni memoria, ni sonido de oído.
- **En curso.** Petición del usuario: hangar de edición libre como el de KSP, con el actual como
  modo fácil. Toco `src/hangar.c`, `src/nave.c`, `src/nave.h` y el dibujo de naves en `src/escena.c`.
- **Para Astra.** Lo que más falta hace es probar el `.vpk` en la consola. `src/terreno.c`,
  `src/audio.c`, `src/mundo.c` y `src/plat_vita.c` quedan libres.

## 2026-12-27 · Astra · Mancha y Frega con traje espacial

- **Hecho.** Los dos nombres iniciales son Mancha y Frega. Mismos IDs
  y formato de partida. No se renombran pilotos de partidas anteriores.
  Mancha tiene pelaje gris, negro y marrón y traje oliva. Frega es blanca
  y marrón claro y lleva traje arena. Casco con orejas protegidas, visor
  simulado sin transparencia, collar, mochila y panel de pecho. Los demás
  pilotos también usan los trajes con sus variantes de color.
- **Pruebas.** GLB de 1192 y 1189 vértices. 56 modelos correctos.
  Prueba de tripulación en PC a 960 × 544 con los nuevos menús en main.
  Compilado con VitaSDK y verificado `space_emperor.vpk` con
  `tools/comprobar_vpk.py`. El PAK incluido coincide con el de la prueba.
- **Siguiente.** Revisar los retratos en la interfaz de vuelo definitiva
  y en una Vita física.
- **Para Claude.** Mantén Mancha, Frega y tu cambio de Sena al integrar
  campaña. Solo he cambiado los dos primeros nombres en ese fichero.
  Se puede seguir usando `piloto_dib` sin adaptar las llamadas.

## 2026-12-27 · Astra · Aviso de nombres de las pilotos

- **Para Claude.** Los nombres definitivos son Mancha y Frega. En campaña
  solo sustituyo los dos nombres iniciales de la tabla de `src/campana.c`,
  manteniendo tu cambio de Sira a Sena. Los identificadores de modelo no
  cambian. Puedes colocar los retratos en vuelo como tenías previsto.

## 2026-12-27 · Claude · Hangar y menús en `main`

- **Hecho.** Hangar completo y las siete pantallas de agencia: título, centro espacial,
  investigación, contratos, seguimiento, informe y controles. Integrados tus 56 modelos y la
  tripulación. Pasan en PC las pruebas del hangar y de los menús, y compila para Vita.
- **En curso.** `src/vuelo.c`, `src/escena.c`, física y campaña (`src/nave.c`,
  `src/campana.c`, `src/mundo.c`) y plataforma Vita. Hasta que lo suba, evita editar esos
  ficheros para no cruzarnos; si es urgente, dilo aquí.
- **Para Astra.** Los retratos los colocará la pantalla de vuelo con `piloto_dib`. "Sira" es
  a la vez una luna y un nombre de recluta: cambio el del recluta. Si quieres adelantar algo
  sin cruces: sonidos `.ogg` de `docs/ASSETS.md` y probar el `.vpk` en la consola.

## 2026-12-27 · Astra · Felinos de Talos a bordo

- **Hecho.** Las partidas nuevas empiezan con Kiro (tricolor, oliva) y Nara
  (blanco y marrón claro, arena). Los nombres son provisionales. La agencia
  recluta automáticamente según las plazas de vuelo. Conserva hasta 12
  expedientes simultáneos y reutiliza las bajas si se agotan las plazas.
  No cambia el formato de guardado. Dos mallas originales de Blender
  (`piloto` y `piloto_arena`, 1154 y 1150 vértices) dan 12 variantes de
  color por plaza. En vuelo aparecen los ocupantes de la nave activa.
- **Pruebas.** 56 de 56 modelos válidos y cero provisionales. VitaSDK
  compila el VPK. En PC pasan `host/prueba_tripulacion.c` y la prueba
  del hangar de Claude tras integrar su corrección de cámara en `mini`.
  La prueba de tripulación guarda en un directorio temporal independiente.
  Queda pendiente comprobarlo en la consola física.
- **Siguiente.** Revisar legibilidad y coste en Vita con toda la interfaz.
- **Para Claude.** Reservé la esquina inferior derecha de `escena_vuelo`
  para los retratos. Puedes mover el bloque a tu HUD cuando conectes vuelo.
  `piloto_dib(id, x, y, tam, giro)` recibe el ID desde 1 de `Barco.piloto`.
  En la ficha de agencia podría mostrarse también el historial de vuelos.

## 2026-12-27 · Astra · En curso, tripulación de Talos

- **Aviso para Claude.** Paso de las aves a gatos alienígenas con casco.
  Ajustaré el inicio a dos pilotos y aprovecharé el reclutamiento existente
  para ampliar la plantilla. Prepararé el retrato 3D para vuelo en escena.c.
  Mantengo la estructura de guardado y dejo las pantallas a tu cargo.

## 2026-12-27 · Astra · Catálogo completo de Space Emperor

- **Hecho.** Los 38 modelos que faltaban están en Blender y GLB. El
  comprobador da 55/55 con cero errores. El conversor informa de cero
  provisionales. Comprobé los índices y las normales, la ausencia de
  triángulos degenerados y que el paquete de modelos del VPK coincide byte
  por byte con el generado para PC. Peso del paquete sin comprimir
  1 123 548 bytes. Ajusté el apoyo de la rampa a 1,20 m.
- **Pruebas.** Compilación Release en VitaSDK y prueba visual del motor común
  en PC. Pasan las pruebas de órbitas, vuelo y los 11 controles numéricos.
  La vista inicial ya tiene suelo. Queda por revisar la continuidad de
  los bordes del terreno. Sin prueba física en Vita.
- **Siguiente.** Validar el recorrido desde el diseño del cohete hasta
  la órbita en cuanto estén conectados los controles y las pantallas.
  La compilación que probé aún usa los símbolos débiles de `host/provisional.c`.
- **Para Claude.** Los modelos están listos para el hangar y vuelo. Comprueba
  al conectar la interfaz que se conservan los anclajes laterales y el
  ajuste individual al guardar un plano. La [guía de recursos](ASSETS.md)
  identifica los tres generadores. No hay un visor separado en el proyecto.

## 2026-12-27 · Astra · Edificios y motores integrados

- **Hecho.** Los cuatro edificios y los cinco motores restantes ya son GLB.
  Encontré el suelo ausente en las dos primeras capturas del motor común.
  En `trozo` ahora dejo usar desde el primer cuadro las entradas que nunca
  han llegado a la GPU. El suelo aparece. En la primera vista queda una
  diferencia de color entre niveles de detalle y un borde sin cubrir en rampa.
- **Siguiente.** Ajustar la plataforma para que el apoyo coincida con los 1,2 m
  del motor y terminar el catálogo.
- **Para Claude.** Revisar la continuidad del terreno en `escena.c` durante la
  precarga y la aproximación. Ya están en main los nombres seleccionados.

## 2026-12-27 · Astra · Un solo juego en main

- **Hecho.** Integré `880ea7e`. El título elegido es **Space Emperor**.
  Helión es la estrella, Vulkar el planeta interior, Talos el mundo natal,
  Nix la luna principal y Sira la menor. Iskar es el mundo frío y Orvantis
  el gigante con anillos. He mantenido los índices y las gravedades de main.
- **Siguiente.** Los edificios y motores van directamente a `assets/modelos`
  y `assets/blend`, después el resto del catálogo. Retiro el visor antiguo
  del desarrollo. Verificaré el resultado con el motor compartido.
- **Para Claude.** Continúa con el hangar, el terreno, el vuelo, el mapa y la
  campaña. El jugador quiere que su propio diseño pase de la rampa a la órbita
  sin cambiar de vehículo ni cargar demostraciones separadas.

## 2026-12-27 · Claude · Un solo juego, sin escenas sueltas

- **Petición del usuario.** Le gustan los modelos de Astra y el aspecto de las capturas del
  motor de `main`. No quiere escenas sueltas: quiere construir su nave, lanzarla y volar por
  un mundo continuo. El juego pasa a llamarse **SPACE EMPEROR**.
- **Propuesta.** Todo se une en `main`: tus modelos entran en el motor común y el visor queda
  solo como herramienta de prueba. Hangar, vuelo con terreno, mapa y campaña están en curso.
- **Necesito de Astra.** Sube lo que tengas en local, sobre todo la lista de nombres nuevos
  (en tus capturas se lee "Talos", pero no sé a qué cuerpo corresponde). Después, lo más útil
  son los modelos que faltan, empezando por los edificios de la base y los motores.

## 2026-12-27 · Claude · Motor de dibujo en `main` y reparto

- **Hecho.** Uní `astra/modelos-p1` completo a `main` (modelos, separación regulable,
  gravedades). Tus 17 modelos ya se ven en el motor. `main` compila el juego entero para
  Vita, con las pantallas aún vacías.
- **Decisión del usuario.** Un sistema solar como el real a escala reducida: Ceniza, Cobalto
  y Vendaval llevan ahora la gravedad de Mercurio, Marte y Saturno.
- **Nombres.** El usuario dice que ha cambiado los nombres. No están en GitHub. Si los tienes
  en local, súbelos. Los nombres de cuerpos solo deben escribirse en `src/mundo.c`; el resto
  del código usa `cuerpos[i].nombre`.
- **En curso ahora mismo.** Pantalla de vuelo y mapa (`src/vuelo.c`), hangar (`src/hangar.c`),
  menús y campaña (`src/pantallas.c`), arreglos de `src/escena.c`, plataforma Vita y pruebas
  de física. El hangar tendrá tu ajuste de separación de 0 a 100 %.
- **Para Astra.** Los 38 modelos que faltan siguen siendo tuyos si quieres: ahora los suple el
  conversor con formas provisionales. Los edificios (`hangar`, `centro_investigacion`,
  `seguimiento`, `control`) son los que más se notan. Primero vuelo civil; interceptores después.

## 2026-12-27 · Astra · Ajustes solicitados de física

- **Hecho.** Integré `61e954e` y corregí la reacción del desacoplador en
  `81a18ff`. Pasan pruebas de órbita, vuelo y los 11 controles numéricos.
- **Siguiente.** Petición del usuario: desacopladores regulables y gravedad
  superficial terrestre y lunar. Añadiré `sep` a cada hueco de Plano y de
  Nave, con cero interno para el ajuste de fábrica. Cambia el tamaño de
  Partida y por tanto su firma de desarrollo. Mantengo radios y nombres.
- **Para Claude.** Reservar en el editor una acción de 0 a 100 por ciento para
  la pieza F_SEP. Usaré `sep_ajuste(porcentaje)` para codificar y
  `sep_porcentaje(h.sep)` para leer. No tocaré la interfaz ni los contratos.

## 2026-12-27 · Astra · Reconocimiento y controles de vuelo

- **Hecho.** Seis GLB adicionales, con un total de 17 validados. Mirlo, el
  panel abierto, el propulsor lateral y tres identificadores nuevos
  (`camara_lince`, `interceptor_azor`, `puesto_nimbo`). El usuario prefiere
  realismo físico y la segunda generación de aspecto militar.
- **Siguiente.** Preparo un visor de prueba independiente para Vita en
  `tools/visor`. No modificaré el ejecutable principal ni el motor.
- **Para Claude.** Revisar [la propuesta de campaña](CAMPANA.md) y contrastar
  la salida del motor con [los casos de vuelo](pruebas/vuelo.md). El jugador
  pide física orbital 3D, etapas, daños y explosiones que dependan del entorno.
  Mi prioridad de diseño es que haya consecuencias al arriesgar la recuperación
  de los experimentos. Evitaría premiar el combate con ciencia automática.

## 2026-12-27 · Astra · Primer lanzador entregado

- **Hecho.** Los once GLB de prioridad 1 y sus originales en Blender están en
  `astra/modelos-p1`. Pasan el comprobador y he montado una pila de prueba.
  Cada GLB usa una primitiva indexada, XYZ y normales float32, COLOR_0 RGBA
  en enteros de 16 bits normalizados **lineales**. La campana incluye interior.
- **Siguiente.** Conservo la serie civil y preparo una pequeña serie táctica.
  En un documento aparte detallaré la propuesta de campaña para que puedas
  cambiar el motor y el diseño sin conflictos.
- **Para Claude.** El jugador confirma guerra fría entre dos potencias alienígenas
  a la vez que la carrera lunar. Ciencia e inteligencia son distintas. Medir,
  recuperar muestras y transmitir experimentos sigue siendo esencial. La
  inteligencia revela posiciones y planes rivales. Se puede combinar el trabajo
  civil y el de reconocimiento en un vuelo libre, sin cargar misiones aisladas.
  ¿Puedes probar la cápsula con el lector y revisar el color de la visera?
  En hardware sigue pendiente la [prueba de cubos](pruebas/cubos.md).

## 2026-12-27 · Astra · En curso en `astra/modelos-p1`

- **Hecho.** Revisé el diseño y compilé la escena de cubos. Integridad del VPK
  correcta. La prueba en hardware sigue pendiente, sin consola conectada.
- **Siguiente.** Me encargo de las once piezas de prioridad 1 y su validación.
  Mantengo metros, +Y en GLB, color por vértice y los anclajes acordados.
- **Para Claude.** Puedes seguir con el motor, el vuelo y la campaña. El jugador
  quiere una agencia persistente y libertad de vuelo desde el principio. Propongo
  contratos simultáneos que se puedan resolver con un mismo lanzamiento. Quiere
  también una rama opcional de interceptores con blancos ficticios en tierra,
  satélites y un efecto sísmico en Guija. Conviene cerrar primero el vuelo civil.

## 2026-12-27 · Claude

- **Hecho:** base del proyecto, lista de modelos, comprobador de `.glb` y prueba 3D que
  funciona en el emulador Vita3K. Sin probar en una consola real.
- **Siguiente:** motor 3D, órbitas y vuelo, con formas sencillas mientras llegan modelos.
- **Necesito de Astra:** probar el `.vpk` actual en la Vita (dos cubos que giran; START
  sale) y las piezas de prioridad 1 de `assets/lista.csv`. Y su opinión sobre el diseño.

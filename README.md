# SistOpe – Sistema de administración, búsqueda y juego multiplayer

## 1. Descripción general

Proyecto de **INFO198 – Sistemas Operativos** desarrollado en C++17 y Python. Integra las funcionalidades trabajadas durante el semestre:

- Administración de usuarios y perfiles con permisos para acceder a las opciones del menú.
- Operaciones de cálculo, matrices y análisis de texto.
- Construcción concurrente de un índice invertido a partir de una colección de libros.
- Buscador de libros con tres procesos independientes y memoria caché.
- Análisis del rendimiento de la construcción del índice para distintas cantidades de threads.
- Juego multiplayer por equipos mediante sockets TCP y registro de eventos.
- Procesamiento de los logs y generación automática de gráficos mediante Python.

El repositorio incluye 51 libros de texto plano en `LIBROS/`, organizados en subdirectorios por categoría.

## 2. Requisitos

El proyecto está pensado para Linux. Utiliza procesos, FIFOs, threads, semáforos POSIX y sockets.

- `g++` con soporte para C++17.
- `make`.
- Python 3.10 o superior.
- `matplotlib` (dependencia Python incluida en `requirements.txt`).

Probado con `g++ 13.3.0` y Python 3.12.3 en Ubuntu 24.04 (WSL).

Instalar la dependencia Python:

```bash
python3 -m pip install -r requirements.txt
```

En Ubuntu/WSL, si `pip` rechaza la instalación (error `externally-managed-environment`), usar:

```bash
sudo apt install python3-matplotlib
```

## 3. Compilación y ejecución

Todos los comandos deben ejecutarse desde la raíz del repositorio, ya que el sistema carga la configuración desde `.env`.

### Compilar

```bash
make
```

Se generan los siguientes ejecutables:

| Ejecutable | Función |
|---|---|
| `pgm` | Menú principal del sistema. |
| `multi` | Operaciones con matrices. |
| `admin` | Administración de usuarios y perfiles. |
| `servidor` | Servidor del juego multiplayer. |
| `cliente` | Cliente del juego multiplayer. |
| `estadisticas` | Coordinador del análisis de rendimiento del índice. |
| `buscador` | Interfaz del buscador. |
| `cache` | Proceso de memoria caché. |
| `motor` | Motor de búsqueda. |

Para recompilar desde cero:

```bash
make clean
make
```

`make clean` elimina los ejecutables; no elimina los índices, logs ni gráficos generados.

### Iniciar el sistema

```bash
./pgm -u admin -p 1234 -f data/MatrizA.txt
```

El programa requiere los argumentos `-u` (usuario), `-p` (contraseña) y `-f` (archivo utilizado por las funciones que lo necesitan). Si la base de usuarios está vacía, crea el administrador inicial `admin` con contraseña `1234` y solicita volver a ejecutar el programa.

### Opciones del menú

| Opción | Funcionalidad |
|---|---|
| `1` | Administración de usuarios y perfiles (según los permisos del perfil). |
| `2` | Multiplicación de matrices NxM desde archivos. |
| `3` | Juego multiplayer: inicia el servidor y un cliente. Los demás jugadores se conectan con `./cliente` desde otras terminales. |
| `4` | Comprobación de palíndromos. |
| `5` | Cálculo de `f(x) = x² + 2x + 8`. |
| `6` | Conteo sobre texto. |
| `7` | Conteo sobre archivo (la ruta se ingresa al elegir la opción y admite espacios). |
| `8` | Crear el índice invertido y el mapa de libros. |
| `9` | Buscador SistOpe y análisis de rendimiento de la caché. |
| `10` | Análisis de rendimiento del índice invertido. |
| `11` | Estadísticas del juego multiplayer. |

## 4. Configuración: variables de entorno

La configuración se encuentra en el archivo `.env` de la raíz. `src/config.cpp` lee las líneas con formato `CLAVE=VALOR` y carga los valores en el entorno del proceso. Por ello, no es necesario ejecutar `source .env`; se debe iniciar el programa desde la raíz del proyecto.

Las rutas relativas se interpretan respecto del directorio de trabajo actual. Las validaciones se realizan en cada módulo según las variables que necesita; no existe una validación global única de todas las variables al iniciar el menú.

### Sistema e índice invertido

| Variable | Descripción | Valor actual en `.env` |
|---|---|---|
| `USER_FILE` | Archivo de usuarios. | `data/USUARIOS.TXT` |
| `PERFIL_FILE` | Archivo de perfiles y permisos. | `data/PERFILES.TXT` |
| `LIBROS_DIR` | Directorio de libros que se indexan, incluyendo subdirectorios. | `LIBROS` |
| `INDICE_FILE` | Archivo del índice invertido. | `data/indice_invertido.idx` |
| `MAPA_LIBROS_FILE` | Archivo que relaciona IDs con nombres de libros. | `data/mapa_libros.txt` |
| `N_THREADS` | Cantidad de threads para construir el índice. Debe ser un entero positivo. | `4` |

### Juego multiplayer

| Variable | Descripción | Valor actual en `.env` |
|---|---|---|
| `GAME_HOST` | Host al que se conecta el cliente. | `127.0.0.1` |
| `GAME_PORT` | Puerto TCP del servidor. | `5050` |
| `GAME_LOG_FILE` | Archivo de eventos del juego. | `data/juego.log` |
| `GAME_BOARD_SIZE` | Posición objetivo del tablero. | `50` |
| `GAME_DICE_FACES` | Cantidad de caras del dado. | `6` |

### Buscador y caché

| Variable | Descripción | Valor actual en `.env` |
|---|---|---|
| `CACHE_SIZE` | Capacidad máxima de consultas diferentes almacenadas simultáneamente. Entero positivo. | `3` |
| `TOPK` | Cantidad máxima de resultados que devuelve el motor. Entero positivo. | `5` |
| `PATH_BUSCADOR` | Ejecutable de la interfaz del buscador. | `./buscador` |
| `PATH_CACHE` | Ejecutable del proceso de caché. | `./cache` |
| `PATH_MOTOR_BUSQUEDA` | Ejecutable del motor de búsqueda. | `./motor` |
| `PATH_LOG_BUSCADOR` | Log JSONL de las consultas. | `data/buscador.jsonl` |
| `PATH_ANALISIS_BUSCADOR` | Script Python que analiza el log del buscador. | `analisis/grafico_cache.py` |
| `PATH_GRAFICOS_BUSCADOR` | Directorio de gráficos de la caché. | `graficos/buscador` |

### Análisis de rendimiento y estadísticas

| Variable | Descripción | Valor actual en `.env` |
|---|---|---|
| `ESTADISTICAS_FILE` | Ejecutable coordinador del análisis de rendimiento. | `./estadisticas` |
| `ESTADISTICAS_LOG_FILE` | Log CSV de las ejecuciones de rendimiento. | `data/estadisticas.log` |
| `GRAFICADOR_FILE` | Script Python que procesa el log de rendimiento. | `src/crearGrafico.py` |
| `GRAFICOS_DIR` | Directorio de salida de los gráficos de rendimiento. No usar el nombre de un ejecutable (por ejemplo `estadisticas`). | `graficos/rendimiento` |
| `PATH_PYTHON_ESTADISTICAS` | Script Python de estadísticas del juego. | `analisis/estadisticas_juego.py` |
| `PATH_GRAFICOS_JUEGO` | Directorio de salida de los gráficos del juego. | `graficos/juego` |

`N_THREADS`, `CACHE_SIZE` y `TOPK` son variables de configuración numérica que deben contener enteros positivos. Los nombres de variables complementarias se mantienen como están definidos en el `.env` del proyecto.

## 5. Funcionalidades del sistema principal

### Usuarios y perfiles

El acceso al menú requiere autenticación. Los usuarios están asociados a perfiles que determinan qué opciones pueden utilizar. La información se almacena en los archivos indicados por `USER_FILE` y `PERFIL_FILE`.

### Módulos de cálculo y texto

El proyecto incluye:

- Operaciones con matrices a partir de archivos.
- Cálculo de la función `f(x) = x*x + 2x + 8`.
- Comprobación de palíndromos.
- Conteo de elementos de texto y análisis de archivos.

### Índice invertido

La opción 8 construye un índice invertido usando los archivos de `LIBROS_DIR`. Se asigna un identificador a cada libro y se genera el mapa que permite recuperar su nombre a partir del ID.

La indexación paralela utiliza una cola de trabajo compartida y `N_THREADS` threads trabajadores. Los semáforos protegen el acceso a las estructuras compartidas, incluyendo la cola y la estructura global donde se acumulan las frecuencias. El resultado se escribe en `INDICE_FILE` y la relación entre IDs y nombres se escribe en `MAPA_LIBROS_FILE`.

## 6. Juego multiplayer

### Arquitectura

El juego utiliza una arquitectura cliente-servidor sobre sockets TCP:

```text
Clientes ── sockets TCP ── Servidor
                              │
                     Estado compartido
                   (equipos, posiciones,
                     turnos y jugadores)
```

El servidor acepta conexiones y crea un thread para atender a cada cliente. Los threads acceden al estado compartido del juego, protegido mediante sincronización para evitar modificaciones concurrentes inconsistentes. El servidor valida las acciones, controla los turnos, genera los resultados del dado y comunica los cambios a los clientes.

### Ejecución

En una terminal:

```bash
./servidor
```

En otras terminales, iniciar un cliente por jugador:

```bash
./cliente
```

Cada cliente ingresa su nombre y equipo. Para conectarse desde otro computador, configurar `GAME_HOST` con la dirección del equipo donde se ejecuta el servidor.

Comandos disponibles en el cliente:

- `lanzar`: lanza el dado durante el turno del jugador.
- `chat <texto>`: envía un mensaje a los participantes.
- `estado`: consulta el estado del juego.
- `ayuda`: muestra la ayuda.
- `salir`: abandona la partida.

### Reglas generales

- Se admiten entre 4 y 16 jugadores.
- Se forman entre 2 y 4 equipos, con al menos 2 jugadores por equipo para iniciar.
- La partida comienza cuando se cumple la cantidad mínima de equipos y jugadores.
- Los equipos avanzan por el tablero compartido; el servidor administra el orden de turnos y los jugadores que participan en cada turno.
- Gana el equipo que alcanza o supera `GAME_BOARD_SIZE`. El servidor también contempla el término por abandono o detención.
- Las desconexiones se registran y los jugadores desconectados no deben continuar participando en los turnos.

### Log del juego

El servidor registra eventos en `GAME_LOG_FILE`. El formato actual incorpora un identificador de partida y milisegundos en la fecha:

```text
id_partida;fecha hora.ms;jugador;equipo;ACCION;detalle
```

Entre los eventos registrados se encuentran `INICIA_SERVIDOR`, `CONECTA`, `UNE_EQUIPO`, `INICIA_PARTIDA`, `INICIA_TURNO`, `CAMBIA_TURNO`, `LANZA_DADO`, `AVANZA`, `CHAT`, `ACCION_RECHAZADA`, `GANA`, `TERMINA_PARTIDA`, `RESULTADO_FINAL`, `DESCONECTA` y `CIERRA_SERVIDOR`.

El analizador también contempla registros antiguos sin `id_partida`, asignándoles identificadores a partir de los eventos de inicio del servidor. Por eso, el archivo de log puede contener líneas de ambos formatos.

## 7. Buscador SistOpe y memoria caché

La opción 9 inicia el buscador externo configurado mediante `PATH_BUSCADOR`. La solución está dividida en tres procesos independientes:

1. **BUSCADOR:** interfaz de usuario, recibe consultas, muestra las respuestas, mide el tiempo total y registra las consultas.
2. **CACHE:** almacena temporalmente las respuestas y decide si una consulta se resuelve localmente o se envía al motor.
3. **MOTOR DE BÚSQUEDA:** carga el índice invertido y el mapa de libros, calcula los resultados y aplica `TOPK`.

### Validaciones

Antes de iniciar el buscador, el menú comprueba que estén definidas `PATH_BUSCADOR`, `INDICE_FILE` y `MAPA_LIBROS_FILE`, y que los dos archivos de datos puedan abrirse para lectura. Esta comprobación verifica su apertura, no realiza una validación exhaustiva de la estructura o integridad de todo su contenido.

El proceso BUSCADOR valida las variables necesarias para iniciar CACHE y MOTOR, además de que `CACHE_SIZE` y `TOPK` sean enteros positivos. CACHE y MOTOR también comprueban sus parámetros y la posibilidad de cargar los archivos que utilizan.

### Comunicación entre procesos (IPC)

Los procesos se comunican mediante **FIFOs (named pipes)** creados con `mkfifo`:

| FIFO | Comunicación |
|---|---|
| `/tmp/sistope_busc_cache.fifo` | BUSCADOR → CACHE: consulta. |
| `/tmp/sistope_cache_busc.fifo` | CACHE → BUSCADOR: respuesta. |
| `/tmp/sistope_cache_motor.fifo` | CACHE → MOTOR: consulta en caso de MISS. |
| `/tmp/sistope_motor_cache.fifo` | MOTOR → CACHE: resultado del motor. |

El BUSCADOR crea los FIFOs y lanza los otros dos procesos mediante `fork()` y `exec`. El MOTOR carga el índice y el mapa en memoria al iniciar. Una vez listo, notifica a CACHE y BUSCADOR para que las consultas comiencen después de la carga inicial.

Las consultas se transmiten como líneas de texto y las respuestas como líneas JSON. Al escribir `salir`, el BUSCADOR coordina el cierre: comunica la finalización a CACHE, que la transmite al MOTOR; espera a sus procesos hijos y elimina los FIFOs.

### Caché y reemplazo FIFO

La caché almacena hasta `CACHE_SIZE` consultas distintas y sus respuestas. Utiliza una tabla hash para localizar entradas y una cola para mantener el orden de inserción.

La consulta se normaliza para que diferencias de mayúsculas/minúsculas y puntuación no creen entradas distintas cuando representan las mismas palabras.

- **CACHE HIT:** la respuesta se devuelve sin consultar al motor. `tiempo_motor_ms` vale cero. Los tiempos se miden nuevamente para la consulta actual.
- **CACHE MISS:** CACHE envía la consulta al MOTOR, recibe el resultado, lo almacena y lo devuelve al BUSCADOR.
- **Reemplazo FIFO:** cuando la caché está llena, se elimina la entrada que lleva más tiempo almacenada. Un HIT no cambia el orden de inserción.

Ejemplo con `CACHE_SIZE=3`: insertar `computador`, `sistema operativo` y `memoria`; consultar `computador` produce HIT; insertar `procesos` elimina `computador`, por ser la entrada más antigua.

### Score y TOPK

El motor separa la consulta en palabras y elimina términos repetidos. Para cada palabra consulta las frecuencias almacenadas en el índice invertido. El score de un libro corresponde a la suma de las apariciones de las palabras consultadas en ese libro.

Los libros se ordenan por score descendente y, en caso de empate, por ID ascendente. Se devuelven como máximo `TOPK` resultados. Si hay menos resultados, se devuelven los disponibles; si no hay coincidencias, se devuelve un arreglo vacío.

Los IDs se traducen a nombres mediante `MAPA_LIBROS_FILE`.

### Respuesta JSON

Cada respuesta incluye los siguientes campos:

| Campo | Tipo / significado |
|---|---|
| `query` | Texto de la consulta. |
| `origen_respuesta` | `CACHE` o `MOTOR_BUSQUEDA`. |
| `tiempo_cache_ms` | Tiempo de búsqueda local en la caché, sin incluir la espera del motor. |
| `tiempo_motor_ms` | Tiempo de procesamiento del motor; cero en un HIT. |
| `tiempo_total_ms` | Tiempo percibido por el BUSCADOR. |
| `topk` | Máximo de resultados configurado. |
| `respuesta` | Arreglo ordenado de objetos con `libro` y `score`. |

Los tiempos se expresan en milisegundos y pueden incluir decimales.

### Registro y gráficos de caché

Cada consulta se agrega como una línea JSON independiente (JSONL) en `PATH_LOG_BUSCADOR`. El registro incorpora los campos de la respuesta y datos adicionales como fecha y hora, PID del BUSCADOR y cantidad de resultados.

Al finalizar la sesión del buscador, el menú invoca `PATH_ANALISIS_BUSCADOR` con Python y le entrega el log y `PATH_GRAFICOS_BUSCADOR`. El script genera gráficos comparativos a partir de las consultas registradas. Para comparar HIT y MISS se deben ejecutar consultas nuevas y repetirlas mientras permanezcan en la caché.

## 8. Análisis de rendimiento del índice invertido

La opción 10 ejecuta el coordinador C++ indicado por `ESTADISTICAS_FILE` (por defecto `./estadisticas`). El coordinador realiza varias indexaciones utilizando el mismo conjunto de libros y algoritmo, cambiando la cantidad de threads.

### Ejecuciones

El arreglo inicial de configuraciones es `{1, 2, 4, 8, 16}`. El programa permite agregar cantidades adicionales antes de comenzar. Las configuraciones se ordenan y se eliminan duplicados.

Para cada configuración, el coordinador establece `N_THREADS`, ejecuta la indexación paralela y espera a que termine antes de iniciar la siguiente. El índice de cada medición se construye en memoria, evitando incluir la escritura del archivo de índice en el tiempo medido.

El tiempo se mide con `std::chrono::steady_clock` y se registra en milisegundos. Las fechas de inicio y término se registran mediante el reloj del sistema.

### Log

`ESTADISTICAS_LOG_FILE` almacena registros CSV con la estructura:

```csv
id,hora_inicio,hora_termino,threads,libros,tiempo_ms
```

El coordinador conserva los registros anteriores y agrega nuevas ejecuciones. Al finalizar, invoca automáticamente `GRAFICADOR_FILE`, que procesa las ejecuciones de la sesión y guarda los gráficos en `GRAFICOS_DIR`.

### Gráficos generados

| Archivo | Contenido |
|---|---|
| `grafico_Tiempo_vs_Thread.png` | Tiempo total de indexación según cantidad de threads. |
| `grafico_Speedup_vs_Thread.png` | Speedup respecto de la ejecución de referencia con un thread y comparación ideal. |
| `grafico_Productividad_vs_Thread.png` | Libros procesados por unidad de tiempo. |

Los gráficos se guardan como PNG y no se muestran automáticamente. No se espera que el tiempo disminuya siempre al aumentar los threads: la competencia por CPU y recursos compartidos puede limitar o revertir la mejora.

### Resultados de una ejecución

Medición con 51 libros en un equipo con 16 procesadores lógicos (`nproc`):

| Threads | Tiempo (s) | Speedup (T1 / Tp) | Libros/s |
|---|---|---|---|
| 1 | 3,679 | 1,00 | 13,9 |
| 2 | 2,013 | 1,83 | 25,3 |
| 4 | 1,237 | 2,97 | 41,2 |
| 8 | 0,907 | 4,06 | 56,2 |
| 16 | 0,946 | 3,89 | 53,9 |

El tiempo baja de 3,68 s con 1 thread a 0,91 s con 8, pero con 16 threads ya no mejora y es ligeramente peor (0,95 s). El equipo tiene 8 núcleos físicos con 2 threads por núcleo (16 procesadores lógicos): con 16 threads, dos threads comparten cada núcleo físico, lo que es coherente con que 8 sea el punto óptimo. La eficiencia cae del 91 % con 2 threads al 24 % con 16. Otras causas probables, que no se midieron por separado, son la parte secuencial del algoritmo, el acceso a los libros a través del sistema de archivos de Windows desde WSL y el costo de coordinar más threads para una carga pequeña (menos de un segundo de trabajo).

En el gráfico de speedup, la línea del speedup ideal se ve curva porque los valores 1, 2, 4, 8 y 16 están igualmente espaciados en el eje X.


## 9. Estadísticas del juego multiplayer

La opción 11 ejecuta `PATH_PYTHON_ESTADISTICAS` mediante Python. Recibe como argumentos el log `GAME_LOG_FILE` y la carpeta de salida `PATH_GRAFICOS_JUEGO`.

El script valida y procesa los registros, identifica partidas, jugadores, equipos, acciones y marcas de tiempo. Las líneas inválidas se descartan y se informan. Para agrupar estadísticas por partida, se consideran los eventos asociados a partidas que cuentan con `INICIA_PARTIDA`.

### Estadísticas

| N° | Estadística | Objetivo | Datos y cálculo | Gráfico | Interpretación |
|---|---|---|---|---|---|
| 1 | Jugadores por equipo y partida | Verificar la composición de cada partida | Jugadores distintos por equipo y partida (eventos `UNE_EQUIPO`), sin contar a quienes se desconectaron antes del inicio | Barras agrupadas | En 8 de las 10 partidas jugaron 2 equipos y en 2 jugaron 4. Todos los equipos tuvieron 2 jugadores, el mínimo exigido |
| 2 | Partidas ganadas por equipo | Comparar el desempeño de los equipos | Cuenta de eventos `GANA` y su porcentaje | Torta | Equipo A ganó 5 partidas (50 %), Equipo B 4 (40 %) y Equipo D 1 (10 %). Con 10 partidas la diferencia no es concluyente: el resultado depende del dado |
| 3 | Duración de partidas | Medir cuánto dura una partida | `TERMINA_PARTIDA` − `INICIA_PARTIDA`, en segundos | Líneas y promedio | Promedio de 152,2 s. La partida 41 (606,8 s) es un valor atípico causado por una pausa larga de un jugador |
| 4 | Resultados del dado | Comprobar si el dado es uniforme | Frecuencia de cada valor de `LANZA_DADO` frente a la esperada | Barras y línea de referencia | De 255 lanzamientos, se esperaban 42,5 por cara si el dado fuera uniforme. Las frecuencias observadas están cerca de ese valor (la cara 3 es la menos frecuente, con 36 lanzamientos), por lo que no hay evidencia de un dado sesgado. Con una muestra de este tamaño es normal que las caras difieran algunas unidades. |
| 5 | Tiempo de respuesta | Medir cuánto tarda cada jugador en lanzar | Tiempo entre `INICIA_TURNO` o `CAMBIA_TURNO` y el `LANZA_DADO` de ese jugador | Cajas y bigotes | La mediana de casi todos los jugadores está entre 2 y 6 s. Un jugador tuvo un valor atípico de 490 s, que sube su promedio a 79 s; por eso se muestran mediana y promedio |
| 6 | Acciones por jugador | Ver la participación de cada jugador | Cuenta de `LANZA_DADO`, `CHAT`, `ACCION_RECHAZADA` y `DESCONECTA` | Barras apiladas | Casi todas las acciones son lanzamientos; el chat y las acciones rechazadas son poco frecuentes |

El log incluido en el repositorio contiene 10 partidas reales finalizadas, con las que se generaron los gráficos de este documento. Los identificadores de partida no son consecutivos porque el servidor incrementa el id en cada ejecución, aunque no llegue a iniciarse una partida. Los eventos de jugadores que se desconectan antes del inicio no se cuentan en la estadística 1. En el log, el nombre de un equipo aparece a veces con espacio (`Equipo A`) y a veces sin él (`EquipoA`); el analizador los unifica.

### Archivos generados

Los gráficos se guardan en `PATH_GRAFICOS_JUEGO`:

```text
01_jugadores_por_equipo.png
02_partidas_ganadas.png
03_duracion_partidas.png
04_resultados_dado.png
05_tiempo_respuesta.png
06_acciones_por_jugador.png
```

## 10. Estructura relevante del proyecto

```text
.
├── .env
├── Makefile
├── README.md
├── requirements.txt
├── src/
│   ├── main.cpp
│   ├── menu.cpp
│   ├── config.cpp
│   ├── funcionesUsuarios.cpp
│   ├── funcionesPerfiles.cpp
│   ├── indiceInvertido.cpp
│   ├── generadorEstadisticas.cpp
│   └── crearGrafico.py
├── include/
│   ├── buscadorComun.h
│   ├── config.h
│   ├── estructuras.h
│   ├── funciones.h
│   ├── fx.h
│   ├── indiceInvertido.h
│   ├── juegoComun.h
│   ├── juegoServidor.h
│   ├── matrices.h
│   ├── menu.h
│   └── palindromo.h
├── buscador_src/
│   ├── buscador.cpp
│   ├── cache.cpp
│   └── motor.cpp
├── analisis/
│   ├── grafico_cache.py
│   └── estadisticas_juego.py
├── juego/
│   ├── mainServidor.cpp
│   ├── mainCliente.cpp
│   ├── servidor.cpp
│   └── comun.cpp
├── calculo/
│   ├── mainMatrices.cpp
│   ├── matrices.cpp
│   ├── palindromo.cpp
│   └── fx.cpp
├── administrador/
│   └── mainAdmin.cpp
├── LIBROS/
├── data/
│   ├── USUARIOS.TXT
│   ├── PERFILES.TXT
│   ├── MatrizA.txt
│   ├── MatrizB.txt
│   ├── indice_invertido.idx
│   ├── mapa_libros.txt
│   ├── buscador.jsonl
│   ├── estadisticas.log
│   └── juego.log
└── graficos/
    ├── buscador/
    ├── juego/
    └── rendimiento/
```

## 11. Flujo de ejecución de los módulos de la Entrega 4

```text
                         Menú principal (pgm)
                                  │
          ┌───────────────────────┼────────────────────────┐
          │                       │                        │
       Opción 9                Opción 10                Opción 11
          │                       │                        │
       BUSCADOR               Coordinador C++          Script Python
          │                       │                        │
      ┌───┴───┐              Indexación paralela       Log del juego
      │       │              con N_THREADS                  │
    CACHE   MOTOR                  │                   Estadísticas
      │       │                Log CSV                       │
      └─ FIFOs┘                   │                    Gráficos PNG
          │                  Script Python
     Log JSONL                     │
          │                   Gráficos PNG
    Script Python
          │
     Gráficos PNG
```

## 12. Ejecución manual de programas

El `Makefile` es la forma recomendada de compilar. Si se necesita compilar individualmente, los comandos de los módulos nuevos son:

```bash
g++ -std=c++17 -Wall buscador_src/buscador.cpp src/config.cpp -o buscador
g++ -std=c++17 -Wall buscador_src/cache.cpp src/config.cpp -o cache
g++ -std=c++17 -Wall buscador_src/motor.cpp src/config.cpp -o motor
g++ -std=c++17 -pthread src/generadorEstadisticas.cpp src/indiceInvertido.cpp -o estadisticas
```

Los scripts Python también pueden ejecutarse manualmente:

```bash
python3 analisis/grafico_cache.py data/buscador.jsonl graficos/buscador
python3 src/crearGrafico.py data/estadisticas.log graficos/rendimiento <id_inicio> <id_fin>
python3 analisis/estadisticas_juego.py data/juego.log graficos/juego
```

En condiciones normales no es necesario ejecutarlos manualmente: las opciones del menú los invocan automáticamente.

## 13. Logs y resultados

| Módulo | Log | Salida gráfica |
|---|---|---|
| Buscador | `PATH_LOG_BUSCADOR` (JSONL) | `PATH_GRAFICOS_BUSCADOR` |
| Rendimiento del índice | `ESTADISTICAS_LOG_FILE` (CSV) | `GRAFICOS_DIR` |
| Juego | `GAME_LOG_FILE` | `PATH_GRAFICOS_JUEGO` |

Las carpetas de gráficos se crean durante la generación cuando no existen. Los resultados dependen de las consultas, ejecuciones de indexación y partidas efectivamente registradas en los logs.

## 14. Consideraciones

- Ejecutar los programas desde la raíz del proyecto para que se encuentre `.env` y se resuelvan correctamente las rutas relativas.
- Generar el índice (opción 8) antes de utilizar el buscador si los archivos de índice y mapa no existen o están desactualizados.
- Para evaluar la caché, repetir consultas y revisar que existan respuestas `CACHE` y `MOTOR_BUSQUEDA` en el JSONL.
- Para el análisis de rendimiento, utilizar el mismo conjunto de libros y comparar las ejecuciones registradas para cada cantidad de threads.
- Para las estadísticas del juego, registrar suficientes partidas completas y variadas; se recomiendan al menos diez.
- Los tiempos de ejecución dependen del equipo, carga del sistema, cantidad de libros y configuración utilizada.

## 15. Evidencias

### 15.1 Log del juego (`data/juego.log`)

Extracto de la partida 42, con dos equipos de dos jugadores. El formato es `id_partida;fecha hora.ms;jugador;equipo;ACCION;detalle`. En `AVANZA`, el detalle contiene la posición de origen y la de destino.

```text
42;2026-12-16 19:44:46.846;SERVIDOR;-;INICIA_SERVIDOR;puerto=5050 tablero=50 dado=6 partida=42
42;2026-12-16 19:45:24.778;Player1;Equipo A;CONECTA;127.0.0.1:40138
42;2026-12-16 19:45:24.779;Player1;Equipo A;UNE_EQUIPO;Equipo A
...
42;2026-12-16 19:46:02.369;SERVIDOR;-;INICIA_PARTIDA;EquipoA=2,EquipoB=2
42;2026-12-16 19:46:02.370;Player1;Equipo A;INICIA_TURNO
42;2026-12-16 19:46:06.149;Player1;EquipoA;LANZA_DADO;4
42;2026-12-16 19:46:06.150;Player1;EquipoA;AVANZA;0;4
42;2026-12-16 19:46:08.682;Player2;EquipoB;LANZA_DADO;2
...
42;2026-12-16 19:47:07.490;Player1;EquipoA;GANA;el EquipoA alcanzo la posicion 50 (meta: 50)
42;2026-12-16 19:47:07.490;SERVIDOR;-;TERMINA_PARTIDA;el EquipoA alcanzo la posicion 50 (meta: 50)
42;2026-12-16 19:47:07.490;SERVIDOR;-;RESULTADO_FINAL;EquipoA=50,EquipoB=42
```

La partida duró 65,1 s y la ganó el EquipoA al alcanzar la meta (posición 50); el EquipoB quedó en la posición 42. Los nombres de equipo aparecen como `Equipo A` y `EquipoA` según el evento; el analizador los unifica.

### 15.2 Buscador (`data/buscador.jsonl`)

Cada consulta se guarda como una línea JSON con los campos de la respuesta más `fecha_hora`, `pid` y `cantidad_resultados`. La consulta `ballena blanca` se hizo dos veces seguidas: la primera la respondió el motor (MISS) y la segunda la caché (HIT), con los mismos resultados. En el HIT, `tiempo_motor_ms` vale 0 y los tiempos se midieron de nuevo.

```json
{"fecha_hora":"2026-12-16 21:26:18.336","pid":2598,"cantidad_resultados":2,"query":"ballena blanca","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.0005,"tiempo_motor_ms":0.0221,"tiempo_total_ms":0.3712,"topk":5,"respuesta":[{"libro":"Moby Dick - Herman Melville","score":1},{"libro":"Obras Completas de Shakespeare","score":1}]}
{"fecha_hora":"2026-12-16 21:26:49.973","pid":2598,"cantidad_resultados":2,"query":"ballena blanca","origen_respuesta":"CACHE","tiempo_cache_ms":0.0012,"tiempo_motor_ms":0.0000,"tiempo_total_ms":0.1896,"topk":5,"respuesta":[{"libro":"Moby Dick - Herman Melville","score":1},{"libro":"Obras Completas de Shakespeare","score":1}]}
```

Una consulta sin resultados no detiene los programas y devuelve un arreglo vacío:

```json
{"fecha_hora":"2026-12-16 21:29:53.177","pid":2598,"cantidad_resultados":0,"query":"xyz123","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.0012,"tiempo_motor_ms":0.0118,"tiempo_total_ms":0.2562,"topk":5,"respuesta":[]}
```

#### Secuencia de 18 consultas con `CACHE_SIZE=3`

| N° | Consulta | Origen | Resultados |
|---|---|---|---|
| 1 | `ballena blanca` | MOTOR_BUSQUEDA | 2 |
| 2 | `ballena blanca` | CACHE | 2 |
| 3 | `quijote` | MOTOR_BUSQUEDA | 1 |
| 4 | `quijote` | CACHE | 1 |
| 5 | `capitan nemo` | MOTOR_BUSQUEDA | 4 |
| 6 | `capitan nemo` | CACHE | 4 |
| 7 | `marte` | MOTOR_BUSQUEDA | 0 |
| 8 | `marte` | CACHE | 0 |
| 9 | `monstruo` | MOTOR_BUSQUEDA | 0 |
| 10 | `monstruo` | CACHE | 0 |
| 11 | `selva` | MOTOR_BUSQUEDA | 0 |
| 12 | `selva` | CACHE | 0 |
| 13 | `conde montecristo` | MOTOR_BUSQUEDA | 5 |
| 14 | `conde montecristo` | CACHE | 5 |
| 15 | `xyz123` | MOTOR_BUSQUEDA | 0 |
| 16 | `xyz123` | CACHE | 0 |
| 17 | `ballena blanca` | MOTOR_BUSQUEDA | 2 |
| 18 | `BALLENA` + tabulación + `Blanca` | CACHE | 2 |

Las consultas `marte`, `monstruo` y `selva` no tuvieron resultados porque esas palabras no existen en el índice, y `xyz123` tampoco. En los cuatro casos el sistema respondió con un arreglo vacío sin detenerse.

La consulta 17 vuelve a ser MISS porque la entrada `ballena blanca` ya había sido expulsada por la política FIFO (capacidad 3, con las consultas 5, 7, 9, 11, 13 y 15 como inserciones posteriores). La 18 es HIT aunque difiere en mayúsculas y separadores: la normalización la trata como la misma consulta que la 17.

#### Orden por score y límite `TOPK`

`capitan nemo` devolvió 4 resultados, menos que `TOPK=5`, por lo que se entregan solo los disponibles, ordenados de mayor a menor score. El score de cada libro es la suma de las apariciones de las palabras de la consulta en ese libro:

```json
{"fecha_hora":"2026-12-16 21:29:18.601","pid":2598,"cantidad_resultados":4,"query":"capitan nemo","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.0009,"tiempo_motor_ms":0.0313,"tiempo_total_ms":0.3265,"topk":5,"respuesta":[{"libro":"Veinte Mil Leguas de Viaje Submarino - Julio Verne","score":380},{"libro":"La Isla Misteriosa - Julio Verne","score":59},{"libro":"Casa Desolada - Charles Dickens","score":6},{"libro":"Los Miserables - Victor Hugo","score":1}]}
```

`conde montecristo` devolvió 5 resultados, el máximo configurado, con empates de score (dos libros con 4 y dos con 2):

```json
{"fecha_hora":"2026-12-16 21:29:44.713","pid":2598,"cantidad_resultados":5,"query":"conde montecristo","origen_respuesta":"MOTOR_BUSQUEDA","tiempo_cache_ms":0.0015,"tiempo_motor_ms":0.0253,"tiempo_total_ms":0.3164,"topk":5,"respuesta":[{"libro":"Don Quijote de la Mancha - Cervantes","score":4},{"libro":"Los Miserables - Victor Hugo","score":4},{"libro":"El Conde de Montecristo - Alejandro Dumas","score":2},{"libro":"Guerra y Paz - Leon Tolstoi","score":2},{"libro":"Confesiones de Jean Jacques Rousseau","score":1}]}
```

Cuando dos libros tienen el mismo score se ordenan por ID ascendente: en `conde montecristo`, *Don Quijote* (id 23) aparece antes que *Los Miserables* (id 35), ambos con score 4.

#### Idioma de los archivos y resultados

Los resultados de las consultas dependen del idioma real de cada archivo, no de su título en el mapa de libros. Por ejemplo, el archivo de *Don Quijote de la Mancha* es una edición en inglés de Project Gutenberg, por lo que la palabra `quijote` no aparece en él (la consulta `quijote` devolvió solo *Middlemarch*, con score 1), mientras que `quixote` sí está indexada y aparece 2327 veces en ese libro. Del mismo modo, *El Conde de Montecristo* es una edición en inglés (*The Count of Monte Cristo*), donde las palabras `conde` y `montecristo` casi no aparecen, y por eso queda en tercer lugar con score 2. En *Moby Dick*, `ballena` aparece una vez y `whale` 1232 veces según el índice, por lo que ese archivo parece estar en inglés. Los scores de las respuestas coinciden con el índice.

### 15.3 Rendimiento (`data/estadisticas.log`)

Registros de la ejecución cuyos gráficos se incluyen en 15.4 (`id,hora_inicio,hora_termino,threads,libros,tiempo_ms`):

```csv
37,2026-12-17 01:11:21,2026-12-17 01:11:25,1,51,3679
38,2026-12-17 01:11:25,2026-12-17 01:11:27,2,51,2013
39,2026-12-17 01:11:27,2026-12-17 01:11:28,4,51,1237
40,2026-12-17 01:11:28,2026-12-17 01:11:29,8,51,907
41,2026-12-17 01:11:29,2026-12-17 01:11:30,16,51,946
```

Equipo de prueba: Intel Core i7-10700F (8 núcleos físicos, 2 threads por núcleo, 16 procesadores lógicos), compilado con `g++ 13.3.0` y Python 3.12.3, bajo WSL.

### 15.4 Gráficos generados

#### Buscador (`graficos/buscador/`)

![Tiempo total promedio por consulta: MISS vs HIT](graficos/buscador/01_cache_hit_vs_miss.png)
![Tiempo total de cada consulta en orden de ejecución](graficos/buscador/02_tiempos_por_consulta.png)
![Tiempos promedio por componente](graficos/buscador/03_tiempos_promedio_componentes.png)

Con 18 consultas (8 distintas), el tiempo total promedio fue de 0,443 ms para MISS y 0,255 ms para HIT, una reducción de 43 %. El motor tarda solo 0,019 ms en promedio, así que casi todo el tiempo percibido corresponde a la comunicación entre procesos por FIFOs. Las consultas `conde montecristo` y `xyz123` no muestran mejora porque tienen una sola medición por origen y quedan afectadas por variaciones puntuales del sistema operativo.

#### Rendimiento del índice (`graficos/rendimiento/`)

![Tiempo vs threads](graficos/rendimiento/grafico_Tiempo_vs_Thread.png)
![Speedup vs threads](graficos/rendimiento/grafico_Speedup_vs_Thread.png)
![Productividad vs threads](graficos/rendimiento/grafico_Productividad_vs_Thread.png)

#### Juego multiplayer (`graficos/juego/`)

![Jugadores por equipo y partida](graficos/juego/01_jugadores_por_equipo.png)
![Partidas ganadas por equipo](graficos/juego/02_partidas_ganadas.png)
![Duración de partidas](graficos/juego/03_duracion_partidas.png)
![Resultados del dado](graficos/juego/04_resultados_dado.png)
![Tiempo de respuesta de jugadores](graficos/juego/05_tiempo_respuesta.png)
![Acciones por jugador](graficos/juego/06_acciones_por_jugador.png)
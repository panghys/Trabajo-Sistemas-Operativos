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
- Python 3.
- `matplotlib` (dependencia Python incluida en `requirements.txt`).

Instalar la dependencia Python:

```bash
python3 -m pip install -r requirements.txt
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

Las opciones nuevas del menú son:

| Opción | Funcionalidad |
|---|---|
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
| `GRAFICOS_DIR` | Directorio de salida de los gráficos de rendimiento. | `ESTADISTICAS` |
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

## 9. Estadísticas del juego multiplayer

La opción 11 ejecuta `PATH_PYTHON_ESTADISTICAS` mediante Python. Recibe como argumentos el log `GAME_LOG_FILE` y la carpeta de salida `PATH_GRAFICOS_JUEGO`.

El script valida y procesa los registros, identifica partidas, jugadores, equipos, acciones y marcas de tiempo. Las líneas inválidas se descartan y se informan. Para agrupar estadísticas por partida, se consideran los eventos asociados a partidas que cuentan con `INICIA_PARTIDA`.

### Estadísticas implementadas

| N° | Estadística | Datos y cálculo | Gráfico |
|---|---|---|---|
| 1 | Jugadores por equipo y partida | Cuenta jugadores distintos por equipo y partida a partir de los eventos de unión. | Barras agrupadas. |
| 2 | Partidas ganadas por equipo | Cuenta los eventos de victoria y calcula su porcentaje sobre las partidas terminadas; contempla partidas sin ganador. | Torta. |
| 3 | Duración de partidas | Calcula la diferencia entre `INICIA_PARTIDA` y `TERMINA_PARTIDA`, en segundos. | Líneas y promedio. |
| 4 | Resultados del dado | Cuenta los valores de `LANZA_DADO` y los compara con la frecuencia esperada según las caras del dado. | Barras y referencia esperada. |
| 5 | Tiempo de respuesta | Calcula el tiempo entre el inicio del turno y el lanzamiento correspondiente del jugador. | Cajas y bigotes por jugador. |
| 6 | Acciones por jugador | Cuenta lanzamientos, mensajes de chat, acciones rechazadas y desconexiones por jugador. | Barras apiladas. |

Si faltan datos para una estadística, el script informa la situación y continúa generando las que sí puede calcular. Todos los gráficos se generan en una sola ejecución.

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

Para demostrar las estadísticas con datos representativos se deben registrar múltiples partidas reales finalizadas. La pauta de la entrega recomienda al menos diez. El log incluido en el repositorio contiene registros históricos y no constituye por sí solo evidencia suficiente de diez partidas completas.

## 10. Estructura relevante del proyecto

```text
.
├── .env
├── Makefile
├── requirements.txt
├── src/
│   ├── main.cpp
│   ├── menu.cpp
│   ├── config.cpp
│   ├── indiceInvertido.cpp
│   ├── generadorEstadisticas.cpp
│   └── crearGrafico.py
├── include/
│   ├── buscadorComun.h
│   ├── indiceInvertido.h
│   └── ...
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
├── administrador/
├── LIBROS/
└── data/
    ├── indice_invertido.idx
    ├── mapa_libros.txt
    ├── buscador.jsonl
    ├── estadisticas.log
    └── juego.log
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
python3 src/crearGrafico.py data/estadisticas.log ESTADISTICAS <id_inicio> <id_fin>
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

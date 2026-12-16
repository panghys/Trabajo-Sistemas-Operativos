#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <charconv>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <map>
#include <filesystem>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>
#include "../include/indiceInvertido.h"

using namespace std;
namespace fs = std::filesystem;

static bool esEntero(const string& s, int& resultado) {
    if (s.empty()) return false;

    const char* inicio = s.data();
    const char* fin = s.data() + s.size();

    auto [ptr, ec] = from_chars(inicio, fin, resultado);

    return ec == errc() && ptr == fin;
}

static string formatearTimestamp(chrono::system_clock::time_point tp) {
    time_t tiempo = chrono::system_clock::to_time_t(tp);
    tm tmLocal{};
    localtime_r(&tiempo, &tmLocal);

    ostringstream oss;
    oss << put_time(&tmLocal, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

static int prepararArchivoLogs(const string& rutaLogs) {
    fs::path pathLog(rutaLogs);
    if (pathLog.has_parent_path()) {
        error_code ec;
        fs::create_directories(pathLog.parent_path(), ec);
    }

    error_code ec;
    if (!fs::exists(pathLog, ec) || fs::file_size(pathLog, ec) == 0) {
        ofstream crearLog(rutaLogs, ios::out);
        if (!crearLog.is_open()) {
            return -1;
        }
        crearLog << "id,hora_inicio,hora_termino,threads,libros,tiempo_ms\n";
        crearLog.close();
        return 1;
    }

    ifstream leerLog(rutaLogs);
    if (!leerLog.is_open()) {
        return -1;
    }

    int lineasNoVacias = 0;
    string linea;
    while (getline(leerLog, linea)) {
        if (!linea.empty()) {
            lineasNoVacias++;
        }
    }
    leerLog.close();

    // La primera línea es el encabezado; si solo está el encabezado, el primer ID es 1
    return (lineasNoVacias <= 1) ? 1 : lineasNoVacias;
}

static bool CrearArchivoTransferenciaCSV(const string& rutaCsv, const vector<int>& Eje_x, const vector<int>& Eje_y) {
    fs::path pathCsv(rutaCsv);
    if (pathCsv.has_parent_path()) {
        error_code ec;
        fs::create_directories(pathCsv.parent_path(), ec);
    }

    ofstream archivoCsv(rutaCsv, ios::trunc);
    if (!archivoCsv.is_open()) {
        cerr << "Error: No se pudo crear el archivo " << rutaCsv << endl;
        return false;
    }

    archivoCsv << "threads,tiempo_ms\n";
    size_t n = min(Eje_x.size(), Eje_y.size());
    for (size_t i = 0; i < n; ++i) {
        archivoCsv << Eje_x[i] << "," << Eje_y[i] << "\n";
    }
    archivoCsv.close();
    return true;
}

static void EliminarArchivoTransferenciaCSV(const string& rutaCsv) {
    error_code ec;
    if (fs::exists(rutaCsv, ec)) {
        fs::remove(rutaCsv, ec);
    }
}

int main() {
    cout << "\n--- ANÁLISIS DE RENDIMIENTO DEL ÍNDICE INVERTIDO ---" << endl;
    vector<int> CANT_THREADS;
    string palabra = "";
    int numero = 1;
    bool entradaInvalida = false;

    // Cargar variables de entorno
    const char* envGraficosDir = getenv("GRAFICOS_DIR");
    const char* envEstadisticasLogFile = getenv("ESTADISTICAS_LOG_FILE");
    const char* envGraficadorFile = getenv("GRAFICADOR_FILE");

    if (!envGraficosDir || string(envGraficosDir).empty()) {
        cerr << "Error: La variable de entorno GRAFICOS_DIR no esta definida o es vacia." << endl;
        return 1;
    }
    if (!envEstadisticasLogFile || string(envEstadisticasLogFile).empty()) {
        cerr << "Error: La variable de entorno ESTADISTICAS_LOG_FILE no esta definida o es vacia." << endl;
        return 1;
    }
    if (!envGraficadorFile || string(envGraficadorFile).empty()) {
        cerr << "Error: La variable de entorno GRAFICADOR_FILE no esta definida o es vacia." << endl;
        return 1;
    }

    string rutaCarpetaGraficos = envGraficosDir;
    string rutaArchivoLogs = envEstadisticasLogFile;
    string rutaGraficador = envGraficadorFile;

    // Recoger entrada de threads
    do {
        CANT_THREADS = {1, 2, 4, 8, 16};
        entradaInvalida = false;
        numero = 1;

        cout << "Threads por defecto: [1 2 4 8 16]" << endl;
        cout << "Añadir threads (Enter para iniciar, 0 para salir): ";

        while (getline(cin, palabra)) {
            if (palabra.empty()) {
                break;
            }
            if (!esEntero(palabra, numero) || numero < 0) {
                cout << "Entrada [" << palabra << "] no valida" << endl;
                entradaInvalida = true;
                break;
            }
            if (numero == 0) {
                break;
            }

            CANT_THREADS.push_back(numero);
            cout << "Añadir otro (Enter para iniciar, 0 para salir): ";
        }

        if (cin.eof()) break;

    } while (entradaInvalida);

        if (numero == 0) return 0;

        // Ordenar y quitar duplicados en caso de que se repita algún número
        sort(CANT_THREADS.begin(), CANT_THREADS.end());
    CANT_THREADS.erase(unique(CANT_THREADS.begin(), CANT_THREADS.end()), CANT_THREADS.end());

    // Cargar lista de libros
    const char* envLibrosDir = getenv("LIBROS_DIR");
    if (!envLibrosDir || string(envLibrosDir).empty()) {
        cerr << "Error: La variable de entorno LIBROS_DIR no esta definida." << endl;
        return 1;
    }

    vector<LibroTrabajo> listaLibros;
    if (!obtenerListaLibros(envLibrosDir, listaLibros)) {
        cerr << "Error: No se pudieron cargar los libros desde '" << envLibrosDir << "'." << endl;
        return 1;
    }

    int siguienteIdLog = prepararArchivoLogs(rutaArchivoLogs);
    if (siguienteIdLog < 0) {
        cerr << "Error: No se pudo abrir o crear el archivo de logs en '" << rutaArchivoLogs << "'." << endl;
        return 1;
    }

    ofstream archivoLogs(rutaArchivoLogs, ios::app);
    if (!archivoLogs.is_open()) {
        cerr << "Error: No se pudo escribir en el archivo de logs '" << rutaArchivoLogs << "'." << endl;
        return 1;
    }

    cout << "\nLibros cargados: " << listaLibros.size() << endl;
    cout << "Iniciando proceso para [ ";
    for (int num : CANT_THREADS) cout << num << " ";
    cout << "] Threads\n" << endl;

    // Ejecutar benchmark y guardar logs
    vector<int> tiempos;
    tiempos.reserve(CANT_THREADS.size());

    for (int num : CANT_THREADS) {
        map<string, map<int, int>> indiceTemporal;

        auto horaInicio = chrono::system_clock::now();
        auto inicio = chrono::steady_clock::now();

        bool exito = ejecutarIndexacionParalela(listaLibros, num, indiceTemporal, true);

        auto fin = chrono::steady_clock::now();
        auto horaTermino = chrono::system_clock::now();

        if (!exito) {
            cerr << "Error durante la ejecucion con " << num << " threads." << endl;
            archivoLogs.close();
            return 1;
        }

        double duracionExactaMs = chrono::duration<double, milli>(fin - inicio).count();
        int duracionMs = static_cast<int>(llround(duracionExactaMs));
        tiempos.push_back(duracionMs);

        archivoLogs << siguienteIdLog++ << ","
        << formatearTimestamp(horaInicio) << ","
        << formatearTimestamp(horaTermino) << ","
        << num << ","
        << listaLibros.size() << ","
        << duracionMs << "\n";

        cout << "Threads: " << num << " -> " << duracionMs << " ms" << endl;
    }
    archivoLogs.close();

    // Ruta relativa a este archivo .cpp para el CSV temporal
    fs::path dirEsteArchivo = fs::absolute(fs::path(__FILE__)).parent_path();
    string rutaCsv = (dirEsteArchivo / "tiempos_temp.csv").string();

    cout << "\nGenerando graficos..." << endl;

    string rutaSalidaLinea = (fs::path(rutaCarpetaGraficos) / "grafico_Tiempo_vs_Thread.png").string();

    // Crear el csv de transferencia con los pares (x,y)
    if (!CrearArchivoTransferenciaCSV(rutaCsv, CANT_THREADS, tiempos)) {
        return 1;
    }

    string cmdLinea = "python3 \"" + rutaGraficador + "\" "
    "\"" + rutaSalidaLinea + "\" "
    "\"Rendimiento de Indexacion Paralela\" "
    "\"Threads\" "
    "\"Tiempo (ms)\" "
    "\"" + rutaCsv + "\" "
    "\"#2563eb\" "
    "\"linea\"";

    int estadoLinea = system(cmdLinea.c_str());

    EliminarArchivoTransferenciaCSV(rutaCsv);

    if (estadoLinea != 0) {
        cerr << "Error al generar los graficos." << endl;
        return 1;
    }

    // Calcular mejor tiempo para el resumen
    auto itMin = min_element(tiempos.begin(), tiempos.end());
    size_t idxMin = distance(tiempos.begin(), itMin);

    cout << "\n==========================================" << endl;
    cout << "           PROCESO FINALIZADO             " << endl;
    cout << "==========================================" << endl;
    cout << "Cantidad de ejecuciones: " << CANT_THREADS.size() << endl;
    cout << "Cantidad de libros:      " << listaLibros.size() << endl;
    cout << "Configuraciones (hilos): [ ";
    for (int num : CANT_THREADS) {
        cout << num << " ";
    }
    cout << "]" << endl;
    cout << "Mejor tiempo obtenido:   " << *itMin << " ms (" << CANT_THREADS[idxMin] << " threads)" << endl;
    cout << "\nUbicacion de archivos generados:" << endl;
    cout << " - Archivo de logs:      " << fs::weakly_canonical(rutaArchivoLogs).string() << endl;
    cout << " - Grafico de Tiempo vs Threads:    " << fs::weakly_canonical(rutaSalidaLinea).string() << endl;
    cout << "==========================================" << endl;

    return 0;
}

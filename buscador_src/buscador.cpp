#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <iomanip>
#include <ctime>
#include <filesystem>
#include <cstdlib>
#include <csignal>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "../include/config.h"
#include "../include/buscadorComun.h"

using namespace std;
namespace fs = std::filesystem;

static void limpiarFifos() {
    unlink(FIFO_BUSCADOR_A_CACHE.c_str());
    unlink(FIFO_CACHE_A_BUSCADOR.c_str());
    unlink(FIFO_CACHE_A_MOTOR.c_str());
    unlink(FIFO_MOTOR_A_CACHE.c_str());
}

static bool crearFifos() {
    limpiarFifos();
    if (mkfifo(FIFO_BUSCADOR_A_CACHE.c_str(), 0666) != 0) return false;
    if (mkfifo(FIFO_CACHE_A_BUSCADOR.c_str(), 0666) != 0) return false;
    if (mkfifo(FIFO_CACHE_A_MOTOR.c_str(), 0666) != 0) return false;
    if (mkfifo(FIFO_MOTOR_A_CACHE.c_str(), 0666) != 0) return false;
    return true;
}

static volatile sig_atomic_t senalInterrupcion = 0;

static void manejarInterrupcion(int) {
    senalInterrupcion = 1;
}

static void instalarManejadorInterrupcion() {
    struct sigaction accion;
    accion.sa_handler = manejarInterrupcion;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;
    sigaction(SIGINT, &accion, nullptr);
    sigaction(SIGTERM, &accion, nullptr);
}

static string agregarTiempoTotalJson(const string &jsonParcial, double tiempoTotalMs) {
    size_t posInsercion = jsonParcial.find(",\"topk\":");
    if (posInsercion == string::npos) posInsercion = jsonParcial.rfind('}');
    if (posInsercion == string::npos) return jsonParcial;

    ostringstream campoTiempo;
    campoTiempo << fixed << setprecision(4) << ",\"tiempo_total_ms\":" << tiempoTotalMs;

    string jsonCompleto = jsonParcial;
    jsonCompleto.insert(posInsercion, campoTiempo.str());
    return jsonCompleto;
}

static string fechaHoraActual() {
    auto ahora = chrono::system_clock::now();
    time_t segundos = chrono::system_clock::to_time_t(ahora);
    long milisegundos = static_cast<long>(
        chrono::duration_cast<chrono::milliseconds>(ahora.time_since_epoch()).count() % 1000);

    tm tmLocal{};
    localtime_r(&segundos, &tmLocal);

    ostringstream oss;
    oss << put_time(&tmLocal, "%Y-%m-%d %H:%M:%S") << "." << setw(3) << setfill('0') << milisegundos;
    return oss.str();
}

static int contarResultadosJson(const string &json) {
    int cantidad = 0;
    const string patron = "\"libro\":";
    size_t pos = json.find(patron);
    while (pos != string::npos) {
        cantidad++;
        pos = json.find(patron, pos + patron.size());
    }
    return cantidad;
}

static string construirLineaLog(const string &jsonFinal) {
    if (jsonFinal.empty() || jsonFinal[0] != '{') return jsonFinal;

    ostringstream linea;
    linea << "{\"fecha_hora\":\"" << fechaHoraActual() << "\","
          << "\"pid\":" << getpid() << ","
          << "\"cantidad_resultados\":" << contarResultadosJson(jsonFinal) << ","
          << jsonFinal.substr(1);
    return linea.str();
}

static void registrarLogConsulta(const string &rutaLog, const string &lineaJson) {
    fs::path p(rutaLog);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
    }

    ofstream archivoLog(rutaLog, ios::app);
    if (!archivoLog.is_open()) {
        cerr << "[BUSCADOR] Advertencia: No se pudo escribir en el log '" << rutaLog << "'." << endl;
        return;
    }
    archivoLog << lineaJson << "\n";
    archivoLog.close();
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    instalarManejadorInterrupcion();
    getEnvVariable();

    const char* envPathCache = getenv("PATH_CACHE");
    const char* envPathMotor = getenv("PATH_MOTOR_BUSQUEDA");
    const char* envPathLog   = getenv("PATH_LOG_BUSCADOR");
    const char* envCacheSize = getenv("CACHE_SIZE");
    const char* envTopK      = getenv("TOPK");

    if (!envPathCache || string(envPathCache).empty() ||
        !envPathMotor || string(envPathMotor).empty() ||
        !envPathLog   || string(envPathLog).empty()) {
        cerr << "[BUSCADOR] Error: Faltan variables PATH_CACHE, PATH_MOTOR_BUSQUEDA o PATH_LOG_BUSCADOR en .env." << endl;
        return 1;
    }

    int cacheSize = 0, topK = 0;
    if (!envCacheSize || !parsearEnteroPositivo(string(envCacheSize), cacheSize)) {
        cerr << "[BUSCADOR] Error: CACHE_SIZE debe ser un entero positivo mayor a 0." << endl;
        return 1;
    }
    if (!envTopK || !parsearEnteroPositivo(string(envTopK), topK)) {
        cerr << "[BUSCADOR] Error: TOPK debe ser un entero positivo mayor a 0." << endl;
        return 1;
    }

    string rutaCache = envPathCache;
    string rutaMotor = envPathMotor;
    string rutaLog   = envPathLog;

    if (access(rutaCache.c_str(), X_OK) != 0) {
        cerr << "[BUSCADOR] Error: No se puede ejecutar CACHE en '" << rutaCache << "'." << endl;
        return 1;
    }
    if (access(rutaMotor.c_str(), X_OK) != 0) {
        cerr << "[BUSCADOR] Error: No se puede ejecutar MOTOR en '" << rutaMotor << "'." << endl;
        return 1;
    }

    if (!crearFifos()) {
        cerr << "[BUSCADOR] Error: No se pudieron crear los FIFOs de comunicacion." << endl;
        limpiarFifos();
        return 1;
    }

    pid_t pidMotor = fork();
    if (pidMotor < 0) {
        cerr << "[BUSCADOR] Error: Fallo fork() al iniciar MOTOR." << endl;
        limpiarFifos();
        return 1;
    }
    if (pidMotor == 0) {
        execl(rutaMotor.c_str(), rutaMotor.c_str(), nullptr);
        cerr << "[MOTOR] Error: Fallo execl() con '" << rutaMotor << "'." << endl;
        _exit(1);
    }

    pid_t pidCache = fork();
    if (pidCache < 0) {
        cerr << "[BUSCADOR] Error: Fallo fork() al iniciar CACHE." << endl;
        kill(pidMotor, SIGTERM);
        waitpid(pidMotor, nullptr, 0);
        limpiarFifos();
        return 1;
    }
    if (pidCache == 0) {
        execl(rutaCache.c_str(), rutaCache.c_str(), nullptr);
        cerr << "[CACHE] Error: Fallo execl() con '" << rutaCache << "'." << endl;
        _exit(1);
    }

    ofstream fifoACache(FIFO_BUSCADOR_A_CACHE);
    if (!fifoACache.is_open()) {
        cerr << "[BUSCADOR] Error: No se pudo abrir FIFO de salida hacia CACHE." << endl;
        kill(pidCache, SIGTERM);
        kill(pidMotor, SIGTERM);
        waitpid(pidCache, nullptr, 0);
        waitpid(pidMotor, nullptr, 0);
        limpiarFifos();
        return 1;
    }

    ifstream fifoDeCache(FIFO_CACHE_A_BUSCADOR);
    if (!fifoDeCache.is_open()) {
        cerr << "[BUSCADOR] Error: No se pudo abrir FIFO de entrada desde CACHE." << endl;
        fifoACache.close();
        kill(pidCache, SIGTERM);
        kill(pidMotor, SIGTERM);
        waitpid(pidCache, nullptr, 0);
        waitpid(pidMotor, nullptr, 0);
        limpiarFifos();
        return 1;
    }

    cout << "Cargando indice invertido en el MOTOR DE BUSQUEDA..." << endl;
    string senalInicio;
    if (!getline(fifoDeCache, senalInicio) || senalInicio != CMD_LISTO) {
        cerr << "[BUSCADOR] Error: Los procesos CACHE y MOTOR no pudieron iniciar correctamente." << endl;
        fifoACache.close();
        fifoDeCache.close();
        kill(pidCache, SIGTERM);
        kill(pidMotor, SIGTERM);
        waitpid(pidCache, nullptr, 0);
        waitpid(pidMotor, nullptr, 0);
        limpiarFifos();
        return 1;
    }

    cout << "===========================================" << endl;
    cout << "            BUSCADOR SISTOPE               " << endl;
    cout << "===========================================" << endl;
    cout << "PID Buscador : " << getpid() << endl;
    cout << "PID Cache    : " << pidCache << " (CACHE_SIZE=" << cacheSize << ")" << endl;
    cout << "PID Motor    : " << pidMotor << " (TOPK=" << topK << ")" << endl;
    cout << "Log JSONL    : " << rutaLog << endl;
    cout << "-------------------------------------------" << endl;
    cout << "Escriba una consulta o 'salir' para terminar." << endl;

    string consulta;
    while (!senalInterrupcion) {
        cout << "\nConsulta > ";
        if (!getline(cin, consulta)) {
            break;
        }

        size_t ini = consulta.find_first_not_of(" \t\r\n");
        if (ini == string::npos) {
            continue;
        }
        size_t fin = consulta.find_last_not_of(" \t\r\n");
        string consultaLimpia = consulta.substr(ini, fin - ini + 1);

        if (consultaLimpia == "salir" || consultaLimpia == "SALIR") {
            break;
        }

        auto inicioTotal = chrono::high_resolution_clock::now();

        fifoACache << consultaLimpia << "\n";
        fifoACache.flush();

        string respuestaParcialJson;
        if (!getline(fifoDeCache, respuestaParcialJson) || respuestaParcialJson.empty()) {
            if (!senalInterrupcion) {
                cerr << "[BUSCADOR] Error: Se perdio la comunicacion con el proceso CACHE." << endl;
            }
            break;
        }

        auto finTotal = chrono::high_resolution_clock::now();
        double tiempoTotalMs = chrono::duration<double, milli>(finTotal - inicioTotal).count();

        string jsonFinal = agregarTiempoTotalJson(respuestaParcialJson, tiempoTotalMs);

        cout << "\n" << formatearJsonBonito(jsonFinal) << endl;
        registrarLogConsulta(rutaLog, construirLineaLog(jsonFinal));
    }

    if (senalInterrupcion) {
        cin.clear();
        cout << "\nSenal de interrupcion recibida." << endl;
    }
    cout << "\nCerrando procesos y liberando recursos IPC..." << endl;
    fifoACache << CMD_SALIR << "\n";
    fifoACache.flush();

    fifoACache.close();
    fifoDeCache.close();

    waitpid(pidCache, nullptr, 0);
    waitpid(pidMotor, nullptr, 0);
    limpiarFifos();

    cout << "Buscador finalizado correctamente." << endl;
    return 0;
}
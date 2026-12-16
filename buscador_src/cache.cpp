#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <unordered_map>
#include <chrono>
#include <iomanip>
#include <cctype>
#include <cstdlib>
#include <csignal>
#include <unistd.h>
#include "../include/config.h"
#include "../include/buscadorComun.h"

using namespace std;

struct EntradaCache {
    int topk;
    string respuestaArrayJson;
};


static string normalizarClaveCache(const string &consulta) {
    vector<string> tokens = tokenizarConsulta(consulta);
    if (!tokens.empty()) {
        string clave;
        for (size_t i = 0; i < tokens.size(); ++i) {
            if (i > 0) clave += ' ';
            clave += tokens[i];
        }
        return clave;
    }

    size_t inicio = consulta.find_first_not_of(" \t\r\n");
    if (inicio == string::npos) return "";
    size_t fin = consulta.find_last_not_of(" \t\r\n");
    string limpia = consulta.substr(inicio, fin - inicio + 1);

    for (char &c : limpia) {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }
    return limpia;
}

static double extraerNumeroJson(const string &json, const string &clave, double porDefecto = 0.0) {
    string patron = "\"" + clave + "\":";
    size_t pos = json.find(patron);
    if (pos == string::npos) return porDefecto;
    pos += patron.size();

    size_t fin = pos;
    while (fin < json.size() && (isdigit(static_cast<unsigned char>(json[fin])) || json[fin] == '.' || json[fin] == '-')) {
        fin++;
    }
    if (fin == pos) return porDefecto;
    try {
        return stod(json.substr(pos, fin - pos));
    } catch (...) {
        return porDefecto;
    }
}

static string extraerArregloRespuestaJson(const string &json) {
    string patron = "\"respuesta\":";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "[]";
    pos += patron.size();
    if (pos >= json.size() || json[pos] != '[') return "[]";

    int nivelCorchetes = 0;
    bool enComillas = false;
    for (size_t i = pos; i < json.size(); ++i) {
        char c = json[i];
        if (c == '"' && (i == 0 || json[i - 1] != '\\')) {
            enComillas = !enComillas;
        } else if (!enComillas) {
            if (c == '[') nivelCorchetes++;
            else if (c == ']') {
                nivelCorchetes--;
                if (nivelCorchetes == 0) {
                    return json.substr(pos, i - pos + 1);
                }
            }
        }
    }
    return "[]";
}

static string construirRespuestaCacheJson(
    const string &consultaOriginal,
    const string &origen,
    double tiempoCacheMs,
    double tiempoMotorMs,
    int topk,
    const string &respuestaArrayJson
) {
    ostringstream oss;
    oss << fixed << setprecision(4);
    oss << "{";
    oss << "\"query\":\"" << escaparJson(consultaOriginal) << "\",";
    oss << "\"origen_respuesta\":\"" << origen << "\",";
    oss << "\"tiempo_cache_ms\":" << tiempoCacheMs << ",";
    oss << "\"tiempo_motor_ms\":" << tiempoMotorMs << ",";
    oss << "\"topk\":" << topk << ",";
    oss << "\"respuesta\":" << respuestaArrayJson;
    oss << "}";
    return oss.str();
}

static string atenderConsulta(
    const string &consultaOriginal,
    int cacheSize,
    deque<string> &ordenFifo,
    unordered_map<string, EntradaCache> &tablaCache,
    ofstream &fifoAMotor,
    ifstream &fifoDeMotor
) {
    string clave = normalizarClaveCache(consultaOriginal);

    auto inicioCache = chrono::high_resolution_clock::now();
    auto it = tablaCache.find(clave);
    bool esHit = (it != tablaCache.end());
    auto finCache = chrono::high_resolution_clock::now();
    double tiempoCacheMs = chrono::duration<double, milli>(finCache - inicioCache).count();

    if (esHit) {
        return construirRespuestaCacheJson(
            consultaOriginal,
            "CACHE",
            tiempoCacheMs,
            0.0,
            it->second.topk,
            it->second.respuestaArrayJson
        );
    }

    fifoAMotor << consultaOriginal << "\n";
    fifoAMotor.flush();

    string respuestaMotorJson;
    if (!fifoAMotor.good() || !getline(fifoDeMotor, respuestaMotorJson) || respuestaMotorJson.empty()) {
        return "";
    }

    int topk = static_cast<int>(extraerNumeroJson(respuestaMotorJson, "topk", 0));
    double tiempoMotorMs = extraerNumeroJson(respuestaMotorJson, "tiempo_motor_ms", 0.0);
    string arregloLibros = extraerArregloRespuestaJson(respuestaMotorJson);

    if (static_cast<int>(ordenFifo.size()) >= cacheSize) {
        string claveMasAntigua = ordenFifo.front();
        ordenFifo.pop_front();
        tablaCache.erase(claveMasAntigua);
    }
    ordenFifo.push_back(clave);
    tablaCache[clave] = {topk, arregloLibros};

    return construirRespuestaCacheJson(
        consultaOriginal,
        "MOTOR_BUSQUEDA",
        tiempoCacheMs,
        tiempoMotorMs,
        topk,
        arregloLibros
    );
}

int main() {
    signal(SIGINT, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    getEnvVariable();

    const char* envCacheSize = getenv("CACHE_SIZE");
    if (!envCacheSize || string(envCacheSize).empty()) {
        cerr << "[CACHE] Error: La variable CACHE_SIZE no esta definida en .env." << endl;
        return 1;
    }

    int cacheSize = 0;
    if (!parsearEnteroPositivo(string(envCacheSize), cacheSize)) {
        cerr << "[CACHE] Error: CACHE_SIZE ('" << envCacheSize << "') debe ser un entero positivo mayor a 0." << endl;
        return 1;
    }

    deque<string> ordenFifo;
    unordered_map<string, EntradaCache> tablaCache;

    ifstream fifoDeBuscador(FIFO_BUSCADOR_A_CACHE);
    if (!fifoDeBuscador.is_open()) {
        cerr << "[CACHE] Error: No se pudo abrir FIFO " << FIFO_BUSCADOR_A_CACHE << endl;
        return 1;
    }

    ofstream fifoABuscador(FIFO_CACHE_A_BUSCADOR);
    if (!fifoABuscador.is_open()) {
        cerr << "[CACHE] Error: No se pudo abrir FIFO " << FIFO_CACHE_A_BUSCADOR << endl;
        return 1;
    }

    ofstream fifoAMotor(FIFO_CACHE_A_MOTOR);
    if (!fifoAMotor.is_open()) {
        cerr << "[CACHE] Error: No se pudo abrir FIFO " << FIFO_CACHE_A_MOTOR << endl;
        return 1;
    }

    ifstream fifoDeMotor(FIFO_MOTOR_A_CACHE);
    if (!fifoDeMotor.is_open()) {
        cerr << "[CACHE] Error: No se pudo abrir FIFO " << FIFO_MOTOR_A_CACHE << endl;
        return 1;
    }

    string senalMotor;
    if (!getline(fifoDeMotor, senalMotor) || senalMotor != CMD_LISTO) {
        cerr << "[CACHE] Error: El MOTOR DE BUSQUEDA no pudo iniciar correctamente." << endl;
        fifoDeBuscador.close();
        fifoABuscador.close();
        fifoAMotor.close();
        fifoDeMotor.close();
        return 1;
    }

    fifoABuscador << CMD_LISTO << "\n";
    fifoABuscador.flush();

    string consulta;
    while (getline(fifoDeBuscador, consulta)) {
        if (consulta == CMD_SALIR) {
            fifoAMotor << CMD_SALIR << "\n";
            fifoAMotor.flush();
            break;
        }

        string respuestaJson = atenderConsulta(
            consulta,
            cacheSize,
            ordenFifo,
            tablaCache,
            fifoAMotor,
            fifoDeMotor
        );

        if (respuestaJson.empty()) {
            cerr << "[CACHE] Error: Se perdio la comunicacion con el MOTOR DE BUSQUEDA." << endl;
            break;
        }

        fifoABuscador << respuestaJson << "\n";
        fifoABuscador.flush();
    }

    fifoDeBuscador.close();
    fifoABuscador.close();
    fifoAMotor.close();
    fifoDeMotor.close();
    return 0;
}
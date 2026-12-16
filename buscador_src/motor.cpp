#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <cstdlib>
#include <csignal>
#include <unistd.h>
#include "../include/config.h"
#include "../include/buscadorComun.h"


using namespace std;

struct Posting {
    int idLibro;
    int frecuencia;
};

struct ResultadoLibro {
    int idLibro;
    string titulo;
    int score;
};

static bool cargarMapaLibros(const string &rutaMapa, unordered_map<int, string> &mapaLibros) {
    ifstream archivo(rutaMapa);
    if (!archivo.is_open()) return false;

    string linea;
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        size_t pos = linea.find(';');
        if (pos == string::npos) continue;

        int id = 0;
        if (parsearEnteroPositivo(linea.substr(0, pos), id)) {
            string nombre = linea.substr(pos + 1);
            if (!nombre.empty() && nombre.back() == '\r') {
                nombre.pop_back();
            }
            if (nombre.size() > 4 && nombre.compare(nombre.size() - 4, 4, ".txt") == 0) {
                nombre.erase(nombre.size() - 4);
            }
            mapaLibros[id] = nombre;
        }
    }
    archivo.close();
    return !mapaLibros.empty();
}

static bool cargarIndiceInvertido(const string &rutaIndice, unordered_map<string, vector<Posting>> &indice) {
    ifstream archivo(rutaIndice);
    if (!archivo.is_open()) return false;

    string linea;
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }

        size_t posSep = linea.find(';');
        if (posSep == string::npos) continue;

        string palabra = linea.substr(0, posSep);
        vector<Posting> listaPostings;

        size_t cursor = posSep + 1;
        while (cursor < linea.size()) {
            size_t abre = linea.find('(', cursor);
            size_t coma = linea.find(',', abre);
            size_t cierra = linea.find(')', coma);
            if (abre == string::npos || coma == string::npos || cierra == string::npos) {
                break;
            }

            int idLib = 0, cant = 0;
            if (!parsearEnteroPositivo(linea.substr(abre + 1, coma - abre - 1), idLib) ||
                !parsearEnteroPositivo(linea.substr(coma + 1, cierra - coma - 1), cant)) {
                break;
            }
            listaPostings.push_back({idLib, cant});

            cursor = cierra + 1;
        }

        if (!palabra.empty() && !listaPostings.empty()) {
            indice[palabra] = move(listaPostings);
        }
    }
    archivo.close();
    return !indice.empty();
}

static string procesarConsultaJson(
    const string &consultaOriginal,
    int topK,
    const unordered_map<string, vector<Posting>> &indice,
    const unordered_map<int, string> &mapaLibros
) {
    auto inicio = chrono::high_resolution_clock::now();

    vector<string> tokens = tokenizarConsulta(consultaOriginal);

//Elimina dup ej "hola hola"
    vector<string> terminosUnicos;
    unordered_set<string> vistos;
    for (const string &tok : tokens) {
        if (vistos.insert(tok).second) {
            terminosUnicos.push_back(tok);
        }
    }

//acumulador de puntos por id
    unordered_map<int, int> puntajesPorLibro;
    for (const string &termino : terminosUnicos) {
        auto it = indice.find(termino);
        if (it != indice.end()) {
            for (const Posting &p : it->second) {
                puntajesPorLibro[p.idLibro] += p.frecuencia;
            }
        }
    }

//oreden puntaje
    vector<ResultadoLibro> ranking;
    ranking.reserve(puntajesPorLibro.size());
    for (const auto &par : puntajesPorLibro) {
        string titulo = "Libro desconocido";
        auto itLib = mapaLibros.find(par.first);
        if (itLib != mapaLibros.end()) {
            titulo = itLib->second;
        }
        ranking.push_back({par.first, titulo, par.second});
    }

    sort(ranking.begin(), ranking.end(), [](const ResultadoLibro &a, const ResultadoLibro &b) {
        if (a.score != b.score) return a.score > b.score;
        return a.idLibro < b.idLibro;
    });

    if (static_cast<int>(ranking.size()) > topK) {
        ranking.resize(topK);
    }

    auto fin = chrono::high_resolution_clock::now();
    double tiempoMotorMs = chrono::duration<double, milli>(fin - inicio).count();


    ostringstream json;
    json << fixed << setprecision(4);
    json << "{";
    json << "\"query\":\"" << escaparJson(consultaOriginal) << "\",";
    json << "\"topk\":" << topK << ",";
    json << "\"respuesta\":[";
    for (size_t i = 0; i < ranking.size(); ++i) {
        if (i > 0) json << ",";
        json << "{\"libro\":\"" << escaparJson(ranking[i].titulo) << "\""
             << ",\"score\":" << ranking[i].score << "}";
    }
    json << "],";
    json << "\"tiempo_motor_ms\":" << tiempoMotorMs;
    json << "}";

    return json.str();
}

static void liberarFifosPorError() {
    ifstream fifoEntrada(FIFO_CACHE_A_MOTOR);
    ofstream fifoSalida(FIFO_MOTOR_A_CACHE);
    fifoEntrada.close();
    fifoSalida.close();
}

int main(int argc, char* argv[]) {
    signal(SIGINT, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    getEnvVariable();

    const char* envIndice = getenv("INDICE_FILE");
    const char* envMapa   = getenv("MAPA_LIBROS_FILE");
    const char* envTopK   = getenv("TOPK");

    if (!envIndice || !envMapa || !envTopK) {
        cerr << "[MOTOR] Error: Faltan variables INDICE_FILE, MAPA_LIBROS_FILE o TOPK en .env." << endl;
        liberarFifosPorError();
        return 1;
    }

    int topK = 0;
    if (!parsearEnteroPositivo(string(envTopK), topK)) {
        cerr << "[MOTOR] Error: TOPK debe ser un entero positivo mayor a 0." << endl;
        liberarFifosPorError();
        return 1;
    }

    unordered_map<int, string> mapaLibros;
    if (!cargarMapaLibros(envMapa, mapaLibros)) {
        cerr << "[MOTOR] Error: No se pudo cargar el mapa de libros desde '" << envMapa << "'." << endl;
        liberarFifosPorError();
        return 1;
    }

    unordered_map<string, vector<Posting>> indice;
    if (!cargarIndiceInvertido(envIndice, indice)) {
        cerr << "[MOTOR] Error: No se pudo cargar el indice invertido desde '" << envIndice << "'." << endl;
        liberarFifosPorError();
        return 1;
    }

    ifstream fifoEntrada(FIFO_CACHE_A_MOTOR);
    if (!fifoEntrada.is_open()) {
        cerr << "[MOTOR] Error: No se pudo abrir FIFO de entrada " << FIFO_CACHE_A_MOTOR << endl;
        return 1;
    }

    ofstream fifoSalida(FIFO_MOTOR_A_CACHE);
    if (!fifoSalida.is_open()) {
        cerr << "[MOTOR] Error: No se pudo abrir FIFO de salida " << FIFO_MOTOR_A_CACHE << endl;
        return 1;
    }

    fifoSalida << CMD_LISTO << "\n";
    fifoSalida.flush();

    string consulta;
    while (getline(fifoEntrada, consulta)) {
        if (consulta == CMD_SALIR) {
            break;
        }
        string respuestaJson = procesarConsultaJson(consulta, topK, indice, mapaLibros);
        fifoSalida << respuestaJson << "\n";
        fifoSalida.flush();
    }

    fifoEntrada.close();
    fifoSalida.close();
    return 0;
}
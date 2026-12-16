#ifndef BUSCADOR_COMUN_H
#define BUSCADOR_COMUN_H

#include <string>
#include <vector>
#include <cctype>
#include <sstream>
#include <iostream>

//Rutas del fifo
const std::string FIFO_BUSCADOR_A_CACHE = "/tmp/sistope_busc_cache.fifo";
const std::string FIFO_CACHE_A_BUSCADOR = "/tmp/sistope_cache_busc.fifo";
const std::string FIFO_CACHE_A_MOTOR    = "/tmp/sistope_cache_motor.fifo";
const std::string FIFO_MOTOR_A_CACHE    = "/tmp/sistope_motor_cache.fifo";
const std::string CMD_SALIR = "__SALIR__";
const std::string CMD_LISTO = "__LISTO__";

inline bool parsearEnteroPositivo(const std::string &str, int &salida) {
    if (str.empty()) return false;
    for (unsigned char c : str) {
        if (!std::isdigit(c)) return false;
    }
    try {
        salida = std::stoi(str);
    } catch (...) {
        return false;
    }
    return salida > 0;
}


inline std::vector<std::string> tokenizarConsulta(const std::string &texto) {
    std::vector<std::string> tokens;
    std::string palabraActual = "";
    size_t n = texto.size();

    for (size_t i = 0; i < n; ++i) {
        unsigned char c = static_cast<unsigned char>(texto[i]);

        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            palabraActual += static_cast<char>(std::tolower(c));
        } else if (c == 0xC3 && i + 1 < n) {
            unsigned char sig = static_cast<unsigned char>(texto[i + 1]);
            if (sig >= 0x80 && sig <= 0x9E) {
                sig += 0x20;
            }
            if (sig == 0xA1 || sig == 0xA9 || sig == 0xAD || sig == 0xB3 ||
                sig == 0xBA || sig == 0xB1 || sig == 0xBC) {
                palabraActual += static_cast<char>(0xC3);
                palabraActual += static_cast<char>(sig);
                ++i;
            } else {
                if (!palabraActual.empty()) {
                    tokens.push_back(palabraActual);
                    palabraActual.clear();
                }
            }
        } else {
            if (!palabraActual.empty()) {
                tokens.push_back(palabraActual);
                palabraActual.clear();
            }
        }
    }

    if (!palabraActual.empty()) {
        tokens.push_back(palabraActual);
    }
    return tokens;
}

//Limpia el texto pa mostrar el json
inline std::string escaparJson(const std::string &s) {
    std::ostringstream oss;
    for (unsigned char c : s) {
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b";  break;
            case '\f': oss << "\\f";  break;
            case '\n': oss << "\\n";  break;
            case '\r': oss << "\\r";  break;
            case '\t': oss << "\\t";  break;
            default:   oss << c;      break;
        }
    }
    return oss.str();
}

inline std::string formatearJsonBonito(const std::string &jsonCompacto) {
    std::string resultado;
    int nivel = 0;
    bool enComillas = false;

    for (size_t i = 0; i < jsonCompacto.size(); ++i) {
        char c = jsonCompacto[i];
        if (c == '"' && (i == 0 || jsonCompacto[i - 1] != '\\')) {
            enComillas = !enComillas;
            resultado += c;
        } else if (!enComillas) {
            if ((c == '{' || c == '[') && i + 1 < jsonCompacto.size() &&
                (jsonCompacto[i + 1] == '}' || jsonCompacto[i + 1] == ']')) {
                resultado += c;
                resultado += jsonCompacto[i + 1];
                ++i;
            } else if (c == '{' || c == '[') {
                resultado += c;
                resultado += '\n';
                nivel++;
                resultado.append(nivel * 2, ' ');
            } else if (c == '}' || c == ']') {
                resultado += '\n';
                if (nivel > 0) nivel--;
                resultado.append(nivel * 2, ' ');
                resultado += c;
            } else if (c == ',') {
                resultado += c;
                resultado += '\n';
                resultado.append(nivel * 2, ' ');
            } else if (c == ':') {
                resultado += ": ";
            } else {
                resultado += c;
            }
        } else {
            resultado += c;
        }
    }
    return resultado;
}

#endif
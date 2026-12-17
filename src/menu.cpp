#include <iostream>
#include <fstream>
#include <cctype>
#include <unistd.h>
#include <cstdlib>
#include <limits>
#include <filesystem>
#include "../include/config.h"
#include "../include/estructuras.h"
#include "../include/funciones.h"
#include "../include/menu.h"
#include "../include/palindromo.h"
#include "../include/fx.h"
#include "../include/indiceInvertido.h"

using namespace std;

static void esperarVolver() {
    int opc = 0;
    do {
        cout << "\n1. VOLVER\nOpcion: ";
        if (!(cin >> opc)) {
            if (cin.eof()) return;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Opcion invalida. Ingrese 1 para volver." << endl;
            opc = 0;
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (opc != 1) {
            cout << "Opcion invalida. Ingrese 1 para volver." << endl;
        }
    } while (opc != 1);
}

void mostrarMenuPrincipal(const std::string &usuario, const std::string &perfil) {
    cout << "\n===================================" << endl;
    cout << "        SISTEMA DE GESTION         " << endl;
    cout << "===================================" << endl;
    cout << "Usuario: " << usuario << " | Perfil: " << perfil << endl;
    cout << "=====================================" << endl;
    cout << "1. Admin de usuarios y perfiles" << endl;
    cout << "2. Multiplica matrices NxM" << endl;
    cout << "3. Juego multiplayer" << endl;
    cout << "4. Es palindromo?" << endl;
    cout << "5. Calcular f(x) = x^2 + 2x + 8" << endl;
    cout << "6. CONTEO SOBRE TEXTO" << endl;
    cout << "7. CONTEO SOBRE ARCHIVO" << endl;
    cout << "8. Crear indice invertido" << endl;
    cout << "9. Buscador SistOpe" << endl;
    cout << "10. Análisis de rendimiento del índice invertido" << endl;
    cout << "11. Estadísticas del juego multiplayer" << endl;
    cout << "-----------------------------------" << endl;
    cout << "0. Salir" << endl;
    cout << "===================================" << endl;
    cout << "Seleccione una opcion: ";
}

void realizarConteoArchivo(const string &rutaArchivo) {
    ifstream file(rutaArchivo);
    if (!file.is_open()) {
        cout << "Error: No se pudo abrir el archivo: " << rutaArchivo << endl;
        return;
    }
    int vocales = 0, consonantes = 0, especiales = 0, palabras = 0;
    char c;
    while (file.get(c)) {
        if (isalpha(c)) {
            char lower = tolower(c);
            if (lower == 'a' || lower == 'e' || lower == 'i' || lower == 'o' || lower == 'u') {
                vocales++;
            } else {
                consonantes++;
            }
        } else if (!isspace(c)) {
            especiales++; 
        }
    }
    file.clear();
    file.seekg(0, ios::beg);
    string palabra;
    while (file >> palabra) {
        palabras++;
    }
    file.close();

    cout << "--- Resultados del Conteo ---" << endl;
    cout << "Vocales: " << vocales << endl;
    cout << "Consonantes: " << consonantes << endl;
    cout << "Caracteres especiales: " << especiales << endl;
    cout << "Palabras: " << palabras << endl;
}

void ejecutarOpcion(int opcion, ListaUsuarios &lUsers, ListaPerfiles &lProfiles, const std::string &usuario, const std::string &perfil, const std::string &archivo) {
    switch (opcion) {
        case 1:
            if (perfil != "ADMIN") {
                cout << "Error: Acceso denegado. Solo ADMIN puede entrar." << endl;
            } else {
                cout << "\nAbriendo Administracion de Usuarios..." << endl;
                #ifdef _WIN32
                    system("admin.exe");
                #else
                    system("./admin");
                #endif
            }
            break;
        
        case 2: {
            cout << "\n--- MULTIPLICANDO MATRICES NxM ---" << endl;
            string rutaA, rutaB, separadorStr;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ruta Matriz A: "; getline(cin, rutaA);
            cout << "Ruta Matriz B: "; getline(cin, rutaB);
            cout << "Separador: "; getline(cin, separadorStr);

            #ifdef _WIN32
                string comando = "multi.exe \"" + rutaA + "\" \"" + rutaB + "\" \"" + separadorStr + "\" \"" + usuario + "\" \"" + perfil + "\"";
            #else
                string comando = "./multi \"" + rutaA + "\" \"" + rutaB + "\" \"" + separadorStr + "\" \"" + usuario + "\" \"" + perfil + "\"";
            #endif
            system(comando.c_str());
            break;
        }



        case 3: {
            cout << "\n--- JUEGO ---" << endl;
            cout << "Iniciando el servidor del juego..." << endl;
        
            #ifdef _WIN32
                system("start \"Servidor del juego\" cmd /k servidor.exe");
                system("timeout /t 2 /nobreak > nul");
                system("cliente.exe");
            #else
                system("./servidor > servidor.log 2>&1 &");
                sleep(2);
                system("./cliente");
            #endif
        
            break;
        }


        
        case 4: {
            int opcPal = 0;

            do {
                cout << "\n--- ES PALINDROMO? ---" << endl;
                cout << "1. Validar un texto" << endl;
                cout << "2. Cancelar" << endl;
                cout << "Opcion: ";

                if (!(cin >> opcPal)) {
                    if (cin.eof()) break;
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "\nOpción invalida. Intente nuevamente." << endl;
                    opcPal = 0;
                    continue;
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                if (opcPal == 1) {
                    cout << "Ingrese el texto a validar: ";
                    string texto;
                    getline(cin, texto);

                    if (esPalindromo(texto))
                        cout << "\nResultado: SI es palíndromo." << endl;
                    else
                        cout << "\nResultado: NO es palíndromo." << endl;
                }
                else if (opcPal == 2) {
                    cout << "\nVolviendo al menú principal..." << endl;
                }
                else {
                    cout << "\nOpción invalida. Intente nuevamente." << endl;
                }
            } while (opcPal != 2);

            break;
        }
        
        case 5: {
            cout << "\n--- CALCULAR f(x) = x*x + 2x + 8 ---" << endl;
            cout << "Ingrese el valor de X (numero real): ";
            double x;
            if (!(cin >> x)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Error: debe ingresar un numero." << endl;
                break;
            }
            
            cout << "\nf(" << x << ") = (" << x << "*" << x << ") + (2*" << x << ") + 8" << endl;
            cout << "Resultado: " << calcularFx(x) << endl;
            
            esperarVolver();
            break;
        }
        
        case 6: {
            cout << "\n--- CONTEO SOBRE TEXTO ---" << endl;
            cout << "Analizando archivo: " << archivo << endl;
            realizarConteoArchivo(archivo);
            
            esperarVolver();
            break;
        }
        
        case 7: {
            cout << "\n--- CONTEO SOBRE ARCHIVO ---" << endl;
            cout << "Ruta del archivo a analizar: ";
            string ruta;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            getline(cin, ruta);
            realizarConteoArchivo(ruta);
            
            esperarVolver();
            break;
        }

        case 8: {
            crearIndiceInvertido();

            esperarVolver();
            break;
        }
        case 9: {
            cout << "\n--- BUSCADOR SISTOPE ---" << endl;
            const char* pathBuscador = getenv("PATH_BUSCADOR");
            const char* pathIndice = getenv("INDICE_FILE");
            const char* pathMapa = getenv("MAPA_LIBROS_FILE");

            if (!pathBuscador || string(pathBuscador).empty()) {
                cout << "Error: La variable PATH_BUSCADOR no esta definida en .env." << endl;
                break;
            }
            if (!pathIndice || string(pathIndice).empty()) {
                cout << "Error: La variable INDICE_FILE no esta definida en .env." << endl;
                break;
            }
            if (!pathMapa || string(pathMapa).empty()) {
                cout << "Error: La variable MAPA_LIBROS_FILE no esta definida en .env." << endl;
                break;
            }

            ifstream fIndice(pathIndice);
            if (!fIndice.is_open()) {
                cout << "Error: No se puede leer el indice invertido en '" << pathIndice
                     << "'. Ejecute primero la opcion 8." << endl;
                break;
            }
            fIndice.close();

            ifstream fMapa(pathMapa);
            if (!fMapa.is_open()) {
                cout << "Error: No se puede leer el mapa de libros en '" << pathMapa
                     << "'. Ejecute primero la opcion 8." << endl;
                break;
            }
            fMapa.close();

            string comandoBuscador = "\"" + string(pathBuscador) + "\"";
            int estado = system(comandoBuscador.c_str());
            if (estado != 0) {
                cout << "Aviso: El proceso buscador finalizo con codigo " << estado << "." << endl;
            }

            const char* pathAnalisis = getenv("PATH_ANALISIS_BUSCADOR");
            const char* pathLogBuscador = getenv("PATH_LOG_BUSCADOR");
            const char* pathGraficosBuscador = getenv("PATH_GRAFICOS_BUSCADOR");

            if (!pathAnalisis || string(pathAnalisis).empty() ||
                !pathLogBuscador || string(pathLogBuscador).empty() ||
                !pathGraficosBuscador || string(pathGraficosBuscador).empty()) {
                cout << "Error: Faltan las variables PATH_ANALISIS_BUSCADOR, PATH_LOG_BUSCADOR o PATH_GRAFICOS_BUSCADOR en .env." << endl;
            } else if (!std::filesystem::exists(pathAnalisis)) {
                cout << "Error: No se encontro el analisis del buscador en '" << pathAnalisis << "'." << endl;
            } else if (!std::filesystem::exists(pathLogBuscador)) {
                cout << "Aviso: Aun no existe el log de consultas '" << pathLogBuscador << "', no se generan graficos." << endl;
            } else {
                string comandoAnalisis = "python3 \"" + string(pathAnalisis) + "\" \"" +
                                         string(pathLogBuscador) + "\" \"" + string(pathGraficosBuscador) + "\"";
                if (system(comandoAnalisis.c_str()) != 0) {
                    cout << "Error: El analisis de rendimiento de la cache finalizo con errores." << endl;
                }
            }

            esperarVolver();
            break;
        }

        case 10: {
            const char* envEstadisticasFile = getenv("ESTADISTICAS_FILE");

            if (!envEstadisticasFile || string(envEstadisticasFile).empty()) {
                cerr << "Error: La variable de entorno ESTADISTICAS_FILE no esta definida o es vacia." << endl;
            } else {
                string rutaEstadisticas = envEstadisticasFile;
                std::error_code ec;

                if (!std::filesystem::exists(rutaEstadisticas, ec) || ec) {
                    cerr << "Error: No se encontro el ejecutable de estadisticas en '"
                    << rutaEstadisticas << "'." << endl;
                } else {
                    // Se encierra entre comillas por si la ruta contiene espacios
                    string comando = "\"" + rutaEstadisticas + "\"";
                    int estado = system(comando.c_str());

                    if (estado != 0) {
                        cerr << "Error: La ejecucion del analisis de rendimiento finalizo con errores." << endl;
                    }
                }
            }
            break;
        }

        case 11: {
            cout << "\n--- ESTADISTICAS DEL JUEGO MULTIPLAYER ---" << endl;
            const char* pathPython = getenv("PATH_PYTHON_ESTADISTICAS");
            const char* pathLogJuego = getenv("GAME_LOG_FILE");
            const char* pathGraficosJuego = getenv("PATH_GRAFICOS_JUEGO");

            if (!pathPython || string(pathPython).empty()) {
                cout << "Error: La variable PATH_PYTHON_ESTADISTICAS no esta definida en .env." << endl;
            } else if (!pathLogJuego || string(pathLogJuego).empty()) {
                cout << "Error: La variable GAME_LOG_FILE no esta definida en .env." << endl;
            } else if (!pathGraficosJuego || string(pathGraficosJuego).empty()) {
                cout << "Error: La variable PATH_GRAFICOS_JUEGO no esta definida en .env." << endl;
            } else if (!std::filesystem::exists(pathPython)) {
                cout << "Error: No se encontro el programa de estadisticas en '" << pathPython << "'." << endl;
            } else {
                ifstream fLogJuego(pathLogJuego);
                if (!fLogJuego.is_open()) {
                    cout << "Error: No se puede leer el log del juego en '" << pathLogJuego
                         << "'. Juegue al menos una partida (opcion 3)." << endl;
                } else {
                    fLogJuego.close();
                    string comando = "python3 \"" + string(pathPython) + "\" \"" +
                                     string(pathLogJuego) + "\" \"" + string(pathGraficosJuego) + "\"";
                    if (system(comando.c_str()) != 0) {
                        cout << "Error: La generacion de estadisticas del juego finalizo con errores." << endl;
                    }
                }
            }

            esperarVolver();
            break;
        }
    }
}

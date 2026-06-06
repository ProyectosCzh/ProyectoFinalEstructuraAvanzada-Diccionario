#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>

#ifdef _WIN32
#define strcasecmp _stricmp
#include <windows.h>

static void configurarConsola() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }
}
#endif

#include "include/tabla_hash_listas.hpp"
#include "include/tabla_hash_bst.hpp"

#define ANSI_RESET   "\033[0m"
#define ANSI_ROJO    "\033[31m"
#define ANSI_VERDE   "\033[32m"
#define ANSI_AMARILLO "\033[33m"
#define ANSI_AZUL    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_NEGRITA "\033[1m"

static void leerLinea(char* buffer, int tam) {
    if (fgets(buffer, tam, stdin) != nullptr) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';
    }
}

static bool contienePipe(const char* s) {
    return strchr(s, '|') != nullptr;
}

void procesarComandos(int argc, char* argv[], TablaHashListas& tListas,
                      TablaHashBST& tBST, bool& usarBST);
void ejecutarMenuConsola(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST);

#ifndef MODO_CONSOLA
#include "raylib_wrapper.hpp"
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    configurarConsola();
#endif
    TablaHashListas tablaListas;
    TablaHashBST tablaBST;
    bool usarBST = false;

    if (argc == 1) {
#ifdef MODO_CONSOLA
        ejecutarMenuConsola(tablaListas, tablaBST, usarBST);
#else
        ejecutarRaylib(tablaListas, tablaBST, usarBST);
#endif
    } else if (argc == 2 && strcmp(argv[1], "--cli") == 0) {
        ejecutarMenuConsola(tablaListas, tablaBST, usarBST);
    } else {
        procesarComandos(argc, argv, tablaListas, tablaBST, usarBST);
    }

    return 0;
}

void ejecutarMenuConsola(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST) {
    int opcion = 0;
    char entrada[100];
    char palabra[100];
    char definicion[500];
    char ruta[500];
    while (opcion != 11) {
        printf("\n");
        printf(ANSI_CYAN "============================================\n" ANSI_RESET);
        printf(ANSI_CYAN "     HABLACAMBA - Diccionario Camba        \n" ANSI_RESET);
        printf(ANSI_CYAN "   Habla Popular Camba de Santa Cruz       \n" ANSI_RESET);
        printf(ANSI_CYAN "============================================\n" ANSI_RESET);
        printf("\n");
        printf("Modo actual: ");
        if (usarBST) {
            printf(ANSI_VERDE "v2 - AVL" ANSI_RESET);
            printf(" (v1 - Listas disponible)\n");
        } else {
            printf(ANSI_AZUL "v1 - Listas Enlazadas" ANSI_RESET);
            printf(" (v2 - AVL disponible)\n");
        }
        printf("\n");
        printf("  1. Cargar diccionario desde archivo\n");
        printf("  2. Agregar palabra\n");
        printf("  3. Buscar palabra\n");
        printf("  4. Borrar palabra\n");
        printf("  5. Mostrar estadisticas\n");
        printf("  6. Cambiar modo (v1 <-> v2)\n");
        printf("  7. Comparar rendimiento v1 vs v2\n");
        printf("  8. Guardar diccionario a archivo\n");
        printf("  9. Listar todas las palabras\n");
        printf(" 10. Busqueda parcial por substring\n");
        printf(" 11. Salir\n");
        printf("\nSeleccione una opcion: ");

        if (fgets(entrada, sizeof(entrada), stdin) == nullptr) continue;
        opcion = strtol(entrada, nullptr, 10);

        switch (opcion) {
            case 1: {
                printf("Ruta del archivo (default: data/diccionario.txt): ");
                leerLinea(ruta, sizeof(ruta));
                if (ruta[0] == '\0') {
                    strcpy(ruta, "data/diccionario.txt");
                }
                bool ok1 = tListas.cargar(ruta);
                bool ok2 = tBST.cargar(ruta);
                if (ok1 && ok2) {
                    printf(ANSI_VERDE "OK  Diccionario cargado exitosamente.\n" ANSI_RESET);
                } else {
                    printf(ANSI_ROJO "ERROR  No se pudo cargar el archivo '%s'.\n" ANSI_RESET, ruta);
                }
                break;
            }

            case 2: {
                printf("Palabra: ");
                leerLinea(palabra, sizeof(palabra));
                if (contienePipe(palabra)) {
                    printf(ANSI_ROJO "ERROR  La palabra no puede contener '|'\n" ANSI_RESET);
                    break;
                }
                printf("Definicion: ");
                leerLinea(definicion, sizeof(definicion));
                if (usarBST) {
                    tBST.insertar(palabra, definicion);
                    printf(ANSI_VERDE "OK  Palabra agregada.\n" ANSI_RESET);
                } else {
                    if (tListas.insertar(palabra, definicion)) {
                        printf(ANSI_VERDE "OK  Palabra agregada.\n" ANSI_RESET);
                    } else {
                        printf(ANSI_AMARILLO "ADVERTENCIA  La palabra '%s' ya existe.\n" ANSI_RESET, palabra);
                    }
                }
                break;
            }

            case 3: {
                printf("Palabra a buscar: ");
                leerLinea(palabra, sizeof(palabra));
                const char* r;
                if (usarBST) {
                    r = tBST.buscar(palabra);
                } else {
                    r = tListas.buscar(palabra);
                }
                if (r) {
                    printf(ANSI_VERDE "OK  %s: %s\n" ANSI_RESET, palabra, r);
                } else {
                    printf(ANSI_AMARILLO "ADVERTENCIA  '%s' no encontrada.\n" ANSI_RESET, palabra);
                }
                break;
            }

            case 4: {
                printf("Palabra a eliminar: ");
                leerLinea(palabra, sizeof(palabra));
                bool ok;
                if (usarBST) {
                    ok = tBST.eliminar(palabra);
                } else {
                    ok = tListas.eliminar(palabra);
                }
                if (ok) {
                    printf(ANSI_VERDE "OK  '%s' eliminada.\n" ANSI_RESET, palabra);
                } else {
                    printf(ANSI_AMARILLO "ADVERTENCIA  '%s' no encontrada.\n" ANSI_RESET, palabra);
                }
                break;
            }

            case 5: {
                printf("\n===== v1 - Listas Enlazadas =====\n");
                int total, maxC, minC, totalComp;
                double promC;
                tListas.obtenerEstadisticas(total, maxC, minC, promC, totalComp);
                printf("Total palabras: %d\n", total);
                printf("Colision maxima: %d\n", maxC);
                printf("Colision minima: %d\n", minC);
                printf("Promedio: %.2f palabras/bucket\n", promC);
                printf("Comparaciones: %d\n", totalComp);

                int maxAlt;
                double promAlt;
                printf("\n===== v2 - AVL =====\n");
                tBST.obtenerEstadisticas(total, maxAlt, promAlt, totalComp);
                printf("Total palabras: %d\n", total);
                printf("Altura maxima: %d\n", maxAlt);
                printf("Altura promedio: %.2f\n", promAlt);
                printf("Comparaciones: %d\n", totalComp);
                break;
            }

            case 6:
                usarBST = !usarBST;
                printf(ANSI_VERDE "OK  Modo cambiado a %s\n" ANSI_RESET,
                       usarBST ? "v2 - AVL" : "v1 - Listas Enlazadas");
                break;

            case 7: {
                printf("Palabra a comparar: ");
                leerLinea(palabra, sizeof(palabra));
                tListas.reiniciarComparaciones();
                tBST.reiniciarComparaciones();
                const char* r1 = tListas.buscar(palabra);
                int c1 = tListas.obtenerComparaciones();
                const char* r2 = tBST.buscar(palabra);
                int c2 = tBST.obtenerComparaciones();

                printf("Buscando '%s'...\n", palabra);
                printf("  v1 (Listas): %d comparaciones -> %s\n", c1,
                       r1 ? "encontrada" : "no encontrada");
                printf("  v2 (AVL):    %d comparaciones -> %s\n", c2,
                       r2 ? "encontrada" : "no encontrada");
                if (c2 > 0) {
                    printf("  Mejora: %.1fx\n", (double)c1 / c2);
                }
                break;
            }

            case 8: {
                printf("Ruta de guardado (default: data/diccionario.txt): ");
                leerLinea(ruta, sizeof(ruta));
                if (ruta[0] == '\0') {
                    strcpy(ruta, "data/diccionario.txt");
                }
                bool ok;
                if (usarBST) {
                    ok = tBST.guardar(ruta);
                } else {
                    ok = tListas.guardar(ruta);
                }
                if (ok) {
                    printf(ANSI_VERDE "OK  Diccionario guardado en '%s'.\n" ANSI_RESET, ruta);
                } else {
                    printf(ANSI_ROJO "ERROR  No se pudo guardar el archivo.\n" ANSI_RESET);
                }
                break;
            }

            case 9: {
                ParClaveValor** lista = nullptr;
                int total = 0;
                if (usarBST) {
                    tBST.listarTodas(lista, total);
                } else {
                    tListas.listarTodas(lista, total);
                }
                printf("Total: %d palabras\n", total);
                for (int i = 0; i < total; i++) {
                    printf("%4d. %s: %s\n", i + 1, lista[i]->clave, lista[i]->valor);
                }
                delete[] lista;
                break;
            }

            case 10: {
                printf("Substring a buscar: ");
                leerLinea(palabra, sizeof(palabra));
                ParClaveValor** resultados = nullptr;
                int n = 0;
                if (usarBST) {
                    n = tBST.buscarParcial(palabra, resultados);
                } else {
                    n = tListas.buscarParcial(palabra, resultados);
                }
                printf("Coincidencias: %d\n", n);
                for (int i = 0; i < n; i++) {
                    printf("%4d. %s: %s\n", i + 1,
                           resultados[i]->clave, resultados[i]->valor);
                }
                delete[] resultados;
                break;
            }

            case 11:
                printf("Gracias por usar HablaCamba.\n");
                break;

            default:
                printf(ANSI_ROJO "ERROR  Opcion invalida.\n" ANSI_RESET);
                break;
        }
    }
}

void procesarComandos(int argc, char* argv[], TablaHashListas& tListas,
                      TablaHashBST& tBST, bool& usarBST) {

    if (argc < 2) {
        printf("Uso: hablacamba.exe <comando> [argumentos]\n");
        return;
    }

    if (strcmp(argv[1], "cargar") == 0) {
        if (argc < 3) { printf("Uso: cargar <ruta>\n"); return; }
        bool ok1 = tListas.cargar(argv[2]);
        bool ok2 = tBST.cargar(argv[2]);
        printf(ok1 && ok2 ? "OK  Diccionario cargado.\n" : "ERROR  Error al cargar.\n");

    } else if (strcmp(argv[1], "buscar") == 0) {
        if (argc < 3) { printf("Uso: buscar <palabra>\n"); return; }
        const char* r;
        if (usarBST) {
            r = tBST.buscar(argv[2]);
        } else {
            r = tListas.buscar(argv[2]);
        }
        if (r) {
            printf("%s: %s\n", argv[2], r);
        } else {
            printf("'%s' no encontrada.\n", argv[2]);
        }

    } else if (strcmp(argv[1], "agregar") == 0) {
        if (argc < 4) { printf("Uso: agregar <palabra> <definicion>\n"); return; }
        if (contienePipe(argv[2])) {
            printf("ERROR  La palabra no puede contener '|'\n"); return;
        }
        if (usarBST) {
            tBST.insertar(argv[2], argv[3]);
            printf("OK  Palabra agregada.\n");
        } else {
            if (tListas.insertar(argv[2], argv[3])) {
                printf("OK  Palabra agregada.\n");
            } else {
                printf("ADVERTENCIA  La palabra ya existe.\n");
            }
        }

    } else if (strcmp(argv[1], "eliminar") == 0) {
        if (argc < 3) { printf("Uso: eliminar <palabra>\n"); return; }
        bool ok = usarBST ? tBST.eliminar(argv[2]) : tListas.eliminar(argv[2]);
        printf(ok ? "OK  '%s' eliminada.\n" : "ADVERTENCIA  '%s' no encontrada.\n", argv[2]);

    } else if (strcmp(argv[1], "estadisticas") == 0) {
        int t, max, min, tc;
        double p;
        printf("===== v1 - Listas Enlazadas =====\n");
        tListas.obtenerEstadisticas(t, max, min, p, tc);
        printf("Total: %d, Max: %d, Min: %d, Prom: %.2f, Comp: %d\n", t, max, min, p, tc);
        int maxAlt;
        double promAlt;
        printf("===== v2 - AVL =====\n");
        tBST.obtenerEstadisticas(t, maxAlt, promAlt, tc);
        printf("Total: %d, Max Alt: %d, Prom Alt: %.2f, Comp: %d\n", t, maxAlt, promAlt, tc);

    } else if (strcmp(argv[1], "comparar") == 0) {
        if (argc < 3) { printf("Uso: comparar <palabra>\n"); return; }
        tListas.reiniciarComparaciones();
        tBST.reiniciarComparaciones();
        const char* r1 = tListas.buscar(argv[2]);
        int c1 = tListas.obtenerComparaciones();
        const char* r2 = tBST.buscar(argv[2]);
        int c2 = tBST.obtenerComparaciones();
        printf("Buscando '%s'...\n", argv[2]);
        printf("  v1: %d comp -> %s\n", c1, r1 ? "encontrada" : "no encontrada");
        printf("  v2: %d comp -> %s\n", c2, r2 ? "encontrada" : "no encontrada");
        if (c2 > 0) printf("  Mejora: %.1fx\n", (double)c1 / c2);

    } else if (strcmp(argv[1], "modo") == 0) {
        if (argc < 3) { printf("Uso: modo <listas|avl>\n"); return; }
        if (strcmp(argv[2], "listas") == 0) { usarBST = false; printf("Modo: v1 - Listas\n"); }
        else if (strcmp(argv[2], "avl") == 0) { usarBST = true; printf("Modo: v2 - AVL\n"); }
        else { printf("Modo invalido. Use 'listas' o 'avl'.\n"); }

    } else if (strcmp(argv[1], "listar") == 0) {
        ParClaveValor** lista = nullptr;
        int total = 0;
        if (usarBST) tBST.listarTodas(lista, total);
        else tListas.listarTodas(lista, total);
        for (int i = 0; i < total; i++) {
            printf("%s: %s\n", lista[i]->clave, lista[i]->valor);
        }
        delete[] lista;

    } else if (strcmp(argv[1], "buscarparcial") == 0) {
        if (argc < 3) { printf("Uso: buscarparcial <substring>\n"); return; }
        ParClaveValor** resultados = nullptr;
        int n = usarBST ? tBST.buscarParcial(argv[2], resultados)
                        : tListas.buscarParcial(argv[2], resultados);
        printf("Coincidencias: %d\n", n);
        for (int i = 0; i < n; i++) {
            printf("%s: %s\n", resultados[i]->clave, resultados[i]->valor);
        }
        delete[] resultados;

    } else if (strcmp(argv[1], "guardar") == 0) {
        if (argc < 3) { printf("Uso: guardar <ruta>\n"); return; }
        bool ok = usarBST ? tBST.guardar(argv[2]) : tListas.guardar(argv[2]);
        printf(ok ? "OK  Guardado.\n" : "ERROR  Error al guardar.\n");

    } else if (strcmp(argv[1], "ayuda") == 0 || strcmp(argv[1], "help") == 0) {
        printf("Comandos disponibles:\n");
        printf("  cargar <ruta>           Cargar diccionario\n");
        printf("  buscar <palabra>        Buscar palabra\n");
        printf("  agregar <palabra> <def> Agregar palabra\n");
        printf("  eliminar <palabra>      Eliminar palabra\n");
        printf("  estadisticas            Mostrar metricas\n");
        printf("  comparar <palabra>      Comparar rendimiento v1 vs v2\n");
        printf("  modo <listas|avl>       Cambiar modo activo\n");
        printf("  listar                  Listar todas las palabras\n");
        printf("  buscarparcial <substr>  Busqueda por substring\n");
        printf("  guardar <ruta>          Guardar diccionario\n");
        printf("  ayuda                   Mostrar esta ayuda\n");

    } else {
        printf("Comando desconocido: '%s'. Use 'ayuda' para ver los comandos.\n", argv[1]);
    }
}

#include "raylib_wrapper.hpp"
#include <cstdio>
#include <cstring>
#include <cctype>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

#include "raylib.h"

struct Boton {
    Rectangle rect;
    const char* texto;
    Color colorNormal;
    Color colorHover;
    Color colorTexto;
};

struct CampoTexto {
    Rectangle rect;
    char texto[256];
    int longitud;
    bool activo;
};

static bool dibujarBoton(Boton& btn) {
    Vector2 mouse = GetMousePosition();
    bool hovering = CheckCollisionPointRec(mouse, btn.rect);
    Color color = hovering ? btn.colorHover : btn.colorNormal;

    DrawRectangleRec(btn.rect, color);
    DrawRectangleLinesEx(btn.rect, 2, DARKGRAY);

    int fontSize = 20;
    int textWidth = MeasureText(btn.texto, fontSize);
    DrawText(btn.texto,
             btn.rect.x + (btn.rect.width - textWidth) / 2,
             btn.rect.y + (btn.rect.height - fontSize) / 2,
             fontSize, btn.colorTexto);

    return hovering && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

static void manejarCampoTexto(CampoTexto& campo) {
    Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        campo.activo = CheckCollisionPointRec(mouse, campo.rect);
    }
    if (campo.activo) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= 32 && key <= 126 && campo.longitud < 255) {
                campo.texto[campo.longitud] = (char)key;
                campo.longitud++;
                campo.texto[campo.longitud] = '\0';
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && campo.longitud > 0) {
            campo.longitud--;
            campo.texto[campo.longitud] = '\0';
        }
    }
}

void ejecutarRaylib(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST) {
    const int ancho = 1024, alto = 768;
    InitWindow(ancho, alto, "HablaCamba - Diccionario del Habla Popular Camba");
    SetTargetFPS(60);

    CampoTexto campoBusqueda = { {250, 50, 400, 30}, "", 0, false };
    Boton btnBuscar = { {660, 50, 100, 30}, "Buscar", BLUE, DARKBLUE, WHITE };
    Boton btnParcial = { {770, 50, 120, 30}, "Parcial", BLUE, DARKBLUE, WHITE };
    Boton btnCargar = { {10, 100, 200, 35}, "Cargar Diccionario", GRAY, DARKGRAY, WHITE };
    Boton btnAgregar = { {10, 145, 200, 35}, "Agregar Palabra", GRAY, DARKGRAY, WHITE };
    Boton btnEliminar = { {10, 190, 200, 35}, "Eliminar Palabra", GRAY, DARKGRAY, WHITE };
    Boton btnEstadisticas = { {10, 235, 200, 35}, "Estadisticas", GRAY, DARKGRAY, WHITE };
    Boton btnGuardar = { {10, 280, 200, 35}, "Guardar", GRAY, DARKGRAY, WHITE };
    Boton btnToggle = { {10, 325, 200, 35}, "Cambiar a v2", GREEN, DARKGREEN, WHITE };
    Boton btnListar = { {10, 370, 200, 35}, "Listar Todas", GRAY, DARKGRAY, WHITE };

    CampoTexto campoAgregarPalabra = { {250, 100, 400, 30}, "", 0, false };
    CampoTexto campoAgregarDef = { {250, 140, 400, 30}, "", 0, false };
    bool mostrandoFormularioAgregar = false;

    char estado[512] = "Bienvenido a HablaCamba. Cargue un diccionario para empezar.";
    int scrollOffset = 0;

    ParClaveValor** listaMostrada = nullptr;
    int totalMostradas = 0;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("HablaCamba - Diccionario del Habla Popular Camba", 10, 10, 24, DARKBLUE);

        DrawText("Modo: ", 10, 55, 18, DARKGRAY);
        if (usarBST) {
            DrawText("v2 - AVL", 60, 55, 18, GREEN);
        } else {
            DrawText("v1 - Listas", 60, 55, 18, BLUE);
        }

        manejarCampoTexto(campoBusqueda);

        if (dibujarBoton(btnBuscar)) {
            if (campoBusqueda.texto[0] != '\0') {
                const char* res = usarBST ? tBST.buscar(campoBusqueda.texto)
                                          : tListas.buscar(campoBusqueda.texto);
                if (res) {
                    snprintf(estado, sizeof(estado), "%s: %s", campoBusqueda.texto, res);
                } else {
                    snprintf(estado, sizeof(estado), "'%s' no encontrada", campoBusqueda.texto);
                }
            }
        }

        if (dibujarBoton(btnParcial)) {
            if (campoBusqueda.texto[0] != '\0') {
                delete[] listaMostrada;
                listaMostrada = nullptr;
                if (usarBST) {
                    totalMostradas = tBST.buscarParcial(campoBusqueda.texto, listaMostrada);
                } else {
                    totalMostradas = tListas.buscarParcial(campoBusqueda.texto, listaMostrada);
                }
                snprintf(estado, sizeof(estado), "Busqueda parcial: %d resultados para '%s'",
                         totalMostradas, campoBusqueda.texto);
                scrollOffset = 0;
            }
        }

        if (dibujarBoton(btnCargar)) {
            if (tListas.cargar("data/diccionario.txt") &&
                tBST.cargar("data/diccionario.txt")) {
                snprintf(estado, sizeof(estado), "Diccionario cargado exitosamente.");
            } else {
                snprintf(estado, sizeof(estado), "Error al cargar el diccionario.");
            }
        }

        if (dibujarBoton(btnAgregar)) {
            mostrandoFormularioAgregar = !mostrandoFormularioAgregar;
            if (mostrandoFormularioAgregar) {
                campoAgregarPalabra.texto[0] = '\0';
                campoAgregarPalabra.longitud = 0;
                campoAgregarDef.texto[0] = '\0';
                campoAgregarDef.longitud = 0;
            }
        }

        if (mostrandoFormularioAgregar) {
            DrawText("Palabra:", 250, 85, 18, DARKGRAY);
            manejarCampoTexto(campoAgregarPalabra);
            DrawRectangleRec(campoAgregarPalabra.rect, campoAgregarPalabra.activo ? WHITE : LIGHTGRAY);
            DrawRectangleLinesEx(campoAgregarPalabra.rect, 2, DARKGRAY);
            DrawText(campoAgregarPalabra.texto, campoAgregarPalabra.rect.x + 5,
                     campoAgregarPalabra.rect.y + 5, 20, BLACK);

            DrawText("Definicion:", 250, 125, 18, DARKGRAY);
            manejarCampoTexto(campoAgregarDef);
            DrawRectangleRec(campoAgregarDef.rect, campoAgregarDef.activo ? WHITE : LIGHTGRAY);
            DrawRectangleLinesEx(campoAgregarDef.rect, 2, DARKGRAY);
            DrawText(campoAgregarDef.texto, campoAgregarDef.rect.x + 5,
                     campoAgregarDef.rect.y + 5, 20, BLACK);

            Boton btnConfirmar = { {250, 180, 150, 30}, "Confirmar", GREEN, DARKGREEN, WHITE };
            if (dibujarBoton(btnConfirmar)) {
                if (campoAgregarPalabra.texto[0] != '\0' && campoAgregarDef.texto[0] != '\0') {
                    if (strchr(campoAgregarPalabra.texto, '|') != nullptr) {
                        snprintf(estado, sizeof(estado), "Error: La palabra no puede contener '|'");
                    } else {
                        if (usarBST) {
                            tBST.insertar(campoAgregarPalabra.texto, campoAgregarDef.texto);
                            snprintf(estado, sizeof(estado), "Palabra '%s' agregada.", campoAgregarPalabra.texto);
                        } else {
                            if (tListas.insertar(campoAgregarPalabra.texto, campoAgregarDef.texto)) {
                                snprintf(estado, sizeof(estado), "Palabra '%s' agregada.", campoAgregarPalabra.texto);
                            } else {
                                snprintf(estado, sizeof(estado), "La palabra '%s' ya existe.", campoAgregarPalabra.texto);
                            }
                        }
                        mostrandoFormularioAgregar = false;
                    }
                }
            }
        }

        if (dibujarBoton(btnEliminar)) {
            if (campoBusqueda.texto[0] != '\0') {
                bool ok = usarBST ? tBST.eliminar(campoBusqueda.texto)
                                  : tListas.eliminar(campoBusqueda.texto);
                if (ok) {
                    snprintf(estado, sizeof(estado), "'%s' eliminada.", campoBusqueda.texto);
                } else {
                    snprintf(estado, sizeof(estado), "'%s' no encontrada.", campoBusqueda.texto);
                }
            }
        }

        if (dibujarBoton(btnEstadisticas)) {
            int total, maxC, minC, totalComp;
            double promC;
            tListas.obtenerEstadisticas(total, maxC, minC, promC, totalComp);
            int maxAlt;
            double promAlt;
            tBST.obtenerEstadisticas(total, maxAlt, promAlt, totalComp);
            snprintf(estado, sizeof(estado),
                     "v1: %d palabras, max colision: %d | v2: %d palabras, max altura: %d",
                     total, maxC, total, maxAlt);
        }

        if (dibujarBoton(btnGuardar)) {
            bool ok = usarBST ? tBST.guardar("data/diccionario.txt")
                              : tListas.guardar("data/diccionario.txt");
            snprintf(estado, sizeof(estado), ok ? "Diccionario guardado." : "Error al guardar.");
        }

        if (dibujarBoton(btnToggle)) {
            usarBST = !usarBST;
            const char* nuevoTexto = usarBST ? "Cambiar a v1 (Listas)" : "Cambiar a v2 (AVL)";
            btnToggle.texto = nuevoTexto;
            Color verdeOscuro = {0, 100, 0, 255};
            Color verdeMedio = {0, 150, 0, 255};
            btnToggle.colorNormal = usarBST ? verdeOscuro : GREEN;
            btnToggle.colorHover = usarBST ? DARKGREEN : verdeMedio;
            snprintf(estado, sizeof(estado), "Modo: %s",
                     usarBST ? "v2 - AVL" : "v1 - Listas Enlazadas");
        }

        if (dibujarBoton(btnListar)) {
            delete[] listaMostrada;
            listaMostrada = nullptr;
            if (usarBST) {
                tBST.listarTodas(listaMostrada, totalMostradas);
            } else {
                tListas.listarTodas(listaMostrada, totalMostradas);
            }
            snprintf(estado, sizeof(estado), "Mostrando todas las palabras (%d)", totalMostradas);
            scrollOffset = 0;
        }

        int scrollAreaTop = 420;
        int scrollAreaHeight = alto - scrollAreaTop - 50;

        if (totalMostradas > 0 && listaMostrada != nullptr) {
            DrawText("Resultados:", 250, scrollAreaTop - 20, 18, DARKGRAY);

            int yPos = scrollAreaTop;
            int numVisible = scrollAreaHeight / 20;
            int inicio = scrollOffset;
            int fin = inicio + numVisible;
            if (fin > totalMostradas) fin = totalMostradas;

            for (int i = inicio; i < fin; i++) {
                char linea[600];
                snprintf(linea, sizeof(linea), "%s: %s",
                         listaMostrada[i]->clave, listaMostrada[i]->valor);
                if (strlen(linea) > 80) {
                    linea[79] = '.';
                    linea[80] = '.';
                    linea[81] = '.';
                    linea[82] = '\0';
                }
                DrawText(linea, 250, yPos, 16, BLACK);
                yPos += 20;
            }

            if (totalMostradas > numVisible) {
                DrawText("(Use rueda del mouse para scroll)", 250, alto - 45, 14, GRAY);
                int wheel = GetMouseWheelMove();
                if (wheel < 0) scrollOffset += 3;
                if (wheel > 0) scrollOffset -= 3;
                if (scrollOffset < 0) scrollOffset = 0;
                if (scrollOffset > totalMostradas - numVisible) scrollOffset = totalMostradas - numVisible;
            }
        }

        DrawRectangle(0, alto - 40, ancho, 40, LIGHTGRAY);
        DrawText(estado, 10, alto - 35, 16, DARKGRAY);

        EndDrawing();
    }

    delete[] listaMostrada;
    CloseWindow();
}

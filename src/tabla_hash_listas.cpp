#include "tabla_hash_listas.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

int compararParClaveValor(const void* a, const void* b) {
    const ParClaveValor* pa = *(const ParClaveValor**)a;
    const ParClaveValor* pb = *(const ParClaveValor**)b;
    return strcasecmp(pa->clave, pb->clave);
}

static bool contieneSubstring(const char* texto, const char* substr) {
    if (!*substr) return true;
    for (; *texto; texto++) {
        if (tolower((unsigned char)*texto) == tolower((unsigned char)*substr)) {
            const char* h = texto;
            const char* n = substr;
            while (*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
                h++; n++;
            }
            if (!*n) return true;
        }
    }
    return false;
}

TablaHashListas::TablaHashListas() {
    for (int i = 0; i < TAM_TABLA; i++) {
        tabla[i] = nullptr;
    }
    comparaciones = 0;
}

TablaHashListas::~TablaHashListas() {
    vaciar();
}

int TablaHashListas::hash(const char* clave) const {
    int suma = 0;
    for (int i = 0; clave[i] != '\0'; i++) {
        suma += static_cast<unsigned char>(clave[i]);
    }
    return suma % TAM_TABLA;
}

bool TablaHashListas::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);

    ParClaveValor* actual = tabla[idx];
    while (actual != nullptr) {
        if (strcasecmp(actual->clave, clave) == 0) {
            return false;
        }
        actual = actual->siguiente;
    }

    ParClaveValor* nuevo = new ParClaveValor(clave, valor);
    nuevo->siguiente = tabla[idx];
    tabla[idx] = nuevo;
    return true;
}

const char* TablaHashListas::buscar(const char* clave) {
    int idx = hash(clave);
    ParClaveValor* actual = tabla[idx];
    while (actual != nullptr) {
        comparaciones++;
        if (strcasecmp(actual->clave, clave) == 0) {
            return actual->valor;
        }
        actual = actual->siguiente;
    }
    return nullptr;
}

bool TablaHashListas::eliminar(const char* clave) {
    int idx = hash(clave);
    if (tabla[idx] == nullptr) return false;

    if (strcasecmp(tabla[idx]->clave, clave) == 0) {
        ParClaveValor* temp = tabla[idx];
        tabla[idx] = tabla[idx]->siguiente;
        delete temp;
        return true;
    }

    ParClaveValor* actual = tabla[idx];
    while (actual->siguiente != nullptr) {
        if (strcasecmp(actual->siguiente->clave, clave) == 0) {
            ParClaveValor* temp = actual->siguiente;
            actual->siguiente = actual->siguiente->siguiente;
            delete temp;
            return true;
        }
        actual = actual->siguiente;
    }

    return false;
}

bool TablaHashListas::cargar(const char* rutaArchivo) {
    FILE* archivo = fopen(rutaArchivo, "r");
    if (archivo == nullptr) return false;

    char linea[1024];
    int numLinea = 0;

    while (fgets(linea, sizeof(linea), archivo) != nullptr) {
        numLinea++;

        size_t len = strlen(linea);
        if (len > 0 && linea[len - 1] == '\n') linea[len - 1] = '\0';
        if (linea[0] == '\0') continue;

        char* separador = strchr(linea, '|');
        if (separador == nullptr) {
            fprintf(stderr, "Advertencia: Linea %d ignorada (formato invalido)\n", numLinea);
            continue;
        }

        *separador = '\0';
        char* palabra = linea;
        char* definicion = separador + 1;

        if (palabra[0] == '\0') {
            fprintf(stderr, "Advertencia: Linea %d ignorada (palabra vacia)\n", numLinea);
            continue;
        }

        insertar(palabra, definicion);
    }

    fclose(archivo);
    return true;
}

bool TablaHashListas::guardar(const char* rutaArchivo) {
    FILE* archivo = fopen(rutaArchivo, "w");
    if (archivo == nullptr) return false;

    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            fprintf(archivo, "%s|%s\n", actual->clave, actual->valor);
            actual = actual->siguiente;
        }
    }

    fclose(archivo);
    return true;
}

void TablaHashListas::obtenerEstadisticas(int& totalPalabras, int& maxColisiones,
                                           int& minColisiones, double& promColisiones,
                                           int& totalComparaciones) const {
    totalPalabras = 0;
    maxColisiones = 0;
    minColisiones = 1000000;
    totalComparaciones = comparaciones;

    for (int i = 0; i < TAM_TABLA; i++) {
        int count = 0;
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            count++;
            actual = actual->siguiente;
        }
        totalPalabras += count;
        if (count > maxColisiones) maxColisiones = count;
        if (count < minColisiones) minColisiones = count;
    }

    promColisiones = (double)totalPalabras / TAM_TABLA;
    if (minColisiones == 1000000) minColisiones = 0;
}

void TablaHashListas::vaciar() {
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            ParClaveValor* temp = actual;
            actual = actual->siguiente;
            delete temp;
        }
        tabla[i] = nullptr;
    }
    comparaciones = 0;
}

int TablaHashListas::obtenerComparaciones() const {
    return comparaciones;
}

void TablaHashListas::reiniciarComparaciones() {
    comparaciones = 0;
}

void TablaHashListas::listarTodas(ParClaveValor**& lista, int& total) {
    total = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            total++;
            actual = actual->siguiente;
        }
    }

    lista = new ParClaveValor*[total];
    int idx = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            lista[idx++] = actual;
            actual = actual->siguiente;
        }
    }

    qsort(lista, total, sizeof(ParClaveValor*), compararParClaveValor);
}

int TablaHashListas::buscarParcial(const char* substr, ParClaveValor**& resultados) {
    int count = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            if (contieneSubstring(actual->clave, substr)) {
                count++;
            }
            actual = actual->siguiente;
        }
    }

    if (count == 0) {
        resultados = nullptr;
        return 0;
    }

    resultados = new ParClaveValor*[count];
    int idx = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            if (contieneSubstring(actual->clave, substr)) {
                resultados[idx++] = actual;
            }
            actual = actual->siguiente;
        }
    }

    qsort(resultados, count, sizeof(ParClaveValor*), compararParClaveValor);
    return count;
}

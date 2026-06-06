#include "tabla_hash_bst.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

extern int compararParClaveValor(const void* a, const void* b);

TablaHashBST::TablaHashBST() {
    for (int i = 0; i < TAM_TABLA; i++) {
        arboles[i] = new ArbolAVL();
    }
    comparaciones = 0;
}

TablaHashBST::~TablaHashBST() {
    for (int i = 0; i < TAM_TABLA; i++) {
        delete arboles[i];
    }
}

int TablaHashBST::hash(const char* clave) const {
    int suma = 0;
    for (int i = 0; clave[i] != '\0'; i++) {
        suma += static_cast<unsigned char>(clave[i]);
    }
    return suma % TAM_TABLA;
}

bool TablaHashBST::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);
    int compAntes = arboles[idx]->obtenerComparaciones();
    arboles[idx]->insertar(clave, valor);
    comparaciones += (arboles[idx]->obtenerComparaciones() - compAntes);
    return true;
}

const char* TablaHashBST::buscar(const char* clave) {
    int idx = hash(clave);
    comparaciones += arboles[idx]->obtenerComparaciones();
    arboles[idx]->reiniciarComparaciones();
    const char* resultado = arboles[idx]->buscar(clave);
    comparaciones += arboles[idx]->obtenerComparaciones();
    arboles[idx]->reiniciarComparaciones();
    return resultado;
}

bool TablaHashBST::eliminar(const char* clave) {
    int idx = hash(clave);
    return arboles[idx]->eliminar(clave);
}

bool TablaHashBST::cargar(const char* rutaArchivo) {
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
        if (linea[0] == '\0') {
            fprintf(stderr, "Advertencia: Linea %d ignorada (palabra vacia)\n", numLinea);
            continue;
        }
        insertar(linea, separador + 1);
    }

    fclose(archivo);
    return true;
}

bool TablaHashBST::guardar(const char* rutaArchivo) {
    FILE* archivo = fopen(rutaArchivo, "w");
    if (archivo == nullptr) return false;

    ParClaveValor** lista = nullptr;
    int total = 0;
    listarTodas(lista, total);

    for (int i = 0; i < total; i++) {
        fprintf(archivo, "%s|%s\n", lista[i]->clave, lista[i]->valor);
    }

    delete[] lista;
    fclose(archivo);
    return true;
}

void TablaHashBST::obtenerEstadisticas(int& totalPalabras, int& maxAltura,
                                        double& promAltura,
                                        int& totalComparaciones) const {
    totalPalabras = 0;
    maxAltura = 0;
    double sumaAlturas = 0;
    int bucketsOcupados = 0;
    totalComparaciones = comparaciones;

    for (int i = 0; i < TAM_TABLA; i++) {
        int nodos = arboles[i]->contarNodos();
        int altura = arboles[i]->obtenerAltura();
        totalPalabras += nodos;
        if (nodos > 0) {
            if (altura > maxAltura) maxAltura = altura;
            sumaAlturas += altura;
            bucketsOcupados++;
        }
    }

    promAltura = (bucketsOcupados > 0) ? sumaAlturas / bucketsOcupados : 0.0;
}

void TablaHashBST::vaciar() {
    for (int i = 0; i < TAM_TABLA; i++) {
        arboles[i]->vaciar();
    }
    comparaciones = 0;
}

int TablaHashBST::obtenerComparaciones() const {
    return comparaciones;
}

void TablaHashBST::reiniciarComparaciones() {
    comparaciones = 0;
}

void TablaHashBST::listarTodas(ParClaveValor**& lista, int& total) {
    total = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        total += arboles[i]->contarNodos();
    }

    if (total == 0) {
        lista = nullptr;
        return;
    }

    ParClaveValor** temporal = new ParClaveValor*[total];
    int idx = 0;

    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor** sublista = nullptr;
        int subtotal = 0;
        arboles[i]->obtenerPalabras(sublista, subtotal);
        for (int j = 0; j < subtotal; j++) {
            temporal[idx++] = sublista[j];
        }
        delete[] sublista;
    }

    qsort(temporal, total, sizeof(ParClaveValor*), compararParClaveValor);
    lista = temporal;
}

int TablaHashBST::buscarParcial(const char* substr, ParClaveValor**& resultados) {
    int count = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor** subresultados = nullptr;
        int n = arboles[i]->buscarParcial(substr, subresultados);
        count += n;
        delete[] subresultados;
    }

    if (count == 0) {
        resultados = nullptr;
        return 0;
    }

    resultados = new ParClaveValor*[count];
    int idx = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor** subresultados = nullptr;
        int n = arboles[i]->buscarParcial(substr, subresultados);
        for (int j = 0; j < n; j++) {
            resultados[idx++] = subresultados[j];
        }
        delete[] subresultados;
    }

    qsort(resultados, count, sizeof(ParClaveValor*), compararParClaveValor);
    return count;
}

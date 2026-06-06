#include "arbol_avl.hpp"
#include <cstring>
#include <cctype>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

ArbolAVL::ArbolAVL() {
    raiz = nullptr;
    comparaciones = 0;
}

ArbolAVL::~ArbolAVL() {
    vaciar();
}

int ArbolAVL::altura(ParClaveValor* nodo) {
    if (nodo == nullptr) return 0;
    return nodo->altura;
}

int ArbolAVL::factorBalance(ParClaveValor* nodo) {
    if (nodo == nullptr) return 0;
    return altura(nodo->izquierdo) - altura(nodo->derecho);
}

int ArbolAVL::max(int a, int b) {
    return (a > b) ? a : b;
}

ParClaveValor* ArbolAVL::rotacionDerecha(ParClaveValor* y) {
    ParClaveValor* x = y->izquierdo;
    ParClaveValor* T2 = x->derecho;

    x->derecho = y;
    y->izquierdo = T2;

    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));
    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));

    return x;
}

ParClaveValor* ArbolAVL::rotacionIzquierda(ParClaveValor* x) {
    ParClaveValor* y = x->derecho;
    ParClaveValor* T2 = y->izquierdo;

    y->izquierdo = x;
    x->derecho = T2;

    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));
    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));

    return y;
}

ParClaveValor* ArbolAVL::rotacionLR(ParClaveValor* z) {
    z->izquierdo = rotacionIzquierda(z->izquierdo);
    return rotacionDerecha(z);
}

ParClaveValor* ArbolAVL::rotacionRL(ParClaveValor* z) {
    z->derecho = rotacionDerecha(z->derecho);
    return rotacionIzquierda(z);
}

ParClaveValor* ArbolAVL::insertarAVL(ParClaveValor* nodo, const char* clave, const char* valor) {
    if (nodo == nullptr) {
        return new ParClaveValor(clave, valor);
    }

    int cmp = strcmp(clave, nodo->clave);
    if (cmp < 0) {
        nodo->izquierdo = insertarAVL(nodo->izquierdo, clave, valor);
    } else if (cmp > 0) {
        nodo->derecho = insertarAVL(nodo->derecho, clave, valor);
    } else {
        return nodo;
    }

    nodo->altura = 1 + max(altura(nodo->izquierdo), altura(nodo->derecho));

    int balance = factorBalance(nodo);

    if (balance > 1 && strcmp(clave, nodo->izquierdo->clave) < 0) {
        return rotacionDerecha(nodo);
    }

    if (balance < -1 && strcmp(clave, nodo->derecho->clave) > 0) {
        return rotacionIzquierda(nodo);
    }

    if (balance > 1 && strcmp(clave, nodo->izquierdo->clave) > 0) {
        nodo->izquierdo = rotacionIzquierda(nodo->izquierdo);
        return rotacionDerecha(nodo);
    }

    if (balance < -1 && strcmp(clave, nodo->derecho->clave) < 0) {
        nodo->derecho = rotacionDerecha(nodo->derecho);
        return rotacionIzquierda(nodo);
    }

    return nodo;
}

void ArbolAVL::insertar(const char* clave, const char* valor) {
    raiz = insertarAVL(raiz, clave, valor);
}

ParClaveValor* ArbolAVL::buscarAVL(ParClaveValor* nodo, const char* clave) {
    if (nodo == nullptr) return nullptr;
    comparaciones++;
    int cmp = strcasecmp(clave, nodo->clave);
    if (cmp == 0) {
        return nodo;
    } else if (cmp < 0) {
        return buscarAVL(nodo->izquierdo, clave);
    } else {
        return buscarAVL(nodo->derecho, clave);
    }
}

const char* ArbolAVL::buscar(const char* clave) {
    ParClaveValor* resultado = buscarAVL(raiz, clave);
    return (resultado != nullptr) ? resultado->valor : nullptr;
}

ParClaveValor* ArbolAVL::minValor(ParClaveValor* nodo) {
    ParClaveValor* actual = nodo;
    while (actual && actual->izquierdo != nullptr) {
        actual = actual->izquierdo;
    }
    return actual;
}

ParClaveValor* ArbolAVL::eliminarAVL(ParClaveValor* nodo, const char* clave) {
    if (nodo == nullptr) return nullptr;

    int cmp = strcmp(clave, nodo->clave);
    if (cmp < 0) {
        nodo->izquierdo = eliminarAVL(nodo->izquierdo, clave);
    } else if (cmp > 0) {
        nodo->derecho = eliminarAVL(nodo->derecho, clave);
    } else {
        if (nodo->izquierdo == nullptr && nodo->derecho == nullptr) {
            delete nodo;
            return nullptr;
        } else if (nodo->izquierdo == nullptr) {
            ParClaveValor* temp = nodo->derecho;
            delete nodo;
            return temp;
        } else if (nodo->derecho == nullptr) {
            ParClaveValor* temp = nodo->izquierdo;
            delete nodo;
            return temp;
        } else {
            ParClaveValor* sucesor = minValor(nodo->derecho);
            strncpy(nodo->clave, sucesor->clave, 99);
            nodo->clave[99] = '\0';
            strncpy(nodo->valor, sucesor->valor, 499);
            nodo->valor[499] = '\0';
            nodo->derecho = eliminarAVL(nodo->derecho, sucesor->clave);
        }
    }

    if (nodo == nullptr) return nullptr;

    nodo->altura = 1 + max(altura(nodo->izquierdo), altura(nodo->derecho));

    int balance = factorBalance(nodo);

    if (balance > 1 && factorBalance(nodo->izquierdo) >= 0) {
        return rotacionDerecha(nodo);
    }

    if (balance > 1 && factorBalance(nodo->izquierdo) < 0) {
        nodo->izquierdo = rotacionIzquierda(nodo->izquierdo);
        return rotacionDerecha(nodo);
    }

    if (balance < -1 && factorBalance(nodo->derecho) <= 0) {
        return rotacionIzquierda(nodo);
    }

    if (balance < -1 && factorBalance(nodo->derecho) > 0) {
        nodo->derecho = rotacionDerecha(nodo->derecho);
        return rotacionIzquierda(nodo);
    }

    return nodo;
}

bool ArbolAVL::eliminar(const char* clave) {
    int oldCount = contarNodos();
    raiz = eliminarAVL(raiz, clave);
    return contarNodos() < oldCount;
}

void ArbolAVL::vaciarAVL(ParClaveValor* nodo) {
    if (nodo == nullptr) return;
    vaciarAVL(nodo->izquierdo);
    vaciarAVL(nodo->derecho);
    delete nodo;
}

void ArbolAVL::vaciar() {
    vaciarAVL(raiz);
    raiz = nullptr;
    comparaciones = 0;
}

int ArbolAVL::obtenerAltura() {
    return altura(raiz);
}

int ArbolAVL::contarNodos(ParClaveValor* nodo) {
    if (nodo == nullptr) return 0;
    return 1 + contarNodos(nodo->izquierdo) + contarNodos(nodo->derecho);
}

int ArbolAVL::contarNodos() {
    return contarNodos(raiz);
}

int ArbolAVL::obtenerComparaciones() const {
    return comparaciones;
}

void ArbolAVL::reiniciarComparaciones() {
    comparaciones = 0;
}

void ArbolAVL::inOrden(ParClaveValor* nodo, ParClaveValor**& lista, int& idx) {
    if (nodo == nullptr) return;
    inOrden(nodo->izquierdo, lista, idx);
    lista[idx++] = nodo;
    inOrden(nodo->derecho, lista, idx);
}

void ArbolAVL::obtenerPalabras(ParClaveValor**& lista, int& total) {
    total = contarNodos();
    if (total == 0) {
        lista = nullptr;
        return;
    }
    lista = new ParClaveValor*[total];
    int idx = 0;
    inOrden(raiz, lista, idx);
}

bool ArbolAVL::contieneSubstring(const char* texto, const char* substr) {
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

void ArbolAVL::buscarParcialAVL(ParClaveValor* nodo, const char* substr, ParClaveValor**& resultados, int& n) {
    if (nodo == nullptr) return;
    buscarParcialAVL(nodo->izquierdo, substr, resultados, n);
    if (contieneSubstring(nodo->clave, substr)) {
        resultados[n++] = nodo;
    }
    buscarParcialAVL(nodo->derecho, substr, resultados, n);
}

int ArbolAVL::buscarParcial(const char* substr, ParClaveValor**& resultados) {
    int total = contarNodos();
    ParClaveValor** temp = new ParClaveValor*[total];
    int n = 0;
    buscarParcialAVL(raiz, substr, temp, n);

    if (n == 0) {
        delete[] temp;
        resultados = nullptr;
        return 0;
    }

    resultados = new ParClaveValor*[n];
    for (int i = 0; i < n; i++) {
        resultados[i] = temp[i];
    }
    delete[] temp;
    return n;
}

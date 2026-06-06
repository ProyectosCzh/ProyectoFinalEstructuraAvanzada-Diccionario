#ifndef ARBOL_AVL_HPP
#define ARBOL_AVL_HPP

#include "par_clave_valor.hpp"

class ArbolAVL {
private:
    ParClaveValor* raiz;
    int comparaciones;

    int altura(ParClaveValor* nodo);
    int factorBalance(ParClaveValor* nodo);
    int max(int a, int b);

    ParClaveValor* rotacionDerecha(ParClaveValor* y);
    ParClaveValor* rotacionIzquierda(ParClaveValor* x);
    ParClaveValor* rotacionLR(ParClaveValor* z);
    ParClaveValor* rotacionRL(ParClaveValor* z);

    ParClaveValor* insertarAVL(ParClaveValor* nodo, const char* clave, const char* valor);
    ParClaveValor* buscarAVL(ParClaveValor* nodo, const char* clave);
    ParClaveValor* eliminarAVL(ParClaveValor* nodo, const char* clave);
    ParClaveValor* minValor(ParClaveValor* nodo);
    void vaciarAVL(ParClaveValor* nodo);
    void inOrden(ParClaveValor* nodo, ParClaveValor**& lista, int& idx);
    int contarNodos(ParClaveValor* nodo);
    void buscarParcialAVL(ParClaveValor* nodo, const char* substr, ParClaveValor**& resultados, int& n);
    bool contieneSubstring(const char* texto, const char* substr);

public:
    ArbolAVL();
    ~ArbolAVL();

    ArbolAVL(const ArbolAVL&) = delete;
    ArbolAVL& operator=(const ArbolAVL&) = delete;

    void insertar(const char* clave, const char* valor);
    const char* buscar(const char* clave);
    bool eliminar(const char* clave);
    int obtenerAltura();
    int contarNodos();
    void vaciar();
    int obtenerComparaciones() const;
    void reiniciarComparaciones();
    void obtenerPalabras(ParClaveValor**& lista, int& total);
    int buscarParcial(const char* substr, ParClaveValor**& resultados);
};

#endif

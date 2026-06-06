#ifndef TABLA_HASH_BST_HPP
#define TABLA_HASH_BST_HPP

#include "par_clave_valor.hpp"
#include "arbol_avl.hpp"

class TablaHashBST {
private:
    static const int TAM_TABLA = 28;
    ArbolAVL* arboles[TAM_TABLA];
    int comparaciones;

    int hash(const char* clave) const;

public:
    TablaHashBST();
    ~TablaHashBST();

    TablaHashBST(const TablaHashBST&) = delete;
    TablaHashBST& operator=(const TablaHashBST&) = delete;

    bool insertar(const char* clave, const char* valor);
    const char* buscar(const char* clave);
    bool eliminar(const char* clave);

    bool cargar(const char* rutaArchivo);
    bool guardar(const char* rutaArchivo);

    void obtenerEstadisticas(int& totalPalabras, int& maxAltura,
                             double& promAltura, int& totalComparaciones) const;

    void vaciar();
    int obtenerComparaciones() const;
    void reiniciarComparaciones();

    void listarTodas(ParClaveValor**& lista, int& total);
    int buscarParcial(const char* substr, ParClaveValor**& resultados);
};

#endif

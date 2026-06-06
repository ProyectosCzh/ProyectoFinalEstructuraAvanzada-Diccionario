#ifndef TABLA_HASH_LISTAS_HPP
#define TABLA_HASH_LISTAS_HPP

#include "par_clave_valor.hpp"

class TablaHashListas {
private:
    static const int TAM_TABLA = 28;
    ParClaveValor* tabla[TAM_TABLA];
    int comparaciones;

    int hash(const char* clave) const;

public:
    TablaHashListas();
    ~TablaHashListas();

    TablaHashListas(const TablaHashListas&) = delete;
    TablaHashListas& operator=(const TablaHashListas&) = delete;

    bool insertar(const char* clave, const char* valor);
    const char* buscar(const char* clave);
    bool eliminar(const char* clave);

    bool cargar(const char* rutaArchivo);
    bool guardar(const char* rutaArchivo);

    void obtenerEstadisticas(int& totalPalabras, int& maxColisiones,
                             int& minColisiones, double& promColisiones,
                             int& totalComparaciones) const;

    void vaciar();
    int obtenerComparaciones() const;
    void reiniciarComparaciones();

    void listarTodas(ParClaveValor**& lista, int& total);
    int buscarParcial(const char* substr, ParClaveValor**& resultados);
};

#endif

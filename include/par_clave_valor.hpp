#ifndef PAR_CLAVE_VALOR_HPP
#define PAR_CLAVE_VALOR_HPP

#include <cstring>

struct ParClaveValor {
    char clave[100];
    char valor[500];
    ParClaveValor* siguiente;
    ParClaveValor* izquierdo;
    ParClaveValor* derecho;
    int altura;

    ParClaveValor(const char* clv, const char* vlr) {
        strncpy(clave, clv, 99);
        clave[99] = '\0';
        strncpy(valor, vlr, 499);
        valor[499] = '\0';
        siguiente = nullptr;
        izquierdo = nullptr;
        derecho = nullptr;
        altura = 1;
    }
};

#endif

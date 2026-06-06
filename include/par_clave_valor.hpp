#ifndef PAR_CLAVE_VALOR_HPP
#define PAR_CLAVE_VALOR_HPP

#include <cstring>
#include <cctype>

static inline int normalizarCaracter(const char*& s) {
    unsigned char c = static_cast<unsigned char>(*s);
    if (c == 0) return 0;

    if (c < 0x80) {
        s++;
        return tolower(c);
    }

    if ((c & 0xE0) == 0xC0 && (static_cast<unsigned char>(s[1]) & 0xC0) == 0x80) {
        int cp = ((c & 0x1F) << 6) | (static_cast<unsigned char>(s[1]) & 0x3F);
        s += 2;
        switch (cp) {
            case 0xC0: case 0xC1: case 0xC2: case 0xC3: case 0xC4: case 0xC5:
            case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5:
                return 'a';
            case 0xC7: case 0xE7: return 'c';
            case 0xC8: case 0xC9: case 0xCA: case 0xCB:
            case 0xE8: case 0xE9: case 0xEA: case 0xEB:
                return 'e';
            case 0xCC: case 0xCD: case 0xCE: case 0xCF:
            case 0xEC: case 0xED: case 0xEE: case 0xEF:
                return 'i';
            case 0xD1: case 0xF1: return 'n';
            case 0xD2: case 0xD3: case 0xD4: case 0xD5: case 0xD6: case 0xD8:
            case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: case 0xF8:
                return 'o';
            case 0xD9: case 0xDA: case 0xDB: case 0xDC:
            case 0xF9: case 0xFA: case 0xFB: case 0xFC:
                return 'u';
            case 0xDD: case 0xFD: case 0xFF: return 'y';
            default: return tolower(cp & 0xFF);
        }
    }

    unsigned char c1 = static_cast<unsigned char>(s[1]);
    unsigned char c2 = static_cast<unsigned char>(s[2]);
    unsigned char c3 = static_cast<unsigned char>(s[3]);

    if ((c & 0xF0) == 0xE0 && (c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80) {
        s += 3;
        return '?';
    }
    if ((c & 0xF8) == 0xF0 && (c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) {
        s += 4;
        return '?';
    }

    s++;
    return tolower(c);
}

static inline int compararClaves(const char* a, const char* b) {
    while (*a && *b) {
        int ca = normalizarCaracter(a);
        int cb = normalizarCaracter(b);
        if (ca != cb) return ca - cb;
    }
    if (*a) return 1;
    if (*b) return -1;
    return 0;
}

static inline bool contieneSubstringIC(const char* texto, const char* substr) {
    if (!*substr) return true;
    while (*texto) {
        const char* t = texto;
        const char* s = substr;
        bool match = true;
        while (*t && *s) {
            int ct = normalizarCaracter(t);
            int cs = normalizarCaracter(s);
            if (ct != cs) { match = false; break; }
        }
        if (match && !*s) return true;
        unsigned char c = static_cast<unsigned char>(*texto);
        if (c < 0x80) texto++;
        else if ((c & 0xE0) == 0xC0) texto += 2;
        else if ((c & 0xF0) == 0xE0) texto += 3;
        else if ((c & 0xF8) == 0xF0) texto += 4;
        else texto++;
    }
    return false;
}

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

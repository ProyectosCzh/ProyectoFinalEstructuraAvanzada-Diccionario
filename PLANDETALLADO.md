# PLAN DE IMPLEMENTACIÓN DETALLADO — HABLACAMBA

## Visión General

HablaCamba es un programa en C++17 que implementa un diccionario del habla popular camba usando una tabla hash de 28 posiciones con dos estrategias de manejo de colisiones: listas enlazadas (v1) y árboles AVL auto-balanceados (v2), con el objetivo de comparar métricas de rendimiento entre ambas. El programa ofrece dos interfaces de usuario: una interfaz gráfica construida con Raylib para la interacción visual diaria, y una interfaz de consola mejorada con colores y formato limpio para uso rápido desde la terminal. Ambas interfaces comparten el mismo núcleo de datos, garantizando que el comportamiento sea idéntico independientemente de la interfaz utilizada.

**Arquitectura:** Separación total entre la lógica de negocio (estructuras de datos, operaciones del diccionario, métricas) y la presentación (consola o Raylib). Las clases del núcleo (`TablaHashListas`, `TablaHashBST`, `ArbolAVL`, `ParClaveValor`) no contienen código de interfaz. Toda la comunicación con el usuario ocurre exclusivamente en la capa de presentación. Esto permite probar el núcleo de forma automatizada, cambiar la interfaz sin tocar las estructuras de datos, y mantener un código limpio y mantenible.

**Fuente de datos:** Doce archivos PDF provistos por el docente (~1264 entradas del habla popular camba). Un script en Python extrae, parsea y normaliza estos datos a un archivo de texto plano con formato `palabra|definición`.

---

## Decisiones de Diseño

| Decisión | Opción Elegida |
|---|---|
| Ubicación de `ParClaveValor` | Header separado `include/par_clave_valor.hpp` |
| Duplicados al insertar | Ignorar (retornar false, no modificar el existente) |
| Balanceo del árbol (v2) | AVL Tree con 4 rotaciones (LL, RR, LR, RL) |
| Clase `Lista` separada | No. `TablaHashListas` maneja los punteros `siguiente` directamente |
| Interfaz principal | Raylib GUI (por defecto) |
| Interfaz secundaria | Consola mejorada con ANSI (con `--cli`) |
| STL en C++ | No usar. C strings, memoria dinámica manual, qsort para ordenar |
| Comparación cadenas | `strcasecmp`/`_stricmp` para búsqueda case-insensitive |
| Funcionalidad extra | Listado completo de palabras + Búsqueda parcial por substring |

---

## Estructura del Proyecto

```
hablacamba/
├── include/
│   ├── par_clave_valor.hpp      # struct ParClaveValor
│   ├── arbol_avl.hpp            # Árbol AVL
│   ├── tabla_hash_listas.hpp    # Hash table 28 buckets + lista enlazada
│   └── tabla_hash_bst.hpp       # Hash table 28 buckets + AVL
├── src/
│   ├── arbol_avl.cpp            # Implementación AVL con rotaciones
│   ├── tabla_hash_listas.cpp    # Implementación listas enlazadas
│   └── tabla_hash_bst.cpp       # Implementación delegación a AVL
├── scripts/
│   └── extraer_pdfs.py          # Extrae palabras de PDFs → diccionario.txt
├── data/
│   └── diccionario.txt          # ~1264 entradas (palabra|definición)
├── main.cpp                     # Punto de entrada: detecta --cli o Raylib
├── Makefile                     # Compilación con g++ -std=c++17
└── PLAN_HABLACAMBA.md           # Plan original del proyecto
```

---

## 1. ParClaveValor — La Unidad de Datos

**Archivo:** `include/par_clave_valor.hpp`

### Propósito

Unidad mínima de almacenamiento del diccionario. Cada instancia representa una entrada: una palabra y su definición.

### Estructura

```cpp
#ifndef PAR_CLAVE_VALOR_HPP
#define PAR_CLAVE_VALOR_HPP

#include <cstring>

struct ParClaveValor {
    char clave[100];      // La palabra (ej: "cambá"), hasta 99 chars + null
    char valor[500];      // La definición, hasta 499 chars + null
    ParClaveValor* siguiente;   // v1: lista enlazada
    ParClaveValor* izquierdo;   // v2: AVL
    ParClaveValor* derecho;     // v2: AVL
    int altura;                 // v2: AVL (altura del subárbol, hoja = 1)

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
```

### Notas

- Ambos conjuntos de punteros conviven en el mismo struct. v1 solo usa `siguiente`. v2 solo usa `izquierdo`, `derecho`, `altura`.
- `strncpy` seguido de asignación manual de `\0` garantiza que la cadena esté siempre correctamente terminada.
- El constructor inicializa todo. Esto evita errores por campos sin inicializar.
- Los tamaños fijos (100 y 500) son suficientes para palabras y definiciones del dominio. Palabras más largas se truncan silenciosamente.

---

## 2. ArbolAVL — Auto-Balanceado

**Archivos:** `include/arbol_avl.hpp`, `src/arbol_avl.cpp`

### Propósito

Reemplaza el BST del plan original por un AVL que garantiza O(log n) incluso cuando los datos llegan ordenados alfabéticamente (que es el caso real del archivo `diccionario.txt`).

### Interfaz

```cpp
class ArbolAVL {
private:
    ParClaveValor* raiz;
    int comparaciones;   // contador para estadísticas de rendimiento

    int altura(ParClaveValor* nodo);
    int factorBalance(ParClaveValor* nodo);
    int max(int a, int b);

    ParClaveValor* rotacionDerecha(ParClaveValor* y);   // caso LL
    ParClaveValor* rotacionIzquierda(ParClaveValor* x);  // caso RR
    ParClaveValor* rotacionLR(ParClaveValor* z);         // caso LR (izq-der)
    ParClaveValor* rotacionRL(ParClaveValor* z);         // caso RL (der-izq)

    ParClaveValor* insertarAVL(ParClaveValor* nodo, const char* clave, const char* valor);
    ParClaveValor* buscarAVL(ParClaveValor* nodo, const char* clave);
    ParClaveValor* eliminarAVL(ParClaveValor* nodo, const char* clave);
    ParClaveValor* minValor(ParClaveValor* nodo);
    void vaciarAVL(ParClaveValor* nodo);
    void inOrden(ParClaveValor* nodo, ParClaveValor**& lista, int& idx);
    int contarNodos(ParClaveValor* nodo);

public:
    ArbolAVL();
    ~ArbolAVL();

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
```

### Algoritmo de Inserción AVL (con rebalanceo)

```
insertarAVL(nodo, clave, valor):
  Si nodo es nullptr:
    retornar nuevo ParClaveValor(clave, valor)

  Si strcmp(clave, nodo->clave) < 0:
    nodo->izquierdo = insertarAVL(nodo->izquierdo, clave, valor)
  Sino si strcmp(clave, nodo->clave) > 0:
    nodo->derecho = insertarAVL(nodo->derecho, clave, valor)
  Sino:
    retornar nodo  // Clave duplicada — ignorar

  // Actualizar altura del nodo actual
  nodo->altura = 1 + max(altura(nodo->izquierdo), altura(nodo->derecho))

  // Calcular factor de balance
  balance = factorBalance(nodo)

  // Caso LL: balance > 1 y clave < nodo->izquierdo->clave
  Si balance > 1 y strcmp(clave, nodo->izquierdo->clave) < 0:
    retornar rotacionDerecha(nodo)

  // Caso RR: balance < -1 y clave > nodo->derecho->clave
  Si balance < -1 y strcmp(clave, nodo->derecho->clave) > 0:
    retornar rotacionIzquierda(nodo)

  // Caso LR: balance > 1 y clave > nodo->izquierdo->clave
  Si balance > 1 y strcmp(clave, nodo->izquierdo->clave) > 0:
    nodo->izquierdo = rotacionIzquierda(nodo->izquierdo)
    retornar rotacionDerecha(nodo)

  // Caso RL: balance < -1 y clave < nodo->derecho->clave
  Si balance < -1 y strcmp(clave, nodo->derecho->clave) < 0:
    nodo->derecho = rotacionDerecha(nodo->derecho)
    retornar rotacionIzquierda(nodo)

  retornar nodo  // sin cambios
```

### Rotaciones AVL

```
Rotación Derecha (caso LL):
    y              x
   / \            / \
  x   T3    →    T1  y
 / \                / \
T1  T2             T2  T3

Rotación Izquierda (caso RR):
  x                y
 / \              / \
T1  y      →     x   T3
   / \          / \
  T2  T3       T1  T2

Rotación LR (Izquierda-Derecha):
    z              z              y
   / \            / \            / \
  x   T4    →    y   T4   →    x   z
 / \            / \            / \ / \
T1  y          x   T3         T1 T2 T3 T4
   / \        / \
  T2  T3     T1  T2

Rotación RL (Derecha-Izquierda):
  z              z                y
 / \            / \              / \
T1  x     →    T1  y       →   z   x
   / \            / \          / \ / \
  y   T4         T2  x        T1 T2 T3 T4
 / \                / \
T2  T3             T3  T4
```

### Implementación de Rotaciones

```cpp
ParClaveValor* rotacionDerecha(ParClaveValor* y) {
    ParClaveValor* x = y->izquierdo;
    ParClaveValor* T2 = x->derecho;

    x->derecho = y;
    y->izquierdo = T2;

    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));
    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));

    return x;
}

ParClaveValor* rotacionIzquierda(ParClaveValor* x) {
    ParClaveValor* y = x->derecho;
    ParClaveValor* T2 = y->izquierdo;

    y->izquierdo = x;
    x->derecho = T2;

    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));
    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));

    return y;
}

ParClaveValor* rotacionLR(ParClaveValor* z) {
    z->izquierdo = rotacionIzquierda(z->izquierdo);
    return rotacionDerecha(z);
}

ParClaveValor* rotacionRL(ParClaveValor* z) {
    z->derecho = rotacionDerecha(z->derecho);
    return rotacionIzquierda(z);
}
```

### Algoritmo de Búsqueda

```
buscarAVL(nodo, clave):
  Si nodo es nullptr:
    retornar nullptr
  comparaciones++
  Si strcasecmp(clave, nodo->clave) == 0:
    retornar nodo
  Sino si strcasecmp(clave, nodo->clave) < 0:
    retornar buscarAVL(nodo->izquierdo, clave)
  Sino:
    retornar buscarAVL(nodo->derecho, clave)
```

Usamos `strcasecmp` (o `_stricmp` en Windows) para búsqueda case-insensitive.

### Algoritmo de Eliminación

```
eliminarAVL(nodo, clave):
  Si nodo es nullptr:
    retornar nullptr

  // Buscar nodo a eliminar
  Si strcmp(clave, nodo->clave) < 0:
    nodo->izquierdo = eliminarAVL(nodo->izquierdo, clave)
  Sino si strcmp(clave, nodo->clave) > 0:
    nodo->derecho = eliminarAVL(nodo->derecho, clave)
  Sino:
    // Encontrado — 3 casos:
    Si nodo->izquierdo == nullptr && nodo->derecho == nullptr:
      delete nodo
      retornar nullptr       // Caso 1: hoja
    Sino si nodo->izquierdo == nullptr:
      ParClaveValor* temp = nodo->derecho
      delete nodo
      retornar temp           // Caso 2a: solo hijo derecho
    Sino si nodo->derecho == nullptr:
      ParClaveValor* temp = nodo->izquierdo
      delete nodo
      retornar temp           // Caso 2b: solo hijo izquierdo
    Sino:
      ParClaveValor* sucesor = minValor(nodo->derecho)
      strncpy(nodo->clave, sucesor->clave, 99)
      nodo->clave[99] = '\0'
      strncpy(nodo->valor, sucesor->valor, 499)
      nodo->valor[499] = '\0'
      nodo->derecho = eliminarAVL(nodo->derecho, sucesor->clave)
                              // Caso 3: dos hijos

  // Actualizar altura y rebalancear
  nodo->altura = 1 + max(altura(nodo->izquierdo), altura(nodo->derecho))
  balance = factorBalance(nodo)

  // Aplicar rotaciones según el caso de desbalance
  // (misma lógica que inserción pero comparando con las claves de los hijos)

  retornar nodo
```

La eliminación con rebalanceo después requiere verificar los factores de balance y aplicar las mismas cuatro rotaciones (LL, RR, LR, RL) según corresponda.

### Búsqueda Parcial

```
buscarParcial(nodo, substr, resultados, &n):
  Si nodo es nullptr:
    retornar
  buscarParcial(nodo->izquierdo, substr, resultados, &n)
  Si contieneSubstring(nodo->clave, substr):
    resultados[n++] = nodo
  buscarParcial(nodo->derecho, substr, resultados, &n)
```

La función `contieneSubstring` debe ser case-insensitive:

```cpp
bool contieneSubstring(const char* texto, const char* substr) {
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
```

### Listado Completo (In-Order)

```
inOrden(nodo, lista, &idx):
  Si nodo es nullptr:
    retornar
  inOrden(nodo->izquierdo, lista, &idx)
  lista[idx++] = nodo
  inOrden(nodo->derecho, lista, &idx)
```

Esto produce las palabras en orden alfabético natural.

---

## 3. TablaHashListas — v1 (Listas Enlazadas)

**Archivos:** `include/tabla_hash_listas.hpp`, `src/tabla_hash_listas.cpp`

### Propósito

Tabla hash de 28 buckets donde cada bucket es una lista simplemente enlazada de nodos `ParClaveValor`. Maneja colisiones mediante inserción al inicio de la lista (head insertion, O(1)).

### Interfaz

```cpp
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
```

### Función Hash

```cpp
int TablaHashListas::hash(const char* clave) const {
    int suma = 0;
    for (int i = 0; clave[i] != '\0'; i++) {
        suma += static_cast<unsigned char>(clave[i]);
    }
    return suma % TAM_TABLA;
}
```

### Constructor y Destructor

```cpp
TablaHashListas::TablaHashListas() {
    for (int i = 0; i < TAM_TABLA; i++) {
        tabla[i] = nullptr;
    }
    comparaciones = 0;
}

TablaHashListas::~TablaHashListas() {
    vaciar();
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
```

### Insertar

```cpp
bool TablaHashListas::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);

    // Verificar si ya existe
    ParClaveValor* actual = tabla[idx];
    while (actual != nullptr) {
        if (strcasecmp(actual->clave, clave) == 0) {
            return false;  // duplicado, ignorar
        }
        actual = actual->siguiente;
    }

    // Crear nuevo nodo e insertar al inicio
    ParClaveValor* nuevo = new ParClaveValor(clave, valor);
    nuevo->siguiente = tabla[idx];
    tabla[idx] = nuevo;
    return true;
}
```

### Buscar

```cpp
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
```

### Eliminar

```cpp
bool TablaHashListas::eliminar(const char* clave) {
    int idx = hash(clave);
    if (tabla[idx] == nullptr) return false;

    // Caso especial: el primer nodo es el que queremos eliminar
    if (strcasecmp(tabla[idx]->clave, clave) == 0) {
        ParClaveValor* temp = tabla[idx];
        tabla[idx] = tabla[idx]->siguiente;
        delete temp;
        return true;
    }

    // Caso general: buscar en el resto de la lista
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

    return false;  // no encontrada
}
```

### Cargar desde Archivo

```cpp
bool TablaHashListas::cargar(const char* rutaArchivo) {
    FILE* archivo = fopen(rutaArchivo, "r");
    if (archivo == nullptr) return false;

    char linea[1024];
    int numLinea = 0;

    while (fgets(linea, sizeof(linea), archivo) != nullptr) {
        numLinea++;

        // Eliminar salto de línea
        size_t len = strlen(linea);
        if (len > 0 && linea[len - 1] == '\n') linea[len - 1] = '\0';

        // Ignorar líneas vacías
        if (linea[0] == '\0') continue;

        // Separar por '|'
        char* separador = strchr(linea, '|');
        if (separador == nullptr) {
            fprintf(stderr, "Advertencia: Línea %d ignorada (formato inválido)\n", numLinea);
            continue;
        }

        *separador = '\0';
        char* palabra = linea;
        char* definicion = separador + 1;

        if (palabra[0] == '\0') {
            fprintf(stderr, "Advertencia: Línea %d ignorada (palabra vacía)\n", numLinea);
            continue;
        }

        insertar(palabra, definicion);
    }

    fclose(archivo);
    return true;
}
```

### Guardar a Archivo

```cpp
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
```

### Obtener Estadísticas

```cpp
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
```

### Listar Todas (con qsort)

```cpp
int compararParClaveValor(const void* a, const void* b) {
    const ParClaveValor* pa = *(const ParClaveValor**)a;
    const ParClaveValor* pb = *(const ParClaveValor**)b;
    return strcasecmp(pa->clave, pb->clave);
}

void TablaHashListas::listarTodas(ParClaveValor**& lista, int& total) {
    // Primero contar
    total = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            total++;
            actual = actual->siguiente;
        }
    }

    // Asignar arreglo
    lista = new ParClaveValor*[total];
    int idx = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        ParClaveValor* actual = tabla[i];
        while (actual != nullptr) {
            lista[idx++] = actual;
            actual = actual->siguiente;
        }
    }

    // Ordenar alfabéticamente
    qsort(lista, total, sizeof(ParClaveValor*), compararParClaveValor);
}
```

### Búsqueda Parcial

```cpp
int TablaHashListas::buscarParcial(const char* substr, ParClaveValor**& resultados) {
    // Primera pasada: contar coincidencias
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

    // Segunda pasada: llenar arreglo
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

    // Ordenar alfabéticamente
    qsort(resultados, count, sizeof(ParClaveValor*), compararParClaveValor);
    return count;
}
```

---

## 4. TablaHashBST — v2 (Árboles AVL)

**Archivos:** `include/tabla_hash_bst.hpp`, `src/tabla_hash_bst.cpp`

### Propósito

Misma interfaz que `TablaHashListas`, pero cada bucket contiene un `ArbolAVL` en lugar de una lista enlazada. Esto mejora la búsqueda de O(n) a O(log n) por bucket.

### Interfaz

```cpp
#ifndef TABLA_HASH_BST_HPP
#define TABLA_HASH_BST_HPP

#include "par_clave_valor.hpp"
#include "arbol_avl.hpp"

class TablaHashBST {
private:
    static const int TAM_TABLA = 28;
    ArbolAVL* arboles[TAM_TABLA];
    int comparaciones;  // contador global (suma de todos los árboles)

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
```

### Constructor y Destructor

```cpp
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
```

### Función Hash

```cpp
int TablaHashBST::hash(const char* clave) const {
    int suma = 0;
    for (int i = 0; clave[i] != '\0'; i++) {
        suma += static_cast<unsigned char>(clave[i]);
    }
    return suma % TAM_TABLA;
}
```

### Delegación de Operaciones

```cpp
bool TablaHashBST::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);
    int compAntes = arboles[idx]->obtenerComparaciones();
    arboles[idx]->insertar(clave, valor);
    comparaciones += (arboles[idx]->obtenerComparaciones() - compAntes);
    // Nota: ArbolAVL siempre inserta (ignora duplicados silenciosamente)
    // Para detectar duplicados, se necesitaría buscar primero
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
```

### Cargar y Guardar

```cpp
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
            fprintf(stderr, "Advertencia: Línea %d ignorada (formato inválido)\n", numLinea);
            continue;
        }
        *separador = '\0';
        if (linea[0] == '\0') {
            fprintf(stderr, "Advertencia: Línea %d ignorada (palabra vacía)\n", numLinea);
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

    // Recolectar todas las palabras y guardarlas ordenadas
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
```

### Obtener Estadísticas

```cpp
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
```

### Listar Todas

```cpp
void TablaHashBST::listarTodas(ParClaveValor**& lista, int& total) {
    // Contar total de palabras
    total = 0;
    for (int i = 0; i < TAM_TABLA; i++) {
        total += arboles[i]->contarNodos();
    }

    if (total == 0) {
        lista = nullptr;
        return;
    }

    // Crear arreglo temporal de todos los árboles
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

    // Ordenar todo junto
    qsort(temporal, total, sizeof(ParClaveValor*), compararParClaveValor);
    lista = temporal;
}
```

### Búsqueda Parcial

```cpp
int TablaHashBST::buscarParcial(const char* substr, ParClaveValor**& resultados) {
    // Primero contar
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

    // Llenar arreglo final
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
```

### Vaciar

```cpp
void TablaHashBST::vaciar() {
    for (int i = 0; i < TAM_TABLA; i++) {
        arboles[i]->vaciar();
    }
    comparaciones = 0;
}
```

---

## 5. Función Hash (compartida)

Ambas clases tienen exactamente la misma función hash. Esto es fundamental para que la comparación de rendimiento sea justa: ambas versiones colocan cada palabra en el mismo bucket, y la única diferencia es la estructura secundaria dentro del bucket.

```cpp
int hash(const char* clave) const {
    int suma = 0;
    for (int i = 0; clave[i] != '\0'; i++) {
        suma += static_cast<unsigned char>(clave[i]);
    }
    return suma % TAM_TABLA;  // TAM_TABLA = 28
}
```

**Nota sobre UTF-8:** Los caracteres acentuados (á, é, í, ó, ú, ñ) ocupan 2 bytes en UTF-8. La función suma ambos bytes individualmente, lo cual es determinístico y consistente. La comparación con `strcmp`/`strcasecmp` no ordenará correctamente desde el punto de vista del idioma español (ej: "cambá" podría no ordenarse correctamente respecto a "camba"), pero esto es aceptable porque el criterio de ordenación dentro del AVL solo necesita ser consistente, no lingüísticamente perfecto.

---

## 6. main.cpp — Punto de Entrada y Orquestador

**Archivo:** `main.cpp`

### Modos de Ejecución

| Comando | Modo |
|---|---|
| `hablacamba.exe` | Raylib GUI (por defecto) |
| `hablacamba.exe --cli` | Consola interactiva mejorada |
| `hablacamba.exe <comando> [args...]` | CLI directo |

### Lógica de Detección

```cpp
#include <cstdio>
#include <cstring>
#include "include/tabla_hash_listas.hpp"
#include "include/tabla_hash_bst.hpp"

// Prototipos
void ejecutarMenuConsola(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST);
void procesarComandos(int argc, char* argv[], TablaHashListas& tListas,
                      TablaHashBST& tBST, bool& usarBST);
void ejecutarRaylib(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST);

int main(int argc, char* argv[]) {
    TablaHashListas tablaListas;
    TablaHashBST tablaBST;
    bool usarBST = false;  // por defecto v1 (listas enlazadas)

    if (argc == 1) {
        // Sin argumentos → Raylib GUI (o consola si MODO_CONSOLA está definido)
#ifdef MODO_CONSOLA
        ejecutarMenuConsola(tablaListas, tablaBST, usarBST);
#else
        ejecutarRaylib(tablaListas, tablaBST, usarBST);
#endif
    } else if (argc == 2 && strcmp(argv[1], "--cli") == 0) {
        // --cli → menú interactivo en consola
        ejecutarMenuConsola(tablaListas, tablaBST, usarBST);
    } else {
        // Otros argumentos → modo comando directo
        procesarComandos(argc, argv, tablaListas, tablaBST, usarBST);
    }

    return 0;
}
```

### Menú de Consola (con colores ANSI)

```
╔══════════════════════════════════════════╗
║        HABLACAMBA - Diccionario         ║
║   Habla Popular Camba de Santa Cruz     ║
╚══════════════════════════════════════════╝

Modo actual: v1 - Listas Enlazadas (v2 - AVL disponible)

 1. Cargar diccionario desde archivo
 2. Agregar palabra
 3. Buscar palabra
 4. Borrar palabra
 5. Mostrar estadísticas de la tabla
 6. Cambiar modo (v1 listas ↔ v2 AVL)
 7. Comparar rendimiento v1 vs v2
 8. Guardar diccionario a archivo
 9. Listar todas las palabras
10. Búsqueda parcial por substring
11. Salir

Seleccione una opción: _
```

### Códigos de color ANSI

```cpp
#define ANSI_RESET   "\033[0m"
#define ANSI_ROJO    "\033[31m"
#define ANSI_VERDE   "\033[32m"
#define ANSI_AMARILLO "\033[33m"
#define ANSI_AZUL    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_NEGRITA "\033[1m"
```

### Comandos CLI Directos

| Comando | Función | Ejemplo |
|---|---|---|
| `cargar <ruta>` | Cargar diccionario desde archivo | `hablacamba.exe cargar "data/diccionario.txt"` |
| `buscar <palabra>` | Buscar palabra y mostrar definición | `hablacamba.exe buscar "cambá"` |
| `agregar <palabra> <def>` | Agregar nueva palabra | `hablacamba.exe agregar "cambá" "Oriundo de Santa Cruz"` |
| `eliminar <palabra>` | Eliminar palabra | `hablacamba.exe eliminar "cambá"` |
| `estadisticas` | Mostrar métricas de tabla activa | `hablacamba.exe estadisticas` |
| `comparar <palabra>` | Comparar búsqueda v1 vs v2 | `hablacamba.exe comparar "cambá"` |
| `modo <listas\|avl>` | Cambiar modo activo | `hablacamba.exe modo avl` |
| `listar` | Listar todas las palabras | `hablacamba.exe listar` |
| `buscarparcial <substr>` | Búsqueda por substring | `hablacamba.exe buscarparcial "camba"` |
| `guardar <ruta>` | Guardar diccionario a archivo | `hablacamba.exe guardar "data/diccionario.txt"` |
| `ayuda` | Mostrar ayuda | `hablacamba.exe ayuda` |

### Implementación del Menú Interactivo

```cpp
void ejecutarMenuConsola(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST) {
    int opcion = 0;
    char entrada[100];
    char palabra[100];
    char definicion[500];
    char ruta[500];

    while (opcion != 11) {
        printf("\n");
        printf(ANSI_CYAN "╔══════════════════════════════════════════╗\n" ANSI_RESET);
        printf(ANSI_CYAN "║        HABLACAMBA - Diccionario         ║\n" ANSI_RESET);
        printf(ANSI_CYAN "║   Habla Popular Camba de Santa Cruz     ║\n" ANSI_RESET);
        printf(ANSI_CYAN "╚══════════════════════════════════════════╝\n" ANSI_RESET);
        printf("\n");
        printf("Modo actual: ");
        printf(usarBST ? ANSI_VERDE "v2 - AVL" ANSI_RESET : ANSI_AZUL "v1 - Listas Enlazadas" ANSI_RESET);
        printf(usarBST ? " (v1 disponible)\n" : " (v2 - AVL disponible)\n");
        printf("\n");
        printf(" 1. Cargar diccionario desde archivo\n");
        printf(" 2. Agregar palabra\n");
        printf(" 3. Buscar palabra\n");
        printf(" 4. Borrar palabra\n");
        printf(" 5. Mostrar estadísticas\n");
        printf(" 6. Cambiar modo (v1 ↔ v2)\n");
        printf(" 7. Comparar rendimiento v1 vs v2\n");
        printf(" 8. Guardar diccionario a archivo\n");
        printf(" 9. Listar todas las palabras\n");
        printf("10. Búsqueda parcial\n");
        printf("11. Salir\n");
        printf("\nSeleccione una opción: ");

        if (fgets(entrada, sizeof(entrada), stdin) == nullptr) continue;
        opcion = strtol(entrada, nullptr, 10);

        switch (opcion) {
            case 1:
                printf("Ruta del archivo: ");
                if (fgets(ruta, sizeof(ruta), stdin)) {
                    ruta[strcspn(ruta, "\n")] = '\0';
                    if (tListas.cargar(ruta) && tBST.cargar(ruta)) {
                        printf(ANSI_VERDE "✓ Diccionario cargado exitosamente.\n" ANSI_RESET);
                    } else {
                        printf(ANSI_ROJO "✗ Error al cargar el archivo.\n" ANSI_RESET);
                    }
                }
                break;

            case 2:
                printf("Palabra: ");
                if (fgets(palabra, sizeof(palabra), stdin)) {
                    palabra[strcspn(palabra, "\n")] = '\0';
                    if (strchr(palabra, '|') != nullptr) {
                        printf(ANSI_ROJO "✗ Error: La palabra no puede contener '|'\n" ANSI_RESET);
                        break;
                    }
                    printf("Definición: ");
                    if (fgets(definicion, sizeof(definicion), stdin)) {
                        definicion[strcspn(definicion, "\n")] = '\0';
                        if (usarBST) {
                            tBST.insertar(palabra, definicion);
                        } else {
                            if (!tListas.insertar(palabra, definicion)) {
                                printf(ANSI_AMARILLO "⚠ La palabra '%s' ya existe.\n" ANSI_RESET, palabra);
                            } else {
                                printf(ANSI_VERDE "✓ Palabra agregada.\n" ANSI_RESET);
                            }
                        }
                    }
                }
                break;

            case 3:
                printf("Palabra a buscar: ");
                if (fgets(palabra, sizeof(palabra), stdin)) {
                    palabra[strcspn(palabra, "\n")] = '\0';
                    TablaHashListas* tabla = usarBST ? nullptr : &tListas;
                    const char* resultado;
                    if (usarBST) {
                        resultado = tBST.buscar(palabra);
                    } else {
                        resultado = tListas.buscar(palabra);
                    }
                    if (resultado) {
                        printf(ANSI_VERDE "✓ %s: %s\n" ANSI_RESET, palabra, resultado);
                    } else {
                        printf(ANSI_AMARILLO "⚠ '%s' no encontrada.\n" ANSI_RESET, palabra);
                    }
                }
                break;

            case 4:
                printf("Palabra a eliminar: ");
                if (fgets(palabra, sizeof(palabra), stdin)) {
                    palabra[strcspn(palabra, "\n")] = '\0';
                    bool eliminado;
                    if (usarBST) {
                        eliminado = tBST.eliminar(palabra);
                    } else {
                        eliminado = tListas.eliminar(palabra);
                    }
                    if (eliminado) {
                        printf(ANSI_VERDE "✓ '%s' eliminada.\n" ANSI_RESET, palabra);
                    } else {
                        printf(ANSI_AMARILLO "⚠ '%s' no encontrada.\n" ANSI_RESET, palabra);
                    }
                }
                break;

            case 5:
                {
                    int total, maxC, minC, totalComp;
                    double promC;
                    printf("\n===== v1 - Listas Enlazadas =====\n");
                    tListas.obtenerEstadisticas(total, maxC, minC, promC, totalComp);
                    printf("Total palabras: %d\n", total);
                    printf("Colisión máxima: %d\n", maxC);
                    printf("Colisión mínima: %d\n", minC);
                    printf("Promedio: %.2f palabras/bucket\n", promC);
                    printf("Comparaciones: %d\n", totalComp);

                    int maxAlt;
                    double promAlt;
                    printf("\n===== v2 - AVL =====\n");
                    tBST.obtenerEstadisticas(total, maxAlt, promAlt, totalComp);
                    printf("Total palabras: %d\n", total);
                    printf("Altura máxima: %d\n", maxAlt);
                    printf("Altura promedio: %.2f\n", promAlt);
                    printf("Comparaciones: %d\n", totalComp);
                }
                break;

            case 6:
                usarBST = !usarBST;
                printf(ANSI_VERDE "✓ Modo cambiado a %s\n" ANSI_RESET,
                       usarBST ? "v2 - AVL" : "v1 - Listas Enlazadas");
                break;

            case 7:
                printf("Palabra a comparar: ");
                if (fgets(palabra, sizeof(palabra), stdin)) {
                    palabra[strcspn(palabra, "\n")] = '\0';
                    tListas.reiniciarComparaciones();
                    tBST.reiniciarComparaciones();
                    const char* r1 = tListas.buscar(palabra);
                    int c1 = tListas.obtenerComparaciones();
                    const char* r2 = tBST.buscar(palabra);
                    int c2 = tBST.obtenerComparaciones();

                    printf("Buscando '%s'...\n", palabra);
                    printf("  v1 (Listas): %d comparaciones → %s\n", c1,
                           r1 ? ANSI_VERDE "encontrada" ANSI_RESET : ANSI_AMARILLO "no encontrada" ANSI_RESET);
                    printf("  v2 (AVL):    %d comparaciones → %s\n", c2,
                           r2 ? ANSI_VERDE "encontrada" ANSI_RESET : ANSI_AMARILLO "no encontrada" ANSI_RESET);
                    if (c2 > 0) {
                        printf("  Mejora: %.1fx\n", (double)c1 / c2);
                    }
                }
                break;

            case 8:
                printf("Ruta de guardado: ");
                if (fgets(ruta, sizeof(ruta), stdin)) {
                    ruta[strcspn(ruta, "\n")] = '\0';
                    if (usarBST) {
                        tBST.guardar(ruta) ? printf(ANSI_VERDE "✓ Guardado.\n" ANSI_RESET)
                                           : printf(ANSI_ROJO "✗ Error.\n" ANSI_RESET);
                    } else {
                        tListas.guardar(ruta) ? printf(ANSI_VERDE "✓ Guardado.\n" ANSI_RESET)
                                              : printf(ANSI_ROJO "✗ Error.\n" ANSI_RESET);
                    }
                }
                break;

            case 9:
                {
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
                }
                break;

            case 10:
                {
                    printf("Substring a buscar: ");
                    if (fgets(palabra, sizeof(palabra), stdin)) {
                        palabra[strcspn(palabra, "\n")] = '\0';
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
                    }
                }
                break;

            case 11:
                printf("¡Hasta luego!\n");
                break;

            default:
                printf(ANSI_ROJO "✗ Opción inválida.\n" ANSI_RESET);
                break;
        }
    }
}
```

### Procesamiento de Comandos CLI

```cpp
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
        printf(ok1 && ok2 ? "✓ Diccionario cargado.\n" : "✗ Error al cargar.\n");

    } else if (strcmp(argv[1], "buscar") == 0) {
        if (argc < 3) { printf("Uso: buscar <palabra>\n"); return; }
        const char* r;
        if (usarBST) {
            r = tBST.buscar(argv[2]);
        } else {
            r = tListas.buscar(argv[2]);
        }
        printf(r ? "%s: %s\n" : "'%s' no encontrada.\n", argv[2], r ? r : "");

    } else if (strcmp(argv[1], "agregar") == 0) {
        if (argc < 4) { printf("Uso: agregar <palabra> <definicion>\n"); return; }
        if (strchr(argv[2], '|') != nullptr) {
            printf("Error: La palabra no puede contener '|'\n"); return;
        }
        if (usarBST) {
            tBST.insertar(argv[2], argv[3]);
            printf("✓ Palabra agregada.\n");
        } else {
            printf(tListas.insertar(argv[2], argv[3]) ?
                   "✓ Palabra agregada.\n" : "⚠ La palabra ya existe.\n");
        }

    } else if (strcmp(argv[1], "eliminar") == 0) {
        if (argc < 3) { printf("Uso: eliminar <palabra>\n"); return; }
        bool ok = usarBST ? tBST.eliminar(argv[2]) : tListas.eliminar(argv[2]);
        printf(ok ? "✓ '%s' eliminada.\n" : "⚠ '%s' no encontrada.\n", argv[2]);

    } else if (strcmp(argv[1], "estadisticas") == 0) {
        int t, max, min, tc;
        double p;
        printf("===== v1 - Listas Enlazadas =====\n");
        tListas.obtenerEstadisticas(t, max, min, p, tc);
        printf("Total: %d, Max: %d, Min: %d, Prom: %.2f, Comp: %d\n",
               t, max, min, p, tc);
        int maxAlt;
        double promAlt;
        printf("===== v2 - AVL =====\n");
        tBST.obtenerEstadisticas(t, maxAlt, promAlt, tc);
        printf("Total: %d, Max Alt: %d, Prom Alt: %.2f, Comp: %d\n",
               t, maxAlt, promAlt, tc);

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
        else { printf("Modo inválido. Use 'listas' o 'avl'.\n"); }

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
        printf(ok ? "✓ Guardado.\n" : "✗ Error.\n");

    } else if (strcmp(argv[1], "ayuda") == 0) {
        printf("Comandos:\n");
        printf("  cargar <ruta>\n");
        printf("  buscar <palabra>\n");
        printf("  agregar <palabra> <def>\n");
        printf("  eliminar <palabra>\n");
        printf("  estadisticas\n");
        printf("  comparar <palabra>\n");
        printf("  modo <listas|avl>\n");
        printf("  listar\n");
        printf("  buscarparcial <substring>\n");
        printf("  guardar <ruta>\n");
        printf("  ayuda\n");

    } else {
        printf("Comando desconocido: '%s'. Use 'ayuda' para ver comandos.\n", argv[1]);
    }
}
```

---

## 7. Manejo de Errores

### Tabla de Errores y Respuestas

| Escenario | Dónde se detecta | Respuesta al usuario |
|---|---|---|
| Archivo no existe | `fopen` falla en `cargar()` | "Error: No se pudo abrir el archivo 'ruta'" |
| Línea sin `\|` en archivo | Validación en `cargar()` | "Advertencia: Línea 42 ignorada (formato inválido)" |
| Línea vacía | Validación en `cargar()` | Ignorar silenciosamente |
| Palabra vacía | Validación en `cargar()` | "Advertencia: Línea 50 ignorada (palabra vacía)" |
| Palabra buscada no existe | `buscar()` retorna nullptr | "Palabra 'cambá' no encontrada en el diccionario." |
| Insertar duplicado | `insertar()` retorna false | "La palabra 'cambá' ya existe en el diccionario." |
| Eliminar inexistente | `eliminar()` retorna false | "La palabra 'cambá' no existe en el diccionario." |
| Opción menú inválida | Validación en menú | "Opción inválida. Intente de nuevo." |
| Argumento CLI faltante | Validación en comandos | "Uso: hablacamba.exe <comando> [argumentos]" |
| Comando CLI desconocido | Comparación de strings | "Comando desconocido: 'xyz'. Use 'ayuda'." |
| `new` falla (sin memoria) | Excepción `std::bad_alloc` | Capturar en main → "Error crítico: memoria insuficiente." |
| Palabra con carácter `\|` | Validación en `insertar()` | "Error: La palabra no puede contener el carácter '|'" |
| Definición muy larga (>499) | `strncpy` en constructor | "Advertencia: La definición se truncó a 499 caracteres." |

### Principios de Manejo de Errores

1. **El núcleo nunca imprime.** Las clases `TablaHashListas`, `TablaHashBST`, `ArbolAVL` retornan códigos de error (bool, nullptr). Las capas de interfaz interpretan y muestran mensajes.

2. **Validación en la capa adecuada.** La validación de formato de archivo ocurre en `cargar()`. La validación de entrada del usuario ocurre en la interfaz.

3. **No silenciar errores críticos.** Fallas de memoria (`bad_alloc`) se propagan hasta `main()` donde se capturan y se muestra un mensaje antes de salir.

4. **Advertencias no fatales.** Líneas mal formateadas en el archivo se reportan pero no detienen la carga.

5. **Consistencia en mensajes.** Todos los mensajes de error siguen el formato `"Error: <descripción>"` y las advertencias `"Advertencia: <descripción>"`.

### Gestión de Memoria

- `TablaHashListas::vaciar()`: recorre los 28 buckets, libera cada nodo con `delete`, establece el puntero a `nullptr`.
- `TablaHashBST::~TablaHashBST()`: libera cada `ArbolAVL` con `delete`.
- `ArbolAVL::~ArbolAVL()`: llama a `vaciarAVL()` que recorre recursivamente liberando nodos.
- Copy constructor y assignment operator: `= delete` en todas las clases que manejan memoria dinámica.
- `ParClaveValor*` se crea con `new` y se destruye con `delete`.

---

## 8. Interfaz Gráfica con Raylib

### Especificación de la Ventana

- Tamaño: 1024x768 píxeles
- Título: "HablaCamba — Diccionario del Habla Popular Camba"
- Frame rate: 60 FPS

### Layout de la Ventana

```
┌─────────────────────────────────────────────────────┐
│  HablaCamba — Diccionario del Habla Popular Camba     │
├──────────┬──────────────────────────────────────────┤
│          │  [campo búsqueda] [Buscar] [Parcial]      │
│  Panel   │  ┌──────────────────────────────────────┐│
│  Izq.    │  │ 1. palabra1: definición...           ││
│          │  │ 2. palabra2: definición...           ││
│  Cargar  │  │ 3. palabra3: definición...           ││
│  Agregar │  │ ...                                  ││
│  Eliminar│  └──────────────────────────────────────┘│
│  Estad.  │                                           │
│  Guardar │                                           │
│  [v1/v2] │                                           │
├──────────┴──────────────────────────────────────────┤
│  Estado: Diccionario cargado (1264 palabras)         │
└─────────────────────────────────────────────────────┘
```

### Elementos de la Interfaz

1. **Botón "Cargar Diccionario"**: Abre un diálogo para seleccionar `diccionario.txt`. Llama a `cargar()` en ambas tablas.

2. **Botón "Agregar Palabra"**: Muestra un formulario con campos para "Palabra" y "Definición". Al confirmar, llama a `insertar()` en la tabla activa.

3. **Botón "Eliminar Palabra"**: Si hay una palabra seleccionada en la lista, muestra confirmación y llama a `eliminar()`.

4. **Botón "Estadísticas"**: Muestra tablas comparativas de v1 vs v2 con alturas, colisiones, y comparaciones.

5. **Selector de modo (v1/v2)**: Un toggle que cambia el flag `usarBST`. Afecta a las operaciones de agregar, buscar y eliminar.

6. **Campo de búsqueda + botones "Buscar" y "Parcial"**: El usuario escribe un texto. "Buscar" hace búsqueda exacta, "Parcial" hace búsqueda por substring.

7. **Panel de resultados**: Muestra el listado de palabras. Cuando no hay búsqueda activa, muestra todas las palabras del diccionario.

8. **Barra de estado**: Mensajes de la última operación. Errores en rojo, éxito en verde, información en blanco.

9. **Botón "Guardar"**: Guarda el estado actual del diccionario al archivo.

### Implementación de Botones

```cpp
struct Boton {
    Rectangle rect;
    const char* texto;
    Color colorNormal;
    Color colorHover;
    Color colorTexto;
};

bool dibujarBoton(Boton& btn) {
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
```

### Implementación de Campo de Texto

```cpp
struct CampoTexto {
    Rectangle rect;
    char texto[256];
    int longitud;
    bool activo;
};

void manejarCampoTexto(CampoTexto& campo) {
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
```

### Flujo Principal de Raylib

```cpp
void ejecutarRaylib(TablaHashListas& tListas, TablaHashBST& tBST, bool& usarBST) {
    const int ancho = 1024, alto = 768;
    InitWindow(ancho, alto, "HablaCamba — Diccionario del Habla Popular Camba");
    SetTargetFPS(60);

    // Inicializar elementos de interfaz
    CampoTexto campoBusqueda = { {250, 10, 400, 30}, "", 0, false };
    Boton btnBuscar = { {660, 10, 100, 30}, "Buscar", BLUE, DARKBLUE, WHITE };
    Boton btnParcial = { {770, 10, 120, 30}, "Parcial", BLUE, DARKBLUE, WHITE };
    Boton btnCargar = { {10, 50, 200, 35}, "Cargar Diccionario", GRAY, DARKGRAY, WHITE };
    Boton btnAgregar = { {10, 95, 200, 35}, "Agregar Palabra", GRAY, DARKGRAY, WHITE };
    Boton btnEliminar = { {10, 140, 200, 35}, "Eliminar Palabra", GRAY, DARKGRAY, WHITE };
    Boton btnEstadisticas = { {10, 185, 200, 35}, "Estadísticas", GRAY, DARKGRAY, WHITE };
    Boton btnGuardar = { {10, 230, 200, 35}, "Guardar", GRAY, DARKGRAY, WHITE };
    Boton btnToggle = { {10, 275, 200, 35}, "Cambiar a v2", GREEN, DARKGREEN, WHITE };

    char estado[512] = "Bienvenido a HablaCamba. Cargue un diccionario para empezar.";
    char resultadoBusqueda[1024] = "";

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // Barra de título
        DrawText("HablaCamba — Diccionario del Habla Popular Camba", 10, 10, 24, DARKBLUE);

        // Manejar eventos
        manejarCampoTexto(campoBusqueda);

        if (dibujarBoton(btnBuscar)) {
            if (campoBusqueda.texto[0] != '\0') {
                TablaHashListas* t = usarBST ? nullptr : &tListas;
                const char* res = usarBST ? tBST.buscar(campoBusqueda.texto)
                                          : tListas.buscar(campoBusqueda.texto);
                if (res) {
                    snprintf(resultadoBusqueda, sizeof(resultadoBusqueda),
                             "%s: %s", campoBusqueda.texto, res);
                    snprintf(estado, sizeof(estado), "Encontrada: %s", campoBusqueda.texto);
                } else {
                    resultadoBusqueda[0] = '\0';
                    snprintf(estado, sizeof(estado),
                             "'%s' no encontrada", campoBusqueda.texto);
                }
            }
        }

        if (dibujarBoton(btnParcial)) {
            // Búsqueda parcial (simplificado)
            snprintf(estado, sizeof(estado), "Búsqueda parcial: '%s'", campoBusqueda.texto);
        }

        if (dibujarBoton(btnCargar)) {
            if (tListas.cargar("data/diccionario.txt") &&
                tBST.cargar("data/diccionario.txt")) {
                snprintf(estado, sizeof(estado), "Diccionario cargado exitosamente.");
            } else {
                snprintf(estado, sizeof(estado), "Error al cargar el diccionario.");
            }
        }

        if (dibujarBoton(btnToggle)) {
            usarBST = !usarBST;
            snprintf(btnToggle.texto, 50, "Cambiar a %s",
                     usarBST ? "v1 (Listas)" : "v2 (AVL)");
            snprintf(estado, sizeof(estado), "Modo: %s",
                     usarBST ? "v2 - AVL" : "v1 - Listas Enlazadas");
        }

        // Barra de estado
        DrawRectangle(0, alto - 40, ancho, 40, LIGHTGRAY);
        DrawText(estado, 10, alto - 35, 18, DARKGRAY);

        // Panel de resultados
        if (resultadoBusqueda[0] != '\0') {
            DrawText(resultadoBusqueda, 250, 60, 20, BLACK);
        }

        EndDrawing();
    }

    CloseWindow();
}
```

---

## 9. Script de Extracción: `scripts/extraer_pdfs.py`

### Funcionamiento

1. Lee cada PDF con PyMuPDF (`fitz`)
2. Extrae texto de todas las páginas
3. Detecta palabras en **mayúscula sostenida** como entrada nueva
4. Acumula líneas siguientes como definición hasta encontrar otra palabra
5. Normaliza la palabra a minúsculas
6. Filtra duplicados (set de palabras vistas)
7. Escribe en `data/diccionario.txt` con formato `palabra|definición`

### Código

```python
import fitz
import os

RUTA_PDFS = "Habla popular scz"
RUTA_SALIDA = "../data/diccionario.txt"


def es_palabra(linea: str) -> bool:
    """Determina si una línea es una palabra del diccionario (mayúscula sostenida)."""
    linea = linea.strip()
    if len(linea) < 2 or len(linea) > 30:  # filtrar títulos largos
        return False
    tiene_letra = False
    for c in linea:
        if c.isalpha():
            tiene_letra = True
            if not c.isupper():
                return False
    return tiene_letra


def extraer_pdf(ruta: str) -> list[tuple[str, str]]:
    """Extrae pares (palabra, definición) de un PDF."""
    doc = fitz.open(ruta)
    texto_completo = ""
    for pagina in doc:
        texto_completo += pagina.get_text() + "\n"
    doc.close()

    lineas = texto_completo.split("\n")
    entradas = []
    palabra_actual = None
    definicion_actual = []

    for linea in lineas:
        linea_limpia = linea.strip()
        if not linea_limpia:
            continue
        if es_palabra(linea_limpia):
            if palabra_actual and definicion_actual:
                definicion = " ".join(definicion_actual).strip()
                entradas.append((palabra_actual, definicion))
            palabra_actual = linea_limpia.lower()
            definicion_actual = []
        elif palabra_actual and not es_palabra(linea_limpia):
            definicion_actual.append(linea_limpia)

    # Última entrada
    if palabra_actual and definicion_actual:
        definicion = " ".join(definicion_actual).strip()
        entradas.append((palabra_actual, definicion))

    return entradas


def main():
    if not os.path.exists(RUTA_PDFS):
        print(f"Error: No se encuentra el directorio '{RUTA_PDFS}'")
        return

    todas = []
    vistas = set()
    total_duplicados = 0

    for archivo in sorted(os.listdir(RUTA_PDFS)):
        if not archivo.endswith(".pdf"):
            continue
        ruta = os.path.join(RUTA_PDFS, archivo)
        print(f"Procesando: {archivo}...", end=" ")
        entradas = extraer_pdf(ruta)
        nuevas = 0
        for palabra, defi in entradas:
            if palabra not in vistas:
                vistas.add(palabra)
                todas.append((palabra, defi))
                nuevas += 1
            else:
                total_duplicados += 1
        print(f"{nuevas} nuevas (de {len(entradas)} totales)")

    todas.sort(key=lambda x: x[0])

    os.makedirs(os.path.dirname(RUTA_SALIDA), exist_ok=True)
    with open(RUTA_SALIDA, "w", encoding="utf-8") as f:
        for palabra, defi in todas:
            f.write(f"{palabra}|{defi}\n")

    print(f"\nTotal: {len(todas)} entradas únicas escritas en {RUTA_SALIDA}")
    print(f"Duplicados filtrados: {total_duplicados}")


if __name__ == "__main__":
    main()
```

### Uso

```bash
cd hablacamba/scripts
pip install pymupdf
python extraer_pdfs.py
```

---

## 10. Makefile

### Código

```makefile
CXX = g++
CXXFLAGS = -std=c++17 -Iinclude -Wall -Wextra -pedantic -g

SRC = main.cpp \
      src/arbol_avl.cpp \
      src/tabla_hash_listas.cpp \
      src/tabla_hash_bst.cpp

OBJ = $(SRC:.cpp=.o)
OUT = hablacamba.exe

.PHONY: all cli clean run

# Target completo (con Raylib)
all: LDFLAGS = $(shell pkg-config --libs raylib 2>nul || echo "-lraylib -lgdi32 -lwinmm")
all: CXXFLAGS += $(shell pkg-config --cflags raylib 2>nul || echo "")
all: $(OUT)

# Target solo consola (sin Raylib)
cli: CXXFLAGS += -DMODO_CONSOLA
cli: $(SRC)
	$(CXX) $(CXXFLAGS) -o hablacamba_cli.exe $^

$(OUT): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(OUT) hablacamba_cli.exe

run: $(OUT)
	./$(OUT)
```

### Notas de Compilación

- **MSYS2 MinGW64:** `mingw32-make` para compilar. Raylib se instala con `pacman -S mingw-w64-x86_64-raylib`.
- **Modo consola puro:** `mingw32-make cli` produce `hablacamba_cli.exe` sin dependencia de Raylib.
- La bandera `-DMODO_CONSOLA` permite que `main.cpp` compile sin código de Raylib.

---

## 11. Orden de Implementación

| Paso | Archivos | Depende de | Descripción | Verificación |
|---|---|---|---|---|
| 0 | Directorios, `scripts/extraer_pdfs.py` | Nada | Setup inicial + generación de datos | `python extraer_pdfs.py` produce `data/diccionario.txt` |
| 1 | `include/par_clave_valor.hpp` | Nada | Struct base con constructor | Compila sin errores |
| 2 | `include/arbol_avl.hpp`, `src/arbol_avl.cpp` | Paso 1 | AVL con rotaciones, insertar, buscar, eliminar | Probar con 100 palabras, verificar alturas |
| 3 | `include/tabla_hash_listas.hpp`, `src/tabla_hash_listas.cpp` | Paso 1 | Hash table con listas enlazadas | Cargar diccionario, buscar palabras |
| 4 | `include/tabla_hash_bst.hpp`, `src/tabla_hash_bst.cpp` | Paso 2 | Hash table con AVL | Mismas pruebas que paso 3 |
| 5 | `main.cpp` (consola) | Pasos 3 y 4 | Menú interactivo + CLI | Probar cada opción del menú |
| 6 | `main.cpp` (Raylib) | Pasos 3, 4, 5 | Interfaz gráfica | Probar todas las operaciones desde GUI |
| 7 | `Makefile` final | Todo | Compilación con y sin Raylib | `make` y `make cli` producen ejecutables |

---

## 12. Pruebas de Verificación

### Pruebas Unitarias (ArbolAVL)

1. Insertar 100 palabras en orden alfabético → verificar altura ≤ log₂(n)+1
2. Insertar 100 palabras en orden inverso → misma verificación
3. Insertar 100 palabras en orden aleatorio → misma verificación
4. Buscar palabra existente → retorna definición correcta
5. Buscar palabra inexistente → retorna nullptr
6. Eliminar hoja → árbol sigue siendo válido
7. Eliminar nodo con 1 hijo → árbol sigue siendo válido
8. Eliminar nodo con 2 hijos → árbol sigue siendo válido
9. Eliminar raíz → nueva raíz es el sucesor inorden

### Pruebas Unitarias (TablaHashListas)

1. Cargar archivo completo → 1264 palabras
2. Buscar palabra conocida → definición correcta
3. Buscar palabra inexistente → nullptr
4. Insertar palabra nueva → existe después
5. Insertar duplicado → false, no se modifica
6. Eliminar palabra existente → ya no existe
7. Eliminar palabra inexistente → false
8. Listar todas → palabras en orden alfabético
9. Buscar parcial "camba" → todas las palabras que contienen "camba"
10. Guardar y recargar → mismo contenido

### Pruebas Unitarias (TablaHashBST)

1. Mismas pruebas que TablaHashListas
2. Verificar que resultados de búsqueda son idénticos
3. Verificar que comparaciones son menores o iguales

### Pruebas de Integración

1. Cargar diccionario → buscar 10 palabras al azar → verificar definiciones
2. Agregar 5 palabras → listar todas → verificar que aparecen
3. Eliminar 3 palabras → listar todas → verificar que no aparecen
4. Comparar rendimiento de búsqueda para una palabra larga
5. Guardar → salir → volver a entrar → cargar → verificar persistencia

### Pruebas de Error

1. Intentar cargar archivo inexistente → mensaje de error claro
2. Insertar palabra con `|` → mensaje de error
3. Eliminar palabra inexistente → mensaje de "no encontrada"
4. Ingresar opción de menú no numérica o fuera de rango → pedir de nuevo
5. Ejecutar comando CLI sin argumentos suficientes → mostrar uso correcto

---

## 13. Comparación de Rendimiento Esperada

Con ~1264 palabras y 28 buckets:

| Métrica | v1 (Listas) | v2 (AVL) |
|---|---|---|
| Palabras por bucket (promedio) | 45.14 | 45.14 |
| Máximo colisiones/altura | ~52 palabras | ~7 de altura |
| Mínimo colisiones/altura | ~38 palabras | ~6 de altura |
| Comparaciones promedio (búsqueda exitosa) | ~22.5 | ~5-6 |
| Comparaciones peor caso | ~52 | ~7 |
| Mejora esperada | — | ~4x a ~8x |

La mejora real depende de la distribución de las palabras en los buckets (determinada por la función hash). El AVL garantiza balance independientemente del orden de inserción.

---

## 14. Notas Técnicas Adicionales

### Portabilidad de `strcasecmp`

```cpp
#ifdef _WIN32
#define strcasecmp _stricmp
#endif
```

### Definiciones útiles

```cpp
// Helper para comparación de ParClaveValor** con qsort
int compararParClaveValor(const void* a, const void* b) {
    const ParClaveValor* pa = *(const ParClaveValor**)a;
    const ParClaveValor* pb = *(const ParClaveValor**)b;
    return strcasecmp(pa->clave, pb->clave);
}

// Función max
int max(int a, int b) {
    return (a > b) ? a : b;
}
```

### Altura en AVL

- Altura de `nullptr` = 0
- Altura de una hoja = 1
- Factor de balance = altura(izquierdo) - altura(derecho)
- AVL válido: factor de balance ∈ {-1, 0, 1}

### Prohibición de Copia

Todas las clases con memoria dinámica deben tener:

```cpp
Clase(const Clase&) = delete;
Clase& operator=(const Clase&) = delete;
```

---

## Resumen del Flujo Completo

```
[12 PDFs del docente]           ← Fuente original (~1264 palabras)
       ↓
[scripts/extraer_pdfs.py]       ← Extrae, parsea, normaliza, filtra duplicados
       ↓
[data/diccionario.txt]          ← Archivo estructurado: palabra|definición (UTF-8)
       ↓
[hablacamba.exe]                 ← C++17 sin STL
       ↓
┌──────────────────────────────────────────┐
│  Núcleo de Datos                        │
│  ┌──────────────────┐  ┌──────────────┐ │
│  │ TablaHashListas  │  │ TablaHashBST │ │
│  │ 28 buckets       │  │ 28 buckets   │ │
│  │ Listas enlazadas │  │ Árboles AVL  │ │
│  │ O(n/28) búsqueda │  │ O(log n/28)  │ │
│  └──────────────────┘  └──────────────┘ │
└──────────────────────────────────────────┘
       ↓
┌──────────────────┐    ┌──────────────────┐
│  Consola (--cli)  │    │  Raylib GUI      │
│  Menú interactivo │    │  Ventanas        │
│  + colores ANSI  │    │  + botones       │
│  + comandos CLI  │    │  + listas        │
└──────────────────┘    └──────────────────┘
       ↓
[Estadísticas comparativas v1 vs v2]
```

---

*Fin del plan de implementación detallado. Este documento sirve como guía técnica completa para construir el proyecto HablaCamba de principio a fin.*

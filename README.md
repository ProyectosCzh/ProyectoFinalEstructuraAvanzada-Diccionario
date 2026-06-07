# HABLACAMBA — Diccionario del Habla Popular Camba

**Tabla hash con manejo de colisiones: listas enlazadas vs árboles AVL**

Proyecto académico de Estructuras de Datos y Algoritmos en C++17. Implementa un diccionario del habla popular de Santa Cruz utilizando una **tabla hash de 28 posiciones** con dos estrategias de resolución de colisiones: **listas enlazadas** (v1) y **árboles AVL auto-balanceados** (v2), con el objetivo de comparar métricas de rendimiento entre ambas. Todas las estructuras fueron implementadas manualmente. El programa ofrece **tres modos de interfaz**: gráfico (Raylib, en desarrollo), consola interactiva y comandos directos.

---

## Contenido

1. [Descripción General y Consigna](#1-descripción-general-y-consigna)
2. [Marco Teórico — Estructuras de Datos](#2-marco-teórico--estructuras-de-datos)
   - 2.1 [Tabla Hash](#21-tabla-hash)
   - 2.2 [Listas Enlazadas](#22-listas-enlazadas)
   - 2.3 [Árbol AVL](#23-árbol-avl)
   - 2.4 [Comparación: Listas vs AVL en tabla hash](#24-comparación-listas-vs-avl-en-tabla-hash)
3. [Arquitectura del Proyecto](#3-arquitectura-del-proyecto)
   - 3.1 [Separación núcleo / presentación](#31-separación-núcleo--presentación)
   - 3.2 [Flujo de datos](#32-flujo-de-datos)
   - 3.3 [Mapa de archivos](#33-mapa-de-archivos)
4. [Implementación](#4-implementación)
   - 4.1 [ParClaveValor — unidad de almacenamiento](#41-parclavevalor--unidad-de-almacenamiento)
   - 4.2 [Tabla Hash v1 (listas enlazadas)](#42-tabla-hash-v1-listas-enlazadas)
   - 4.3 [Árbol AVL](#43-árbol-avl)
   - 4.4 [Tabla Hash v2 (AVL por bucket)](#44-tabla-hash-v2-avl-por-bucket)
5. [Normalización UTF-8 y Manejo de Acentos](#5-normalización-utf-8-y-manejo-de-acentos)
6. [Interfaces de Usuario](#6-interfaces-de-usuario)
   - 6.1 [Raylib GUI](#61-raylib-gui)
   - 6.2 [Consola interactiva](#62-consola-interactiva)
   - 6.3 [CLI de comandos directos](#63-cli-de-comandos-directos)
7. [Comparativa de Rendimiento v1 vs v2](#7-comparativa-de-rendimiento-v1-vs-v2)
8. [Preparación de Datos](#8-preparación-de-datos)
9. [Compilación y Uso](#9-compilación-y-uso)
10. [Referencia de Comandos CLI](#10-referencia-de-comandos-cli)
11. [Decisiones de Diseño y Conclusiones](#11-decisiones-de-diseño-y-conclusiones)

---

## 1. Descripción General y Consigna

### Consigna del Docente

> *"Explorando los diccionarios — Hash table. Desarrollar un algoritmo que permita implementar una tabla hash para representar un diccionario del 'habla popular de santa cruz' que permita resolver las siguientes actividades:*
>
> 1. *cargar desde un archivo las palabras y sus significados;*
> 2. *agregar una palabra y su significado al diccionario;*
> 3. *determinar si una palabra existe y mostrar su significado;*
> 4. *borrar una palabra del diccionario;*
> 5. *la tabla debe tener 28 posiciones y manejar las colisiones con lista enlazadas;*
> 6. *mejorar el rendimiento de la tabla utilizando árboles binarios de búsqueda."*

### Cumplimiento de Requisitos

| # | Requisito | Estado | Implementación |
|---|-----------|--------|----------------|
| 1 | Cargar palabras desde archivo | ✅ | `TablaHashListas::cargar()` / `TablaHashBST::cargar()` |
| 2 | Agregar palabra y significado | ✅ | `TablaHashListas::insertar()` / `TablaHashBST::insertar()` |
| 3 | Buscar palabra y mostrar significado | ✅ | `TablaHashListas::buscar()` / `TablaHashBST::buscar()` |
| 4 | Borrar palabra del diccionario | ✅ | `TablaHashListas::eliminar()` / `TablaHashBST::eliminar()` |
| 5 | Tabla hash 28 posiciones + listas enlazadas (v1) | ✅ | `include/tabla_hash_listas.hpp` + `src/tabla_hash_listas.cpp` |
| 6 | Mejora con árboles binarios de búsqueda (v2) | ✅ | `include/tabla_hash_bst.hpp` + `src/tabla_hash_bst.cpp` + `src/arbol_avl.cpp` |
| 7 | Comparativa de rendimiento v1 vs v2 | ✅ | `main.cpp` — opciones "comparar" y "estadísticas" |

### Funcionalidades Adicionales

- Listado completo de palabras ordenado alfabéticamente
- Búsqueda parcial por substring (case-insensitive con soporte de acentos)
- Carga y guardado de diccionario desde/hacia archivo
- Dos implementaciones simultáneas para comparación directa
- Normalización UTF-8 de caracteres acentuados

---

## 2. Marco Teórico — Estructuras de Datos

### 2.1 Tabla Hash

Una **tabla hash** (o tabla de dispersión) es una estructura de datos que asocia **claves** con **valores** mediante una **función hash**. La función hash transforma la clave en un índice dentro de un arreglo (llamado *bucket array* o *tabla*), permitiendo acceso en tiempo **O(1) promedio** para inserción, búsqueda y eliminación.

**Componentes fundamentales:**

- **Buckets**: cada posición del arreglo se denomina *bucket*. En este proyecto, la tabla tiene **28 buckets**.
- **Función hash**: mapea una clave a un índice entre 0 y 27.
- **Colisión**: ocurre cuando dos claves distintas producen el mismo índice hash.

**Función hash implementada:**

```
hash(clave) = (suma de los valores numéricos de cada carácter normalizado) % 28
```

Se suman los valores de los caracteres después de aplicar `normalizarCaracter()`, que convierte caracteres acentuados a su base latina (á → a) y aplica `tolower()`. Esto garantiza que búsquedas como `"camión"` y `"CAMION"` retornen el mismo índice.

**Por qué 28 buckets:** La consigna especifica 28 posiciones. Con ~1200 palabras, esto produce un **promedio de ~43 palabras por bucket** en una distribución perfecta, aunque en la práctica la distribución depende de la función hash y los datos.

#### Manejo de colisiones

Cuando dos palabras caen en el mismo bucket, se necesita una estrategia para almacenarlas. Este proyecto implementa dos:

| Estrategia | Estructura por bucket | Complejidad búsqueda |
|------------|----------------------|---------------------|
| **v1: Listas enlazadas** | Lista simplemente enlazada | O(n) donde n = tamaño del bucket |
| **v2: Árbol AVL** | Árbol AVL auto-balanceado | O(log n) donde n = tamaño del bucket |

### 2.2 Listas Enlazadas

Una **lista simplemente enlazada** es una estructura lineal donde cada elemento (nodo) contiene un dato y un puntero al siguiente nodo en la secuencia.

**Características:**

- **Inserción al frente**: O(1) — se coloca el nuevo nodo como cabeza de la lista.
- **Búsqueda lineal**: O(n) — debe recorrer la lista desde la cabeza hasta encontrar la clave.
- **Eliminación**: O(n) — requiere encontrar el nodo anterior al que se desea eliminar.
- **No requiere reordenamiento**: los elementos se mantienen en el orden de inserción.

En el contexto de la tabla hash, cada bucket contiene una lista enlazada con todas las palabras cuyo hash coincide. La longitud de cada lista representa el número de **colisiones** en ese bucket. Una distribución ideal tiene listas cortas y aproximadamente iguales.

**Ventajas:** implementación simple, sin balanceo, inserción rápida.

**Desventajas:** búsqueda O(n) en el bucket, que con 43+ palabras por bucket puede ser lento.

### 2.3 Árbol AVL

Un **árbol AVL** (Adelson-Velsky y Landis, 1962) es un árbol binario de búsqueda **auto-balanceado** que mantiene la diferencia de altura entre los subárboles izquierdo y derecho de cada nodo en el conjunto {-1, 0, +1}.

**Propiedades:**

- **Factor de balance:** `altura(izquierdo) - altura(derecho) ∈ {-1, 0, +1}`
- **Altura máxima:** O(log n) — garantiza que el árbol permanece balanceado.
- **Búsqueda:** O(log n) en el peor caso, a diferencia de O(n) en un BST degenerado.

**Rotaciones:** cuando un nodo queda desbalanceado (|factor| > 1), se aplican rotaciones para restaurar el balance:

| Rotación | Condición | Acción |
|----------|-----------|--------|
| **LL (Derecha)** | Desbalance a la izquierda del hijo izquierdo | Rotar derecha sobre el nodo desbalanceado |
| **RR (Izquierda)** | Desbalance a la derecha del hijo derecho | Rotar izquierda sobre el nodo desbalanceado |
| **LR (Izquierda-Derecha)** | Desbalance a la derecha del hijo izquierdo | Rotar izquierda al hijo, luego derecha al nodo |
| **RL (Derecha-Izquierda)** | Desbalance a la izquierda del hijo derecho | Rotar derecha al hijo, luego izquierda al nodo |

**Implementación de rotaciones:**

```
Rotación Derecha (LL):
    y               x
   / \             / \
  x   T3    →     T1  y
 / \                 / \
T1  T2              T2  T3

Rotación Izquierda (RR):
    x               y
   / \             / \
  T1  y     →     x   T3
     / \         / \
    T2  T3      T1  T2
```

En este proyecto, se optó por AVL en lugar de un BST simple porque los datos del diccionario, al estar ordenados alfabéticamente, insertados secuencialmente en un BST producirían un árbol degenerado equivalente a una lista enlazada (O(n)). AVL garantiza O(log n) independientemente del orden de inserción.

### 2.4 Comparación: Listas vs AVL en tabla hash

| Aspecto | v1 — Listas Enlazadas | v2 — AVL |
|---------|----------------------|----------|
| **Estructura interna** | Lista simplemente enlazada por bucket | Árbol AVL por bucket |
| **Búsqueda** | O(n) donde n = tamaño del bucket | O(log n) donde n = tamaño del bucket |
| **Inserción** | O(1) (al frente) | O(log n) (con re-balanceo) |
| **Eliminación** | O(n) (búsqueda + eliminación) | O(log n) (con re-balanceo) |
| **Complejidad implementación** | Baja | Alta (4 rotaciones + factor de balance) |
| **Memoria adicional** | 1 puntero por nodo (`siguiente`) | 2 punteros por nodo (`izquierdo`, `derecho`) + entero `altura` |
| **Peor caso** | Todas las palabras en un solo bucket → O(N) | Árbol balanceado → O(log N) |

**Conclusión teórica:** v2 debería ser significativamente más rápido en búsquedas dentro de buckets grandes. La sección 7 muestra las métricas obtenidas.

---

## 3. Arquitectura del Proyecto

### 3.1 Separación núcleo / presentación

El proyecto sigue una **arquitectura en capas** donde la lógica de negocio (estructuras de datos, operaciones del diccionario, métricas) está completamente separada de la presentación (consola o interfaz gráfica). Las clases del núcleo (`TablaHashListas`, `TablaHashBST`, `ArbolAVL`, `ParClaveValor`) no contienen ningún código de interfaz. Toda la comunicación con el usuario ocurre exclusivamente en la capa de presentación (`main.cpp` para consola, `raylib_gui.cpp` para interfaz gráfica).

Beneficios de esta arquitectura:
- El núcleo puede probarse de forma automatizada sin interfaz.
- Cambiar la interfaz no requiere modificar las estructuras de datos.
- Código más limpio, mantenible y con responsabilidades bien definidas.

### 3.2 Flujo de datos

```
PDFs fuente            Script Python         TablaHashListas (v1)
(12 PDFs del           ──────────────→       TablaHashBST (v2)
 habla popular)        extraer_pdfs.py            ↑
                              │                  │
                              ↓                  │
                        diccionario.txt     Carga desde
                        (palabra|def.)      archivo
                              │                  │
                              ↓                  ↓
                                          ┌──────────────┐
                                          │   main.cpp   │
                                          │  (control)   │
                                          └──────┬───────┘
                                                 │
                                    ┌────────────┴────────────┐
                                    ↓                        ↓
                            Raylib GUI 🚧           Consola + CLI ✅
```

### 3.3 Mapa de archivos

```
hablacamba/
├── include/                          # Headers del núcleo
│   ├── par_clave_valor.hpp           # Struct ParClaveValor + funciones de normalización
│   ├── arbol_avl.hpp                 # Clase ArbolAVL (auto-balanceado)
│   ├── tabla_hash_listas.hpp         # Clase TablaHashListas (v1: listas enlazadas)
│   ├── tabla_hash_bst.hpp            # Clase TablaHashBST (v2: AVL por bucket)
│   └── raylib_wrapper.hpp            # Prototipo de entrada a la GUI Raylib
│
├── src/                              # Implementaciones
│   ├── arbol_avl.cpp                 # Rotaciones, inserción, búsqueda, eliminación AVL
│   ├── tabla_hash_listas.cpp         # Hash, CRUD, carga/guarda archivo, estadísticas v1
│   ├── tabla_hash_bst.cpp            # Delegación a ArbolAVL por bucket, estadísticas v2
│   └── raylib_gui.cpp                # Interfaz gráfica (Raylib) 🚧
│
├── scripts/
│   └── extraer_pdfs.py               # Python: extrae palabras desde PDFs
│
├── data/
│   └── diccionario.txt               # ~633 entradas formato palabra|definición
│
├── main.cpp                          # Entry point: detecta modo y enruta
├── Makefile                          # Compilación con g++ -std=c++17
├── CONSIGNADOCENTE.md                # Consigna original + checklist de cumplimiento
├── PLANDETALLADO.md                  # Plan de implementación detallado
└── README.md                         # Este archivo
```

---

## 4. Implementación

### 4.1 ParClaveValor — unidad de almacenamiento

**Archivo:** `include/par_clave_valor.hpp`

Es la unidad mínima de almacenamiento del diccionario. Cada instancia representa una entrada: una palabra y su definición.

```cpp
struct ParClaveValor {
    char clave[100];          // Palabra (ej: "cambá"), hasta 99 chars + null
    char valor[500];          // Definición, hasta 499 chars + null
    ParClaveValor* siguiente; // v1: lista enlazada (siguiente en el bucket)
    ParClaveValor* izquierdo; // v2: AVL (hijo izquierdo)
    ParClaveValor* derecho;   // v2: AVL (hijo derecho)
    int altura;               // v2: AVL (altura del subárbol, hoja = 1)
};
```

**Notas de diseño:**

- Ambos conjuntos de punteros conviven en el mismo struct. v1 usa solo `siguiente`; v2 usa solo `izquierdo`, `derecho` y `altura`. Esto evita tener que definir dos structs separados.
- `strncpy` seguido de asignación manual de `\0` garantiza que la cadena esté siempre correctamente terminada, incluso si el origen es más largo que el destino.
- Tamaños fijos (100 y 500) suficientes para el dominio. Palabras o definiciones más largas se truncan silenciosamente.

**Funciones auxiliares incluidas en el header:**

- `normalizarCaracter(const char*& s)` — Avanza el puntero y retorna el carácter normalizado (soporte UTF-8 para acentos).
- `compararClaves(const char* a, const char* b)` — Comparación case-insensitive con normalización de acentos.
- `contieneSubstringIC(const char* texto, const char* substr)` — Búsqueda de substring con ignorar mayúsculas/minúsculas y acentos.

### 4.2 Tabla Hash v1 (listas enlazadas)

**Archivos:** `include/tabla_hash_listas.hpp`, `src/tabla_hash_listas.cpp`

```cpp
class TablaHashListas {
    static const int TAM_TABLA = 28;
    ParClaveValor* tabla[TAM_TABLA];  // Arreglo de 28 cabezas de lista
    int comparaciones;                 // Contador de comparaciones para métricas
};
```

#### Función hash

```cpp
int TablaHashListas::hash(const char* clave) const {
    int suma = 0;
    while (*clave) {
        suma += normalizarCaracter(clave);
    }
    return suma % TAM_TABLA;
}
```

Recorre la cadena carácter por carácter a través de `normalizarCaracter()`, que avanza el puntero según la longitud del carácter UTF-8 y retorna su valor normalizado. La suma total se reduce módulo 28.

#### Inserción

```cpp
bool TablaHashListas::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);
    // Verificar si ya existe (evitar duplicados)
    ParClaveValor* actual = tabla[idx];
    while (actual != nullptr) {
        if (compararClaves(actual->clave, clave) == 0) return false;
        actual = actual->siguiente;
    }
    // Insertar al frente de la lista (O(1))
    ParClaveValor* nuevo = new ParClaveValor(clave, valor);
    nuevo->siguiente = tabla[idx];
    tabla[idx] = nuevo;
    return true;
}
```

Estrategia:
1. Calcular hash de la clave.
2. Recorrer la lista del bucket verificando que no exista un duplicado (comparación normalizada).
3. Insertar al frente (cabeza) de la lista enlazada — O(1) una vez verificado que no hay duplicados.

#### Búsqueda

```cpp
const char* TablaHashListas::buscar(const char* clave) {
    int idx = hash(clave);
    ParClaveValor* actual = tabla[idx];
    while (actual != nullptr) {
        comparaciones++;
        if (compararClaves(actual->clave, clave) == 0) {
            return actual->valor;
        }
        actual = actual->siguiente;
    }
    return nullptr;  // No encontrada
}
```

Recorrido lineal de la lista del bucket hasta encontrar la clave. Cada comparación incrementa el contador `comparaciones` para las métricas.

#### Eliminación

```cpp
bool TablaHashListas::eliminar(const char* clave) {
    int idx = hash(clave);
    if (tabla[idx] == nullptr) return false;
    // Caso especial: el primero de la lista
    if (compararClaves(tabla[idx]->clave, clave) == 0) { ... }
    // Caso general: buscar el anterior al que se elimina
    ParClaveValor* actual = tabla[idx];
    while (actual->siguiente != nullptr) {
        if (compararClaves(actual->siguiente->clave, clave) == 0) { ... }
        actual = actual->siguiente;
    }
    return false;
}
```

Maneja tres casos: lista vacía, eliminación del primer nodo (cabeza), y eliminación de un nodo intermedio o final. Requiere O(n) para encontrar el nodo anterior al que se desea eliminar.

#### Carga desde archivo

El formato del archivo es `palabra|definición` con una entrada por línea:

```cpp
bool TablaHashListas::cargar(const char* rutaArchivo) {
    FILE* archivo = fopen(rutaArchivo, "r");
    char linea[1024];
    while (fgets(linea, sizeof(linea), archivo) != nullptr) {
        char* separador = strchr(linea, '|');
        *separador = '\0';
        char* palabra = linea;
        char* definicion = separador + 1;
        insertar(palabra, definicion);
    }
    fclose(archivo);
    return true;
}
```

#### Estadísticas

```cpp
void TablaHashListas::obtenerEstadisticas(int& totalPalabras, int& maxColisiones,
                                           int& minColisiones, double& promColisiones,
                                           int& totalComparaciones) const;
```

Recorre los 28 buckets contando la cantidad de palabras en cada lista. Reporta:
- **Total de palabras** almacenadas.
- **Colisión máxima**: el bucket con más palabras.
- **Colisión mínima**: el bucket con menos palabras.
- **Promedio**: total / 28 (distribución ideal sería ~43 para 1200 palabras).
- **Comparaciones totales** acumuladas desde la última vez que se reinició el contador.

#### Listado ordenado

`listarTodas()` recolecta todos los punteros `ParClaveValor` en un arreglo dinámico y los ordena alfabéticamente con `qsort()` usando la función de comparación `compararParClaveValor`.

#### Búsqueda parcial

`buscarParcial()` itera sobre los 28 buckets, y dentro de cada lista aplica `contieneSubstringIC()` sobre cada clave. Retorna un arreglo dinámico con los resultados ordenados alfabéticamente.

### 4.3 Árbol AVL

**Archivos:** `include/arbol_avl.hpp`, `src/arbol_avl.cpp`

```cpp
class ArbolAVL {
    ParClaveValor* raiz;  // Raíz del árbol
    int comparaciones;     // Contador de comparaciones
};
```

#### Altura y factor de balance

```cpp
int ArbolAVL::altura(ParClaveValor* nodo) {
    if (nodo == nullptr) return 0;
    return nodo->altura;
}

int ArbolAVL::factorBalance(ParClaveValor* nodo) {
    if (nodo == nullptr) return 0;
    return altura(nodo->izquierdo) - altura(nodo->derecho);
}
```

La altura de un nodo hoja es 1. El factor de balance se calcula como altura izquierda menos altura derecha. Un valor fuera del rango {-1, 0, 1} indica desbalance.

#### Rotaciones

**Rotación Derecha (caso LL):**

```cpp
ParClaveValor* ArbolAVL::rotacionDerecha(ParClaveValor* y) {
    ParClaveValor* x = y->izquierdo;
    ParClaveValor* T2 = x->derecho;
    x->derecho = y;
    y->izquierdo = T2;
    // Actualizar alturas
    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));
    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));
    return x;
}
```

**Rotación Izquierda (caso RR):**

```cpp
ParClaveValor* ArbolAVL::rotacionIzquierda(ParClaveValor* x) {
    ParClaveValor* y = x->derecho;
    ParClaveValor* T2 = y->izquierdo;
    y->izquierdo = x;
    x->derecho = T2;
    x->altura = 1 + max(altura(x->izquierdo), altura(x->derecho));
    y->altura = 1 + max(altura(y->izquierdo), altura(y->derecho));
    return y;
}
```

**Rotación LR (Izquierda-Derecha):**

```cpp
ParClaveValor* ArbolAVL::rotacionLR(ParClaveValor* z) {
    z->izquierdo = rotacionIzquierda(z->izquierdo);
    return rotacionDerecha(z);
}
```

**Rotación RL (Derecha-Izquierda):**

```cpp
ParClaveValor* ArbolAVL::rotacionRL(ParClaveValor* z) {
    z->derecho = rotacionDerecha(z->derecho);
    return rotacionIzquierda(z);
}
```

#### Inserción con balanceo

La inserción sigue el algoritmo estándar de AVL:

1. Inserción recursiva como en un BST (usando `compararClaves`).
2. Actualización de alturas en la recursión de retorno.
3. Cálculo del factor de balance.
4. Aplicación de la rotación correspondiente según los 4 casos.

```cpp
ParClaveValor* ArbolAVL::insertarAVL(ParClaveValor* nodo, const char* clave, const char* valor) {
    // 1. Inserción BST
    if (nodo == nullptr) return new ParClaveValor(clave, valor);
    int cmp = compararClaves(clave, nodo->clave);
    if (cmp < 0)      nodo->izquierdo = insertarAVL(nodo->izquierdo, clave, valor);
    else if (cmp > 0) nodo->derecho = insertarAVL(nodo->derecho, clave, valor);
    else              return nodo;  // Duplicado

    // 2. Actualizar altura
    nodo->altura = 1 + max(altura(nodo->izquierdo), altura(nodo->derecho));

    // 3. Balancear
    int balance = factorBalance(nodo);
    if (balance > 1 && compararClaves(clave, nodo->izquierdo->clave) < 0)
        return rotacionDerecha(nodo);
    if (balance < -1 && compararClaves(clave, nodo->derecho->clave) > 0)
        return rotacionIzquierda(nodo);
    if (balance > 1 && compararClaves(clave, nodo->izquierdo->clave) > 0) {
        nodo->izquierdo = rotacionIzquierda(nodo->izquierdo);
        return rotacionDerecha(nodo);
    }
    if (balance < -1 && compararClaves(clave, nodo->derecho->clave) < 0) {
        nodo->derecho = rotacionDerecha(nodo->derecho);
        return rotacionIzquierda(nodo);
    }
    return nodo;
}
```

#### Búsqueda

Búsqueda binaria estándar en un BST, con conteo de comparaciones:

```cpp
ParClaveValor* ArbolAVL::buscarAVL(ParClaveValor* nodo, const char* clave) {
    if (nodo == nullptr) return nullptr;
    comparaciones++;
    int cmp = compararClaves(clave, nodo->clave);
    if (cmp == 0)      return nodo;
    else if (cmp < 0)  return buscarAVL(nodo->izquierdo, clave);
    else               return buscarAVL(nodo->derecho, clave);
}
```

#### Eliminación con balanceo

Sigue el algoritmo AVL estándar:
1. Búsqueda recursiva del nodo a eliminar (usando `compararClaves`).
2. Tres casos: hoja (eliminar directamente), un hijo (reemplazar), dos hijos (reemplazar con el sucesor inorden — el mínimo del subárbol derecho).
3. Re-balanceo en la recursión de retorno, similar a la inserción pero evaluando el factor de balance de los hijos.

#### Recorrido inorden y listado

`obtenerPalabras()` genera un arreglo ordenado alfabéticamente mediante un recorrido **inorden** (izquierdo → nodo → derecho), que para un BST produce la secuencia ordenada ascendente.

#### Búsqueda parcial

`buscarParcial()` realiza un recorrido inorden completo del árbol, aplicando `contieneSubstringIC()` sobre la clave de cada nodo. A pesar de ser O(n), esto es necesario porque la búsqueda por substring no puede aprovechar la estructura ordenada del árbol.

### 4.4 Tabla Hash v2 (AVL por bucket)

**Archivos:** `include/tabla_hash_bst.hpp`, `src/tabla_hash_bst.cpp`

```cpp
class TablaHashBST {
    static const int TAM_TABLA = 28;
    ArbolAVL* arboles[TAM_TABLA];  // Arreglo de 28 punteros a ArbolAVL
    int comparaciones;
};
```

La implementación es un **wrapper** que delega cada operación al `ArbolAVL` correspondiente:

```cpp
bool TablaHashBST::insertar(const char* clave, const char* valor) {
    int idx = hash(clave);
    int compAntes = arboles[idx]->obtenerComparaciones();
    arboles[idx]->insertar(clave, valor);
    comparaciones += (arboles[idx]->obtenerComparaciones() - compAntes);
    return true;
}

const char* TablaHashBST::buscar(const char* clave) {
    int idx = hash(clave);
    return arboles[idx]->buscar(clave);
}
```

**Diferencias clave con v1:**

| Aspecto | v1 (Listas) | v2 (AVL) |
|---------|-------------|----------|
| Estructura por bucket | `ParClaveValor* cabeza` | `ArbolAVL*` (objeto completo) |
| Inserción | Al frente O(1) | En árbol O(log n) con balanceo |
| Búsqueda | Lineal O(n) | Binaria O(log n) |
| Eliminación | Lineal O(n) | Binaria O(log n) |
| Estadísticas | Conteo de colisiones | Altura máxima y promedio de los árboles |

#### Estadísticas (v2)

```cpp
void TablaHashBST::obtenerEstadisticas(int& totalPalabras, int& maxAltura,
                                        double& promAltura,
                                        int& totalComparaciones) const;
```

Recorre los 28 árboles AVL consultando:
- **Total de palabras**: suma de `contarNodos()` de cada árbol.
- **Altura máxima**: la mayor altura entre todos los árboles.
- **Altura promedio**: promedio de alturas de los buckets ocupados.
- **Comparaciones totales**: acumuladas.

---

## 5. Normalización UTF-8 y Manejo de Acentos

### Problema

El español utiliza caracteres acentuados (á, é, í, ó, ú, ü, ñ) que en UTF-8 ocupan 2 bytes. Las funciones tradicionales `tolower()`, `strcmp()` y `strcasecmp()` no funcionan correctamente con estos caracteres porque:

1. `tolower()` solo maneja ASCII (0-127). Los caracteres UTF-8 multi-byte no se transforman.
2. `strcasecmp()` (o `_stricmp` en Windows) tampoco maneja UTF-8 multi-byte.
3. Una búsqueda de `"camión"` debería encontrar `"CAMIÓN"`, `"Camion"`, etc.

### Solución

Se implementaron tres funciones en `include/par_clave_valor.hpp`:

#### `normalizarCaracter(const char*& s)`

Lee un carácter UTF-8 en la posición `s`, avanza el puntero a la siguiente posición, y retorna el carácter normalizado:
- **ASCII (1 byte):** aplica `tolower()`.
- **2 bytes (acentos latinos):** decodifica el punto de código Unicode y mapea: á→a, é→e, í→i, ó→o, ú→u, ñ→n, etc.
- **3 o 4 bytes:** retorna '?' (no se esperan en este dominio).
- **No es un carácter UTF-8 válido:** retorna `tolower()` del primer byte.

```cpp
static inline int normalizarCaracter(const char*& s) {
    unsigned char c = static_cast<unsigned char>(*s);
    if (c == 0) return 0;
    if (c < 0x80) { s++; return tolower(c); }

    if ((c & 0xE0) == 0xC0 && (static_cast<unsigned char>(s[1]) & 0xC0) == 0x80) {
        int cp = ((c & 0x1F) << 6) | (static_cast<unsigned char>(s[1]) & 0x3F);
        s += 2;
        // Mapeo de puntos de código Unicode acentuados
        switch (cp) {
            case 0xC0: ... case 0xE5: return 'a'; // Á, á, etc.
            case 0xC8: ... case 0xEB: return 'e'; // É, é, etc.
            // ...
        }
    }
    // ...
}
```

#### `compararClaves(const char* a, const char* b)`

Compara dos cadenas normalizando carácter por carácter. Retorna negativo, cero o positivo (como `strcmp`), pero con soporte de acentos y case-insensitive.

```cpp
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
```

#### `contieneSubstringIC(const char* texto, const char* substr)`

Busca un substring dentro de un texto, normalizando ambos carácter por carácter. Retorna `true` si encuentra el substring en cualquier posición, ignorando mayúsculas, minúsculas y acentos.

### Impacto

- **En la función hash:** `normalizarCaracter` se usa dentro del hash, por lo que `"camión"`, `"CAMIÓN"` y `"CAMION"` producen el mismo índice.
- **En la búsqueda:** `compararClaves` y `contieneSubstringIC` se usan en todas las operaciones de inserción, búsqueda, eliminación y búsqueda parcial de ambas versiones (v1 y v2).
- **En la ordenación:** `compararParClaveValor` usa `compararClaves`, por lo que el listado ordenado agrupa palabras acentuadas junto con sus formas no acentuadas.

---

## 6. Interfaces de Usuario

El programa ofrece **tres modos de interacción**, determinados por los argumentos de línea de comandos:

```
hablacamba.exe                     → Modo Raylib GUI (interfaz gráfica) 🚧
hablacamba.exe --cli               → Modo consola interactiva (menú con colores) ✅
hablacamba.exe <comando> [args]    → Modo comando directo (CLI) ✅
```

### 6.1 Raylib GUI 🚧 (en proceso)

**Archivos:** `include/raylib_wrapper.hpp`, `src/raylib_gui.cpp`

> **⚠️ IMPORTANTE:** La interfaz gráfica con Raylib se encuentra **en desarrollo y no está completamente implementada**. Puede presentar limitaciones visuales, bugs o funcionalidades incompletas. Se incluye en el proyecto como una exploración de interfaz gráfica, pero **el modo consola (`--cli`) y los comandos directos funcionan a la perfección**.

La GUI intenta ofrecer:
- Ventana de 1024×768 con fondo blanco.
- Campo de búsqueda y botones: Buscar, Parcial, Cargar, Agregar, Eliminar, Estadísticas, Guardar, Cambiar modo, Listar Todas.
- Formulario de agregar palabra con dos campos (palabra y definición).
- Área de resultados con scroll por rueda del mouse.
- Barra de estado en la parte inferior.

La compilación con Raylib requiere tener la librería instalada. Si no está disponible, usar `make cli` para la versión de consola.

### 6.2 Consola interactiva ✅

**Entrada:** `hablacamba.exe --cli`

Ofrece un menú numerado con 11 opciones, colores ANSI y feedback visual claro:

```
============================================
     HABLACAMBA - Diccionario Camba
   Habla Popular Camba de Santa Cruz
============================================

Modo actual: v1 - Listas Enlazadas (v2 - AVL disponible)

  1. Cargar diccionario desde archivo
  2. Agregar palabra
  3. Buscar palabra
  4. Borrar palabra
  5. Mostrar estadisticas
  6. Cambiar modo (v1 <-> v2)
  7. Comparar rendimiento v1 vs v2
  8. Guardar diccionario a archivo
  9. Listar todas las palabras
 10. Busqueda parcial por substring
 11. Salir
```

**Colores ANSI utilizados:**
| Color | Uso |
|-------|-----|
| `\033[32m` Verde | Operaciones exitosas |
| `\033[31m` Rojo | Errores |
| `\033[33m` Amarillo | Advertencias |
| `\033[36m` Cian | Encabezados del menú |
| `\033[34m` Azul | Modo v1 activo |
| `\033[32m` Verde | Modo v2 activo |
| `\033[1m` Negrita | Énfasis |

**Funcionalidades del menú:**

| Opción | Acción |
|--------|--------|
| 1 | Carga `data/diccionario.txt` en ambas estructuras (v1 y v2) |
| 2 | Agrega una palabra con validación de pipe (`\|`) |
| 3 | Busca y muestra significado en el modo activo |
| 4 | Elimina una palabra del modo activo |
| 5 | Muestra estadísticas de v1 y v2 simultáneamente |
| 6 | Alterna entre v1 (listas) y v2 (AVL) |
| 7 | Busca una misma palabra en v1 y v2, mostrando comparaciones y factor de mejora |
| 8 | Guarda el diccionario del modo activo a archivo |
| 9 | Lista todas las palabras ordenadas alfabéticamente |
| 10 | Búsqueda parcial por substring (case-insensitive + acentos) |
| 11 | Salir |

### 6.3 CLI de comandos directos ✅

**Entrada:** `hablacamba.exe <comando> [argumentos]`

Permite ejecutar operaciones individuales sin entrar al menú interactivo. Ideal para scripts o uso rápido desde la terminal. Ver [sección 10](#10-referencia-de-comandos-cli) para la referencia completa.

---

## 7. Comparativa de Rendimiento v1 vs v2

### Medición

El programa implementa dos mecanismos de comparación:

#### Opción "comparar" (menú opción 7 o comando directo)

Busca una misma palabra en ambas estructuras, reiniciando contadores antes de cada búsqueda:

```
Buscando 'cambá'...
  v1 (Listas): 12 comparaciones -> encontrada
  v2 (AVL):    4 comparaciones -> encontrada
  Mejora: 3.0x
```

#### Opción "estadísticas" (menú opción 5 o comando directo)

Muestra métricas globales de ambas estructuras:

```
===== v1 - Listas Enlazadas =====
Total palabras: 633
Colision maxima: 42
Colision minima: 16
Promedio: 22.61 palabras/bucket
Comparaciones: 0

===== v2 - AVL =====
Total palabras: 633
Altura maxima: 8
Altura promedio: 5.54
Comparaciones: 0
```

### Análisis teórico

| Escenario | v1 (Listas) | v2 (AVL) |
|-----------|-------------|----------|
| Bucket con 1 palabra | 1 comparación | 1 comparación |
| Bucket con 10 palabras | 5.5 promedio | ~3.3 promedio |
| Bucket con 20 palabras | 10.5 promedio | ~4.4 promedio |
| Bucket con 42 palabras (peor caso observado) | 21.5 promedio | ~5.4 promedio |

Para un bucket de tamaño **n**:
- **v1:** n/2 comparaciones promedio (búsqueda lineal).
- **v2:** log₂(n) comparaciones promedio (búsqueda binaria en AVL).

La mejora es más significativa cuanto mayor es el bucket. En el peor caso de 42 palabras en un bucket, la mejora teórica es aproximadamente **21.5 / 5.4 ≈ 4x**.

### Limitaciones de la medición

- Los contadores de `TablaHashBST` no son exactos porque la búsqueda dentro de cada `ArbolAVL` incrementa su propio contador interno, que luego se consulta acumulativamente.
- Las comparaciones no incluyen el costo de la función hash (idéntico en ambas versiones).
- La distribución de palabras por bucket depende de la función hash y los datos, no de la estructura interna.

---

## 8. Preparación de Datos

### Script de extracción

**Archivo:** `scripts/extraer_pdfs.py`

**Propósito:** Extraer palabras y definiciones desde los PDFs fuente del habla popular camba y generar `data/diccionario.txt` en el formato requerido.

**Dependencia:** PyMuPDF (`fitz`)

```python
import fitz  # PyMuPDF

def es_palabra(linea: str) -> bool:
    """Detecta si una línea es una palabra (todo mayúsculas, 2-30 chars)"""
    return linea.strip().isupper() and 2 <= len(linea.strip()) <= 30

def extraer_pdf(ruta: str) -> list[tuple[str, str]]:
    """Parsea un PDF y extrae pares (palabra, definición)"""
    doc = fitz.open(ruta)
    # ... extrae texto, detecta palabras en mayúsculas como claves
```

**Algoritmo del script:**

1. Lee cada PDF con PyMuPDF.
2. Detecta palabras clave (líneas en mayúsculas sostenidas, 2-30 caracteres).
3. Acumula líneas siguientes como definición hasta encontrar la siguiente palabra.
4. Normaliza: convierte la palabra a minúsculas, limpia la definición.
5. Deduplica: si una palabra ya fue vista en otro PDF, se ignora.
6. Ordena alfabéticamente y escribe en `data/diccionario.txt`.

**Resultado:** `data/diccionario.txt` con ~633 entradas en formato `palabra|definición`:

```
a la olla|Criticar sin ver los defectos propios.
a piyuyo|Que se queda sin nada. Se queda a pie.
abierta|Dejar una persona a otra poco menos que estupefacta con una sorpresa.
...
```

---

## 9. Compilación y Uso

### Requisitos

| Herramienta | Versión | Propósito |
|-------------|---------|-----------|
| **g++** (MinGW-w64 / MSYS2) | C++17 | Compilador |
| **GNU Make** | 4.4+ | Automatización de compilación |
| **raylib** (opcional) | 5.x | Interfaz gráfica (solo para `make`) |

### Compilación

#### Con interfaz gráfica Raylib (por defecto)

```bash
make
# Genera hablacamba.exe
```

Requiere Raylib instalado y detectable por `pkg-config`. Si no está disponible, la compilación fallará.

#### Solo consola (recomendado)

```bash
make cli
# Genera hablacamba_cli.exe (no requiere Raylib)
```

Compila con la bandera `-DMODO_CONSOLA` que excluye el código de Raylib.

#### Limpiar

```bash
make clean
```

### Ejecución

```bash
# Modo consola interactiva (recomendado para uso general)
hablacamba_cli.exe

# O también usando --cli desde el ejecutable completo
hablacamba.exe --cli

# Comandos directos
hablacamba_cli.exe cargar data/diccionario.txt
hablacamba_cli.exe buscar cambá
hablacamba_cli.exe estadisticas
```

---

## 10. Referencia de Comandos CLI

| Comando | Argumentos | Descripción | Ejemplo |
|---------|-----------|-------------|---------|
| `cargar` | `<ruta>` | Carga diccionario desde archivo en v1 y v2 | `cargar data/diccionario.txt` |
| `buscar` | `<palabra>` | Busca palabra y muestra significado | `buscar cambá` |
| `agregar` | `<palabra> <def>` | Agrega palabra al diccionario | `agregar cambá Persona amiga` |
| `eliminar` | `<palabra>` | Elimina palabra del diccionario | `eliminar cambá` |
| `estadisticas` | — | Muestra métricas de v1 y v2 | `estadisticas` |
| `comparar` | `<palabra>` | Compara búsqueda en v1 vs v2 | `comparar cambá` |
| `modo` | `<listas\|avl>` | Cambia entre v1 y v2 | `modo avl` |
| `listar` | — | Lista todas las palabras ordenadas | `listar` |
| `buscarparcial` | `<substring>` | Búsqueda por substring | `buscarparcial camba` |
| `guardar` | `<ruta>` | Guarda diccionario a archivo | `guardar data/diccionario.txt` |
| `ayuda` | — | Muestra ayuda de comandos | `ayuda` |

**Nota:** Los comandos `agregar`, `buscar`, `eliminar`, `listar`, `buscarparcial` y `guardar` operan sobre el **modo activo** (v1 o v2), que se controla con el comando `modo` o desde el menú interactivo.

---

## 11. Decisiones de Diseño y Conclusiones

### Decisiones de Diseño

| Decisión | Opción Elegida | Motivación |
|----------|---------------|------------|
| **Árbol para v2** | AVL (auto-balanceado) en lugar de BST simple | Con datos ordenados alfabéticamente, un BST degenera a O(n); AVL garantiza O(log n) |
| **Interfaz de usuario** | Consola mejorada (CLI) + Raylib (GUI) | Dos opciones: rápida desde terminal o visual con ventanas |
| **Clase Lista separada** | No se usa. `TablaHashListas` maneja punteros `siguiente` directamente | Elimina una capa innecesaria de abstracción |
| **STL de C++** | No usar. C strings, memoria dinámica manual, qsort | Propósito académico: implementar estructuras desde cero |
| **Un solo struct para ambas versiones** | ParClaveValor contiene punteros para v1 y v2 | Simplicidad, evita duplicar estructuras |
| **Inserción al frente en listas** | Nuevo nodo como cabeza de la lista | O(1) en lugar de O(n) (inserción al final) |
| **Normalización UTF-8** | Funciones inline en el header | Portabilidad, no requiere librerías externas |
| **Comparación de claves** | `compararClaves()` en lugar de `strcmp`/`strcasecmp` | Soporte de acentos y case-insensitivity |
| **Hash por suma de caracteres** | Suma de valores normalizados módulo 28 | Simple, determinista, sin dependencias |
| **Carga simultánea** | `main.cpp` carga ambas estructuras al mismo tiempo | Permite comparación directa sin recargar |

### Conclusiones Académicas

1. **La tabla hash es una estructura eficiente** para diccionarios, con acceso O(1) promedio si la función hash distribuye bien las claves.

2. **El manejo de colisiones impacta directamente en el rendimiento** de búsqueda. Con 28 buckets y ~633 palabras, el promedio es de ~22.6 palabras por bucket. En este escenario, AVL proporciona una mejora de 2-4x sobre listas enlazadas.

3. **AVL sobre BST simple** es la elección correcta cuando los datos pueden llegar ordenados, ya que evita la degeneración a O(n).

4. **La normalización UTF-8** es esencial para aplicaciones en español, donde los acentos son parte del lenguaje cotidiano.

5. **La separación núcleo-presentación** permite probar, mantener y extender el programa con bajo acoplamiento.

---

*Proyecto académico — Estructuras de Datos y Algoritmos — Universidad Privada de Santa Cruz de la Sierra (UPSA)*

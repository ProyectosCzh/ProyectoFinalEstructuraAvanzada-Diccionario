# PLAN HABLACAMBA — Consigna y Checklist

## Consigna del Docente

> *"Explorando los diccionarios — Hash table. Desarrollar un algoritmo que permita implementar una tabla hash para representar un diccionario del 'habla popular de santa cruz' que permita resolver las siguientes actividades:*
>
> 1. *cargar desde un archivo las palabras y sus significados;*
> 2. *agregar una palabra y su significado al diccionario;*
> 3. *determinar si una palabra existe y mostrar su significado;*
> 4. *borrar una palabra del diccionario;*
> 5. *la tabla debe tener 28 posiciones y manejar las colisiones con lista enlazadas;*
> 6. *mejorar el rendimiento de la tabla utilizando árboles binarios de búsqueda."*

---

## Checklist de Cumplimiento

| # | Requisito | Estado | Implementado en |
|---|-----------|--------|-----------------|
| 1 | Cargar palabras y significados desde un archivo | Pendiente | `TablaHashListas::cargar()` / `TablaHashBST::cargar()` |
| 2 | Agregar una palabra y su significado | Pendiente | `TablaHashListas::insertar()` / `TablaHashBST::insertar()` |
| 3 | Determinar si una palabra existe y mostrar su significado | Pendiente | `TablaHashListas::buscar()` / `TablaHashBST::buscar()` |
| 4 | Borrar una palabra del diccionario | Pendiente | `TablaHashListas::eliminar()` / `TablaHashBST::eliminar()` |
| 5 | Tabla hash de 28 posiciones con colisiones resueltas con listas enlazadas (v1) | Pendiente | `include/tabla_hash_listas.hpp` + `src/tabla_hash_listas.cpp` |
| 6 | Mejorar rendimiento usando árboles binarios de búsqueda (v2) | Pendiente | `include/tabla_hash_bst.hpp` + `src/tabla_hash_bst.cpp` + `src/arbol_avl.cpp` |
| 7 | Comparar métricas de rendimiento entre v1 y v2 | Pendiente | `main.cpp` — opción "comparar" + "estadísticas" |

---

## Decisiones de Diseño (vs Consigna)

| Aspecto | Consigna dice | Nuestra implementación | Motivo |
|---------|---------------|----------------------|--------|
| Árbol para v2 | "árboles binarios de búsqueda" | **AVL** (auto-balanceado) | Con datos ordenados el BST degenera a O(n); AVL garantiza O(log n) |
| Interfaz de usuario | No especificada | **Consola mejorada** (con `--cli`) + **Raylib GUI** (por defecto) | Dos opciones: rápida desde terminal o visual con ventanas |
| Clase `Lista` separada | No especificada | **No se usa**. `TablaHashListas` maneja punteros `siguiente` directamente | Elimina una capa innecesaria de abstracción |
| Funcionalidad extra | No especificada | **Listado completo** + **Búsqueda parcial** por substring | Mejora la usabilidad sin alterar la estructura central |

---

## Trazabilidad: Archivos vs Requisitos

```
hablacamba/

├── include/
│   ├── par_clave_valor.hpp       ← Unidad de almacenamiento (clave + valor + punteros)
│   ├── arbol_avl.hpp             ← Requisito 6 (AVL para v2)
│   ├── tabla_hash_listas.hpp     ← Requisito 5 (28 buckets + listas enlazadas)
│   └── tabla_hash_bst.hpp        ← Requisito 6 (28 buckets + AVL)
│
├── src/
│   ├── arbol_avl.cpp             ← Requisito 6 (rotaciones, inserción, búsqueda, eliminación)
│   ├── tabla_hash_listas.cpp     ← Requisitos 1,2,3,4,5 (cargar, insertar, buscar, eliminar)
│   └── tabla_hash_bst.cpp        ← Requisitos 1,2,3,4,6 (delega a AVL)
│
├── scripts/
│   └── extraer_pdfs.py           ← Preparación: extrae palabras de PDFs → diccionario.txt
│
├── data/
│   └── diccionario.txt           ← Archivo fuente para requisito 1 (~1264 entradas)
│
├── main.cpp                      ← Requisitos 2,3,4,7 (menú + CLI + comparativa)
│
├── Makefile                      ← Compilación
├── CONSIGNADOCENTE.md             ← Este archivo (consigna + checklist)
└── PLANDETALLADO.md              ← Plan de implementación detallado
```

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
│   ├── arbol_avl.cpp
│   ├── tabla_hash_listas.cpp
│   └── tabla_hash_bst.cpp
├── scripts/
│   └── extraer_pdfs.py
├── data/
│   └── diccionario.txt
├── main.cpp
├── Makefile
├── CONSIGNADOCENTE.md
└── PLANDETALLADO.md
```

---

## Funcionalidad del Programa

```
hablacamba.exe                     → Modo Raylib GUI (gráfico)
hablacamba.exe --cli               → Modo consola interactiva (menú con colores)
hablacamba.exe <comando> [args]    → Modo comando directo (CLI)

Comandos CLI:
  cargar <ruta>       Cargar diccionario
  buscar <palabra>    Buscar y mostrar significado
  agregar <palabra> <def>   Agregar palabra
  eliminar <palabra>  Eliminar palabra
  estadisticas        Mostrar métricas v1 y v2
  comparar <palabra>  Comparar búsqueda v1 vs v2
  modo <listas|avl>   Cambiar modo activo
  listar              Listar todas las palabras
  buscarparcial <s>   Búsqueda por substring
  guardar <ruta>      Guardar diccionario
  ayuda               Mostrar ayuda
```

---

## Referencia

Para el plan de implementación detallado con código completo, algoritmos, manejo de errores y especificaciones técnicas, consultar **`PLANDETALLADO.md`**.

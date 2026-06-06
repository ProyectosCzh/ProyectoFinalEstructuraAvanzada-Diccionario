import fitz
import os

RUTA_PDFS = "../Habla popular scz"
RUTA_SALIDA = "../data/diccionario.txt"


def es_palabra(linea: str) -> bool:
    linea = linea.strip()
    if len(linea) < 2 or len(linea) > 30:
        return False
    tiene_letra = False
    for c in linea:
        if c.isalpha():
            tiene_letra = True
            if not c.isupper():
                return False
    return tiene_letra


def extraer_pdf(ruta: str) -> list[tuple[str, str]]:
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

    print(f"\nTotal: {len(todas)} entradas unicas escritas en {RUTA_SALIDA}")
    print(f"Duplicados filtrados: {total_duplicados}")


if __name__ == "__main__":
    main()

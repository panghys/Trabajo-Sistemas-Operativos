import csv
import sys
from pathlib import Path
import matplotlib

# Backend sin ventana gráfica para guardar directo a disco sin bloquear C++
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def generar_grafico(
    ruta_guardado: str,
    titulo: str,
    titulo_x: str,
    titulo_y: str,
    datos: list[tuple[float, float]],
    color: str = "#2563eb",
    tipo_grafico: str = "linea",
) -> None:
    if not datos:
        raise ValueError("La lista de datos (x, y) está vacía.")

    valores_x, valores_y = zip(*datos)

    fig, ax = plt.subplots(figsize=(9, 5))
    tipo = tipo_grafico.strip().lower()

    if tipo in ("linea", "lineas"):
        ax.plot(
            valores_x,
            valores_y,
            color=color,
            marker="o",
            linewidth=2,
            markersize=6,
        )
        ax.set_xticks(valores_x)
    elif tipo in ("barra", "barras"):
        posiciones = range(len(valores_x))
        ax.bar(posiciones, valores_y, color=color, width=0.55)
        ax.set_xticks(posiciones)
        ax.set_xticklabels([str(x) for x in valores_x])
    else:
        plt.close(fig)
        raise ValueError(f"Tipo de gráfico no soportado: '{tipo_grafico}'.")

    ax.set_title(titulo, fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel(titulo_x, fontsize=11, fontweight="bold")
    ax.set_ylabel(titulo_y, fontsize=11, fontweight="bold")
    ax.grid(True, linestyle="--", alpha=0.5)

    salida = Path(ruta_guardado)
    salida.parent.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(salida, dpi=150)
    plt.close(fig)


def leer_pares_csv(ruta_csv: str) -> list[tuple[float, float]]:
    pares: list[tuple[float, float]] = []
    with open(ruta_csv, mode="r", encoding="utf-8") as f:
        lector = csv.reader(f)
        next(lector, None)  # Saltar encabezado
        for fila in lector:
            if len(fila) >= 2:
                try:
                    x_val: float = int(fila[0])
                except ValueError:
                    x_val = float(fila[0])
                y_val = float(fila[1])
                pares.append((x_val, y_val))
    return pares


if __name__ == "__main__":
    # Orden esperado (8 elementos con sys.argv[0]):
    # <ruta_salida> <titulo> <titulo_x> <titulo_y> <ruta_csv> <color> <tipo>
    if len(sys.argv) != 8:
        print(f"Error de argumentos: se esperaban 8 y llegaron {len(sys.argv)}: {sys.argv}", file=sys.stderr)
        sys.exit(1)

    try:
        pares_datos = leer_pares_csv(sys.argv[5])
        generar_grafico(
            ruta_guardado=sys.argv[1],
            titulo=sys.argv[2],
            titulo_x=sys.argv[3],
            titulo_y=sys.argv[4],
            datos=pares_datos,
            color=sys.argv[6],
            tipo_grafico=sys.argv[7],
        )
    except Exception as e:
        print(f"Error en crearGrafico.py: {e}", file=sys.stderr)
        sys.exit(1)

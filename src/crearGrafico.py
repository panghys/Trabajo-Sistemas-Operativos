import csv
import sys
from pathlib import Path
import matplotlib


matplotlib.use("Agg")
import matplotlib.pyplot as plt


COLUMNAS_LOG = ["id", "hora_inicio", "hora_termino", "threads", "libros", "tiempo_ms"]


def generar_grafico(
    ruta_guardado: str,
    titulo: str,
    titulo_x: str,
    titulo_y: str,
    datos: list[tuple[float, float]],
    color: str = "#2563eb",
    tipo_grafico: str = "linea",
    decimales: int = 0,
    referencia: list[tuple[float, float]] | None = None,
    nombre_referencia: str = "",
) -> None:
    if not datos:
        raise ValueError("La lista de datos (x, y) está vacía.")

    valores_x, valores_y = zip(*datos)

    fig, ax = plt.subplots(figsize=(9, 5))
    tipo = tipo_grafico.strip().lower()

    if tipo in ("linea", "lineas"):
        posiciones = list(range(len(valores_x)))
        ax.plot(
            posiciones,
            valores_y,
            color=color,
            marker="o",
            linewidth=2,
            markersize=6,
            label="Medido",
        )
        if referencia:
            ax.plot(
                posiciones,
                [y for _, y in referencia],
                color="#9ca3af",
                linestyle="--",
                linewidth=1.5,
                label=nombre_referencia,
            )
            ax.legend()
        ax.set_xticks(posiciones)
        ax.set_xticklabels([str(x) for x in valores_x])
        for x, y in zip(posiciones, valores_y):
            ax.annotate(
                f"{y:.{decimales}f}",
                (x, y),
                textcoords="offset points",
                xytext=(0, 8),
                ha="center",
                fontsize=9,
            )
    elif tipo in ("barra", "barras"):
        posiciones = list(range(len(valores_x)))
        barras = ax.bar(posiciones, valores_y, color=color, width=0.55)
        ax.set_xticks(posiciones)
        ax.set_xticklabels([str(x) for x in valores_x])
        ax.bar_label(barras, labels=[f"{y:.{decimales}f}" for y in valores_y], padding=3, fontsize=9)
    else:
        plt.close(fig)
        raise ValueError(f"Tipo de gráfico no soportado: '{tipo_grafico}'.")

    ax.set_title(titulo, fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel(titulo_x, fontsize=11, fontweight="bold")
    ax.set_ylabel(titulo_y, fontsize=11, fontweight="bold")
    ax.grid(True, linestyle="--", alpha=0.5)
    tope = max(valores_y)
    if referencia:
        tope = max(tope, max(y for _, y in referencia))
    ax.set_ylim(bottom=0, top=tope * 1.15 if tope > 0 else 1)

    salida = Path(ruta_guardado)
    salida.parent.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(salida, dpi=150)
    plt.close(fig)


def leer_log_rendimiento(ruta_log: str, id_inicio: int, id_fin: int) -> list[dict]:
    registros: list[dict] = []
    with open(ruta_log, mode="r", encoding="utf-8") as f:
        lector = csv.DictReader(f)
        if lector.fieldnames is None or any(c not in lector.fieldnames for c in COLUMNAS_LOG):
            raise ValueError(f"El log '{ruta_log}' no tiene las columnas {COLUMNAS_LOG}.")
        for fila in lector:
            try:
                id_ejecucion = int(fila["id"])
                if id_ejecucion < id_inicio or id_ejecucion > id_fin:
                    continue
                registros.append(
                    {
                        "id": id_ejecucion,
                        "threads": int(fila["threads"]),
                        "libros": int(fila["libros"]),
                        "tiempo_ms": float(fila["tiempo_ms"]),
                    }
                )
            except (TypeError, ValueError):
                continue
    if not registros:
        raise ValueError(f"No hay ejecuciones con ID entre {id_inicio} y {id_fin} en '{ruta_log}'.")
    registros.sort(key=lambda r: r["threads"])
    return registros


def calcular_indicadores(registros: list[dict]) -> list[dict]:
    base = next((r for r in registros if r["threads"] == 1), registros[0])
    tiempo_base_s = base["tiempo_ms"] / 1000.0
    indicadores: list[dict] = []
    for r in registros:
        tiempo_s = r["tiempo_ms"] / 1000.0
        indicadores.append(
            {
                "threads": r["threads"],
                "libros": r["libros"],
                "tiempo_s": tiempo_s,
                "productividad": r["libros"] / tiempo_s if tiempo_s > 0 else 0.0,
                "speedup": tiempo_base_s / tiempo_s if tiempo_s > 0 else 0.0,
            }
        )
    return indicadores


def generar_graficos_rendimiento(indicadores: list[dict], carpeta: str) -> list[Path]:
    destino = Path(carpeta)
    destino.mkdir(parents=True, exist_ok=True)
    libros = indicadores[0]["libros"]

    ruta_tiempo = destino / "grafico_Tiempo_vs_Thread.png"
    generar_grafico(
        str(ruta_tiempo),
        f"Tiempo total de indexación vs threads ({libros} libros)",
        "Cantidad de threads (N_THREADS)",
        "Tiempo total (s)",
        [(i["threads"], i["tiempo_s"]) for i in indicadores],
        color="#2563eb",
        tipo_grafico="linea",
        decimales=3,
    )

    ruta_speedup = destino / "grafico_Speedup_vs_Thread.png"
    generar_grafico(
        str(ruta_speedup),
        "Speedup (T1 / Tp) vs threads",
        "Cantidad de threads (N_THREADS)",
        "Speedup (veces)",
        [(i["threads"], i["speedup"]) for i in indicadores],
        color="#16a34a",
        tipo_grafico="linea",
        decimales=2,
        referencia=[(i["threads"], float(i["threads"])) for i in indicadores],
        nombre_referencia="Speedup ideal",
    )

    ruta_productividad = destino / "grafico_Productividad_vs_Thread.png"
    generar_grafico(
        str(ruta_productividad),
        "Productividad (libros / tiempo) vs threads",
        "Cantidad de threads (N_THREADS)",
        "Productividad (libros/s)",
        [(i["threads"], i["productividad"]) for i in indicadores],
        color="#ea580c",
        tipo_grafico="barras",
        decimales=1,
    )
    return [ruta_tiempo, ruta_speedup, ruta_productividad]


def imprimir_resumen(indicadores: list[dict]) -> None:
    print(f"{'Threads':>8} {'Tiempo (s)':>12} {'Speedup':>9} {'Libros/s':>10}")
    for i in indicadores:
        print(f"{i['threads']:>8} {i['tiempo_s']:>12.3f} {i['speedup']:>9.2f} {i['productividad']:>10.1f}")


if __name__ == "__main__":
    if len(sys.argv) != 5:
        print(f"Error de argumentos: se esperaban 5 y llegaron {len(sys.argv)}: {sys.argv}", file=sys.stderr)
        sys.exit(1)

    try:
        registros_log = leer_log_rendimiento(sys.argv[1], int(sys.argv[3]), int(sys.argv[4]))
        indicadores_log = calcular_indicadores(registros_log)
        imprimir_resumen(indicadores_log)
        generar_graficos_rendimiento(indicadores_log, sys.argv[2])
    except Exception as e:
        print(f"Error en crearGrafico.py: {e}", file=sys.stderr)
        sys.exit(1)

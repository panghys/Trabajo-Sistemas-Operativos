import json
import sys
from matplotlib.ticker import FuncFormatter, MaxNLocator
from pathlib import Path
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


ORIGEN_MOTOR = "MOTOR_BUSQUEDA"
ORIGEN_CACHE = "CACHE"
COLORES = {ORIGEN_MOTOR: "#dc2626", ORIGEN_CACHE: "#2563eb"}
CAMPOS_OBLIGATORIOS = ("query", "origen_respuesta", "tiempo_cache_ms", "tiempo_motor_ms", "tiempo_total_ms")


def normalizar_consulta(consulta: str) -> str:
    return " ".join(consulta.lower().split())


def leer_log_buscador(ruta_log: str) -> tuple[list[dict], int]:
    registros: list[dict] = []
    invalidas = 0
    with open(ruta_log, mode="r", encoding="utf-8") as f:
        for linea in f:
            linea = linea.strip()
            if not linea:
                continue
            try:
                dato = json.loads(linea)
            except json.JSONDecodeError:
                invalidas += 1
                continue
            if any(campo not in dato for campo in CAMPOS_OBLIGATORIOS):
                invalidas += 1
                continue
            if dato["origen_respuesta"] not in (ORIGEN_MOTOR, ORIGEN_CACHE):
                invalidas += 1
                continue
            registros.append(dato)
    return registros, invalidas


def promedio(valores: list[float]) -> float:
    return sum(valores) / len(valores) if valores else 0.0


def agrupar_por_consulta(registros: list[dict]) -> dict[str, dict[str, list[float]]]:
    grupos: dict[str, dict[str, list[float]]] = {}
    for r in registros:
        clave = normalizar_consulta(r["query"])
        grupo = grupos.setdefault(clave, {ORIGEN_MOTOR: [], ORIGEN_CACHE: []})
        grupo[r["origen_respuesta"]].append(float(r["tiempo_total_ms"]))
    return grupos


def grafico_comparacion(grupos: dict[str, dict[str, list[float]]], ruta: Path) -> bool:
    consultas = [c for c, g in grupos.items() if g[ORIGEN_MOTOR] and g[ORIGEN_CACHE]]
    if not consultas:
        return False

    promedios_motor = [promedio(grupos[c][ORIGEN_MOTOR]) for c in consultas]
    promedios_cache = [promedio(grupos[c][ORIGEN_CACHE]) for c in consultas]
    posiciones = list(range(len(consultas)))
    ancho = 0.38

    fig, ax = plt.subplots(figsize=(max(9, len(consultas) * 1.4), 5.5))
    barras_motor = ax.bar(
        [p - ancho / 2 for p in posiciones], promedios_motor, ancho,
        color=COLORES[ORIGEN_MOTOR], label="MISS (respuesta del motor)",
    )
    barras_cache = ax.bar(
        [p + ancho / 2 for p in posiciones], promedios_cache, ancho,
        color=COLORES[ORIGEN_CACHE], label="HIT (respuesta de la caché)",
    )
    ax.bar_label(barras_motor, labels=[f"{v:.3f}" for v in promedios_motor], padding=3, fontsize=8)
    ax.bar_label(barras_cache, labels=[f"{v:.3f}" for v in promedios_cache], padding=3, fontsize=8)
    ax.set_xticks(posiciones)
    ax.set_xticklabels(consultas, rotation=25, ha="right")
    ax.set_title("Tiempo total promedio por consulta: MISS vs HIT", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("Consulta", fontsize=11, fontweight="bold")
    ax.set_ylabel("Tiempo total (ms)", fontsize=11, fontweight="bold")
    ax.set_ylim(0, max(promedios_motor + promedios_cache) * 1.2)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.legend()
    fig.tight_layout()
    fig.savefig(ruta, dpi=150)
    plt.close(fig)
    return True


def grafico_secuencia(registros: list[dict], ruta: Path) -> None:
    fig, ax = plt.subplots(figsize=(max(9, len(registros) * 0.35), 5.5))
    posiciones = list(range(1, len(registros) + 1))
    tiempos = [float(r["tiempo_total_ms"]) for r in registros]
    colores = [COLORES[r["origen_respuesta"]] for r in registros]

    ax.plot(posiciones, tiempos, color="#9ca3af", linewidth=1, zorder=1)
    ax.scatter(posiciones, tiempos, c=colores, s=40, zorder=2)
    for origen, etiqueta in ((ORIGEN_MOTOR, "MISS (motor)"), (ORIGEN_CACHE, "HIT (caché)")):
        ax.scatter([], [], c=COLORES[origen], s=40, label=etiqueta)

    ax.set_yscale("log")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    formato = FuncFormatter(lambda v, _: f"{v:g}")
    ax.yaxis.set_major_formatter(formato)
    ax.yaxis.set_minor_formatter(formato)
    ax.set_title("Tiempo total de cada consulta en orden de ejecución", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("N° de consulta", fontsize=11, fontweight="bold")
    ax.set_ylabel("Tiempo total (ms, escala logarítmica)", fontsize=11, fontweight="bold")
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.legend(loc="upper left")
    fig.tight_layout()
    fig.savefig(ruta, dpi=150)
    plt.close(fig)


def grafico_promedios(registros: list[dict], ruta: Path) -> None:
    componentes = ("tiempo_cache_ms", "tiempo_motor_ms", "tiempo_total_ms")
    nombres = ("Caché", "Motor", "Total")
    posiciones = list(range(len(componentes)))
    ancho = 0.38

    valores = {
        origen: [promedio([float(r[c]) for r in registros if r["origen_respuesta"] == origen]) for c in componentes]
        for origen in (ORIGEN_MOTOR, ORIGEN_CACHE)
    }

    fig, ax = plt.subplots(figsize=(9, 5.5))
    barras_motor = ax.bar(
        [p - ancho / 2 for p in posiciones], valores[ORIGEN_MOTOR], ancho,
        color=COLORES[ORIGEN_MOTOR], label="Consultas MISS",
    )
    barras_cache = ax.bar(
        [p + ancho / 2 for p in posiciones], valores[ORIGEN_CACHE], ancho,
        color=COLORES[ORIGEN_CACHE], label="Consultas HIT",
    )
    ax.bar_label(barras_motor, labels=[f"{v:.4f}" for v in valores[ORIGEN_MOTOR]], padding=3, fontsize=8)
    ax.bar_label(barras_cache, labels=[f"{v:.4f}" for v in valores[ORIGEN_CACHE]], padding=3, fontsize=8)
    ax.set_xticks(posiciones)
    ax.set_xticklabels(nombres)
    ax.set_title("Tiempos promedio por componente según origen", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("Componente del tiempo", fontsize=11, fontweight="bold")
    ax.set_ylabel("Tiempo promedio (ms)", fontsize=11, fontweight="bold")
    maximo = max(valores[ORIGEN_MOTOR] + valores[ORIGEN_CACHE])
    ax.set_ylim(0, maximo * 1.2 if maximo > 0 else 1)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.legend()
    fig.tight_layout()
    fig.savefig(ruta, dpi=150)
    plt.close(fig)


def imprimir_resumen(registros: list[dict], invalidas: int, generados: list[Path]) -> None:
    hits = [r for r in registros if r["origen_respuesta"] == ORIGEN_CACHE]
    misses = [r for r in registros if r["origen_respuesta"] == ORIGEN_MOTOR]
    total = len(registros)
    print("\n--- ANALISIS DE RENDIMIENTO DE LA CACHE ---")
    print(f"Consultas registradas: {total}")
    if invalidas:
        print(f"Lineas descartadas por formato invalido: {invalidas}")
    print(f"CACHE HIT:  {len(hits)} ({100.0 * len(hits) / total:.1f}%)")
    print(f"CACHE MISS: {len(misses)} ({100.0 * len(misses) / total:.1f}%)")
    print(f"Tiempo total promedio MISS: {promedio([float(r['tiempo_total_ms']) for r in misses]):.4f} ms")
    print(f"Tiempo total promedio HIT:  {promedio([float(r['tiempo_total_ms']) for r in hits]):.4f} ms")
    print("Graficos generados:")
    for ruta in generados:
        print(f" - {ruta.resolve()}")


def main() -> int:
    if len(sys.argv) != 3:
        print(f"Uso: python3 {sys.argv[0]} <log_buscador.jsonl> <carpeta_graficos>", file=sys.stderr)
        return 1

    ruta_log = Path(sys.argv[1])
    carpeta = Path(sys.argv[2])

    if not ruta_log.is_file():
        print(f"Error: No existe el log del buscador '{ruta_log}'.", file=sys.stderr)
        return 1

    registros, invalidas = leer_log_buscador(str(ruta_log))
    if not registros:
        print(f"Error: El log '{ruta_log}' no contiene consultas validas.", file=sys.stderr)
        return 1

    carpeta.mkdir(parents=True, exist_ok=True)
    generados: list[Path] = []

    ruta_comparacion = carpeta / "01_cache_hit_vs_miss.png"
    if grafico_comparacion(agrupar_por_consulta(registros), ruta_comparacion):
        generados.append(ruta_comparacion)
    else:
        print("Aviso: Ninguna consulta tiene respuestas desde MOTOR y CACHE; repita consultas para comparar.")

    ruta_secuencia = carpeta / "02_tiempos_por_consulta.png"
    grafico_secuencia(registros, ruta_secuencia)
    generados.append(ruta_secuencia)

    ruta_promedios = carpeta / "03_tiempos_promedio_componentes.png"
    grafico_promedios(registros, ruta_promedios)
    generados.append(ruta_promedios)

    imprimir_resumen(registros, invalidas, generados)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as e:
        print(f"Error en grafico_cache.py: {e}", file=sys.stderr)
        sys.exit(1)

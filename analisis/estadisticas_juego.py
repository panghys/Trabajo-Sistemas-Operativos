import sys
from collections import Counter, defaultdict
from datetime import datetime
from pathlib import Path
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


FORMATOS_FECHA = ("%Y-%m-%d %H:%M:%S.%f", "%Y-%m-%d %H:%M:%S")
ACCIONES_TURNO = ("INICIA_TURNO", "CAMBIA_TURNO")
COLORES_EQUIPOS = {
    "EquipoA": "#2563eb",
    "EquipoB": "#dc2626",
    "EquipoC": "#16a34a",
    "EquipoD": "#ca8a04",
}


def interpretar_fecha(texto: str) -> datetime | None:
    for formato in FORMATOS_FECHA:
        try:
            return datetime.strptime(texto.strip(), formato)
        except ValueError:
            continue
    return None


def normalizar_equipo(texto: str) -> str:
    equipo = texto.replace(" ", "").strip()
    return equipo if equipo.startswith("Equipo") else "-"


def leer_log_juego(ruta_log: str) -> tuple[list[dict], int]:
    eventos: list[dict] = []
    descartadas = 0
    sesion_antigua = 0
    with open(ruta_log, mode="r", encoding="utf-8") as f:
        for linea in f:
            linea = linea.rstrip("\n").rstrip("\r")
            if not linea.strip():
                continue
            campos = linea.split(";")
            if campos[0].isdigit():
                if len(campos) < 5:
                    descartadas += 1
                    continue
                id_partida = int(campos[0])
                campos = campos[1:]
            else:
                if len(campos) < 4:
                    descartadas += 1
                    continue
                if campos[3] == "INICIA_SERVIDOR":
                    sesion_antigua += 1
                id_partida = sesion_antigua
            fecha = interpretar_fecha(campos[0])
            if fecha is None or id_partida <= 0:
                descartadas += 1
                continue
            eventos.append(
                {
                    "id_partida": id_partida,
                    "fecha": fecha,
                    "jugador": campos[1].strip(),
                    "equipo": normalizar_equipo(campos[2]),
                    "accion": campos[3].strip(),
                    "detalle": ";".join(campos[4:]).strip(),
                }
            )
    return eventos, descartadas


def construir_partidas(eventos: list[dict]) -> dict[int, dict]:
    partidas: dict[int, dict] = {}
    for e in eventos:
        p = partidas.setdefault(
            e["id_partida"],
            {
                "id": e["id_partida"],
                "inicio": None,
                "fin": None,
                "ganador": None,
                "dado": None,
                "jugadores": defaultdict(set),
                "eventos": [],
            },
        )
        p["eventos"].append(e)
        accion = e["accion"]
        if accion == "INICIA_SERVIDOR":
            for parte in e["detalle"].split():
                if parte.startswith("dado="):
                    try:
                        p["dado"] = int(parte.split("=", 1)[1])
                    except ValueError:
                        pass
        elif accion == "UNE_EQUIPO" and e["equipo"] != "-":
            p["jugadores"][e["equipo"]].add(e["jugador"])
        elif accion == "DESCONECTA" and p["inicio"] is None and e["equipo"] != "-":
            p["jugadores"][e["equipo"]].discard(e["jugador"])
            if not p["jugadores"][e["equipo"]]:
                del p["jugadores"][e["equipo"]]
        elif accion == "INICIA_PARTIDA" and p["inicio"] is None:
            p["inicio"] = e["fecha"]
        elif accion == "TERMINA_PARTIDA" and p["fin"] is None:
            p["fin"] = e["fecha"]
        elif accion == "GANA" and e["equipo"] != "-":
            p["ganador"] = e["equipo"]
    return {i: p for i, p in sorted(partidas.items()) if p["inicio"] is not None}


def guardar_figura(fig, ruta: Path) -> None:
    fig.tight_layout()
    fig.savefig(ruta, dpi=150)
    plt.close(fig)


def estadistica_jugadores_por_equipo(partidas: dict[int, dict], ruta: Path) -> str | None:
    equipos = sorted({eq for p in partidas.values() for eq in p["jugadores"]})
    if not equipos:
        return "no hay eventos UNE_EQUIPO para contar jugadores por equipo"

    ids = list(partidas.keys())
    ancho = 0.8 / len(equipos)
    fig, ax = plt.subplots(figsize=(max(9, len(ids) * 0.9), 5.5))
    for k, equipo in enumerate(equipos):
        valores = [len(partidas[i]["jugadores"].get(equipo, set())) for i in ids]
        posiciones = [x - 0.4 + ancho * (k + 0.5) for x in range(len(ids))]
        barras = ax.bar(posiciones, valores, ancho, label=equipo, color=COLORES_EQUIPOS.get(equipo))
        ax.bar_label(barras, labels=[str(v) if v else "" for v in valores], padding=2, fontsize=8)
    ax.set_xticks(range(len(ids)))
    ax.set_xticklabels([str(i) for i in ids])
    ax.set_title("Jugadores únicos por equipo en cada partida", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("ID de partida", fontsize=11, fontweight="bold")
    ax.set_ylabel("Cantidad de jugadores", fontsize=11, fontweight="bold")
    ax.yaxis.get_major_locator().set_params(integer=True)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    maximo = max(len(s) for p in partidas.values() for s in p["jugadores"].values())
    ax.set_ylim(0, maximo*1.35)
    ax.legend(title="Equipo", ncol=len(equipos), loc="upper right")
    guardar_figura(fig, ruta)
    return None


def estadistica_partidas_ganadas(partidas: dict[int, dict], ruta: Path) -> str | None:
    victorias = Counter(p["ganador"] for p in partidas.values() if p["ganador"])
    sin_ganador = sum(1 for p in partidas.values() if p["fin"] is not None and not p["ganador"])
    if not victorias:
        return "ninguna partida registra un evento GANA"

    etiquetas = sorted(victorias)
    valores = [victorias[e] for e in etiquetas]
    colores = [COLORES_EQUIPOS.get(e, "#6b7280") for e in etiquetas]
    if sin_ganador:
        etiquetas.append("Sin ganador")
        valores.append(sin_ganador)
        colores.append("#9ca3af")
    total = sum(valores)

    fig, ax = plt.subplots(figsize=(8, 6))
    ax.pie(
        valores,
        labels=etiquetas,
        colors=colores,
        autopct=lambda pct: f"{pct:.1f}%\n({round(pct * total / 100)})",
        startangle=90,
        wedgeprops={"edgecolor": "white"},
    )
    ax.set_title(f"Partidas ganadas por equipo (total: {total} partidas)", fontsize=13, fontweight="bold", pad=12)
    ax.axis("equal")
    guardar_figura(fig, ruta)
    return None


def estadistica_duracion_partidas(partidas: dict[int, dict], ruta: Path) -> str | None:
    datos = [
        (i, (p["fin"] - p["inicio"]).total_seconds())
        for i, p in partidas.items()
        if p["fin"] is not None and p["fin"] >= p["inicio"]
    ]
    if not datos:
        return "no hay partidas con INICIA_PARTIDA y TERMINA_PARTIDA para medir su duración"

    ids = [str(i) for i, _ in datos]
    duraciones = [d for _, d in datos]
    promedio = sum(duraciones) / len(duraciones)

    fig, ax = plt.subplots(figsize=(max(9, len(ids) * 0.8), 5.5))
    posiciones = list(range(len(ids)))
    ax.plot(posiciones, duraciones, color="#7c3aed", marker="o", linewidth=2, label="Duración")
    ax.axhline(promedio, color="#9ca3af", linestyle="--", label=f"Promedio ({promedio:.1f} s)")
    for x, y in zip(posiciones, duraciones):
        ax.annotate(f"{y:.1f}", (x, y), textcoords="offset points", xytext=(0, 8), ha="center", fontsize=8)
    ax.set_xticks(posiciones)
    ax.set_xticklabels(ids)
    ax.set_title("Duración de cada partida", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("ID de partida", fontsize=11, fontweight="bold")
    ax.set_ylabel("Duración (s)", fontsize=11, fontweight="bold")
    ax.set_ylim(0, max(duraciones) * 1.2 if max(duraciones) > 0 else 1)
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.legend()
    guardar_figura(fig, ruta)
    return None


def estadistica_resultados_dado(partidas: dict[int, dict], ruta: Path) -> str | None:
    frecuencias: Counter = Counter()
    caras = 0
    for p in partidas.values():
        caras = max(caras, p["dado"] or 0)
        for e in p["eventos"]:
            if e["accion"] == "LANZA_DADO" and e["detalle"].isdigit():
                frecuencias[int(e["detalle"])] += 1
    if not frecuencias:
        return "no hay eventos LANZA_DADO con valor numérico"

    caras = max(caras, max(frecuencias))
    valores_cara = list(range(1, caras + 1))
    conteos = [frecuencias.get(v, 0) for v in valores_cara]
    total = sum(conteos)

    fig, ax = plt.subplots(figsize=(max(8, caras * 0.9), 5.5))
    barras = ax.bar(valores_cara, conteos, color="#0891b2", width=0.6, label="Frecuencia observada")
    ax.bar_label(barras, labels=[f"{c}\n({100 * c / total:.1f}%)" for c in conteos], padding=2, fontsize=8)
    ax.axhline(total / caras, color="#dc2626", linestyle="--", label=f"Esperado si el dado es uniforme ({total / caras:.1f})")
    ax.set_xticks(valores_cara)
    ax.set_title(f"Resultados de los lanzamientos de dado ({total} lanzamientos)", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("Valor obtenido en el dado", fontsize=11, fontweight="bold")
    ax.set_ylabel("Cantidad de lanzamientos", fontsize=11, fontweight="bold")
    ax.set_ylim(0, max(conteos) * 1.3)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.legend(loc="upper right")
    guardar_figura(fig, ruta)
    return None


def calcular_tiempos_respuesta(partidas: dict[int, dict]) -> dict[str, list[float]]:
    tiempos: dict[str, list[float]] = defaultdict(list)
    for p in partidas.values():
        turno_actual: tuple[str, datetime] | None = None
        for e in p["eventos"]:
            if e["accion"] in ACCIONES_TURNO:
                turno_actual = (e["jugador"], e["fecha"])
            elif e["accion"] == "LANZA_DADO" and turno_actual and turno_actual[0] == e["jugador"]:
                diferencia = (e["fecha"] - turno_actual[1]).total_seconds()
                if diferencia >= 0:
                    tiempos[e["jugador"]].append(diferencia)
                turno_actual = None
            elif e["accion"] in ("TERMINA_PARTIDA", "DESCONECTA") and turno_actual and (
                e["accion"] == "TERMINA_PARTIDA" or turno_actual[0] == e["jugador"]
            ):
                turno_actual = None
    return tiempos


def estadistica_tiempo_respuesta(partidas: dict[int, dict], ruta: Path, maximo_jugadores: int = 20) -> str | None:
    tiempos = calcular_tiempos_respuesta(partidas)
    if not tiempos:
        return "no hay pares turno/LANZA_DADO para calcular tiempos de respuesta"

    jugadores = sorted(tiempos, key=lambda j: len(tiempos[j]), reverse=True)[:maximo_jugadores]
    jugadores.sort()
    datos = [tiempos[j] for j in jugadores]

    fig, ax = plt.subplots(figsize=(max(9, len(jugadores) * 0.7), 6))
    ax.boxplot(datos, showmeans=True, patch_artist=True, boxprops={"facecolor": "#bfdbfe"}, medianprops={"color": "#1d4ed8"})
    ax.set_xticks(range(1, len(jugadores) + 1))
    ax.set_xticklabels([f"{j}\n(n={len(tiempos[j])})" for j in jugadores], rotation=45, ha="right", fontsize=8)
    titulo = "Tiempo de respuesta por jugador (inicio de turno → lanzamiento)"
    if len(tiempos) > maximo_jugadores:
        titulo += f"\nMostrando los {maximo_jugadores} jugadores con más turnos (de {len(tiempos)} en total)"
    ax.set_title(titulo, fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("Jugador (cantidad de turnos medidos)", fontsize=11, fontweight="bold")
    
    ax.set_yscale("log")
    ax.set_ylabel("Tiempo de respuesta (s, escala logarítmica)", fontsize=11, fontweight="bold")
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.plot([], [], marker="^", color="green", linestyle="", label="Promedio")
    ax.plot([], [], color="#1d4ed8", label="Mediana")
    ax.legend(loc="upper right")
    guardar_figura(fig, ruta)
    return None


def estadistica_acciones_por_jugador(partidas: dict[int, dict], ruta: Path, maximo_jugadores: int = 20) -> str | None:
    acciones = ("LANZA_DADO", "CHAT", "ACCION_RECHAZADA", "DESCONECTA")
    conteo: dict[str, Counter] = defaultdict(Counter)
    for p in partidas.values():
        for e in p["eventos"]:
            if e["accion"] in acciones and e["jugador"] not in ("SERVIDOR", "-"):
                conteo[e["jugador"]][e["accion"]] += 1
    if not conteo:
        return "no hay acciones de jugadores registradas"

    jugadores = sorted(conteo, key=lambda j: sum(conteo[j].values()), reverse=True)[:maximo_jugadores]
    jugadores.sort()
    colores = ("#2563eb", "#16a34a", "#dc2626", "#9ca3af")

    fig, ax = plt.subplots(figsize=(max(9, len(jugadores) * 0.7), 6))
    base = [0] * len(jugadores)
    for accion, color in zip(acciones, colores):
        valores = [conteo[j][accion] for j in jugadores]
        ax.bar(range(len(jugadores)), valores, bottom=base, color=color, label=accion, width=0.6)
        base = [b + v for b, v in zip(base, valores)]
    for x, total in enumerate(base):
        ax.annotate(str(total), (x, total), textcoords="offset points", xytext=(0, 3), ha="center", fontsize=8)
    ax.set_xticks(range(len(jugadores)))
    ax.set_xticklabels(jugadores, rotation=45, ha="right", fontsize=8)
    ax.set_title("Acciones registradas por jugador", fontsize=13, fontweight="bold", pad=12)
    ax.set_xlabel("Jugador", fontsize=11, fontweight="bold")
    ax.set_ylabel("Cantidad de acciones", fontsize=11, fontweight="bold")
    ax.set_ylim(0, max(base) * 1.15)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.legend(title="Acción")
    guardar_figura(fig, ruta)
    return None


ESTADISTICAS = (
    ("Jugadores por equipo y partida", "01_jugadores_por_equipo.png", estadistica_jugadores_por_equipo),
    ("Partidas ganadas por equipo", "02_partidas_ganadas.png", estadistica_partidas_ganadas),
    ("Duración de partidas", "03_duracion_partidas.png", estadistica_duracion_partidas),
    ("Resultados del dado", "04_resultados_dado.png", estadistica_resultados_dado),
    ("Tiempo de respuesta de jugadores", "05_tiempo_respuesta.png", estadistica_tiempo_respuesta),
    ("Acciones por jugador", "06_acciones_por_jugador.png", estadistica_acciones_por_jugador),
)


def main() -> int:
    if len(sys.argv) != 3:
        print(f"Uso: python3 {sys.argv[0]} <log_juego> <carpeta_graficos>", file=sys.stderr)
        return 1

    ruta_log = Path(sys.argv[1])
    carpeta = Path(sys.argv[2])

    if not ruta_log.is_file():
        print(f"Error: No existe el log del juego '{ruta_log}'.", file=sys.stderr)
        return 1

    eventos, descartadas = leer_log_juego(str(ruta_log))
    if not eventos:
        print(f"Error: El log '{ruta_log}' no contiene eventos validos.", file=sys.stderr)
        return 1

    partidas = construir_partidas(eventos)
    if not partidas:
        print("Error: El log no contiene partidas iniciadas (evento INICIA_PARTIDA).", file=sys.stderr)
        return 1

    carpeta.mkdir(parents=True, exist_ok=True)
    generados: list[tuple[str, Path]] = []
    faltantes: list[tuple[str, str]] = []
    for nombre, archivo, funcion in ESTADISTICAS:
        ruta = carpeta / archivo
        problema = funcion(partidas, ruta)
        if problema:
            faltantes.append((nombre, problema))
        else:
            generados.append((nombre, ruta))

    jugadores = {j for p in partidas.values() for miembros in p["jugadores"].values() for j in miembros}
    equipos = {eq for p in partidas.values() for eq in p["jugadores"]}
    finalizadas = sum(1 for p in partidas.values() if p["fin"] is not None)
    eventos_partidas = sum(len(p["eventos"]) for p in partidas.values())

    print("\n==========================================")
    print("     ESTADISTICAS DEL JUEGO MULTIPLAYER    ")
    print("==========================================")
    print(f"Archivo procesado:     {ruta_log.resolve()}")
    print(f"Eventos leidos:        {len(eventos)} ({eventos_partidas} pertenecen a partidas iniciadas)")
    if descartadas:
        print(f"Lineas descartadas:    {descartadas} (formato invalido)")
    print(f"Partidas iniciadas:    {len(partidas)} (finalizadas: {finalizadas})")
    print(f"Jugadores distintos:   {len(jugadores)}")
    print(f"Equipos:               {len(equipos)} ({', '.join(sorted(equipos))})")
    print(f"Estadisticas generadas: {len(generados)}/{len(ESTADISTICAS)}")
    for nombre, ruta in generados:
        print(f" - {nombre}: {ruta.name}")
    if faltantes:
        print("Datos insuficientes:")
        for nombre, problema in faltantes:
            print(f" - {nombre}: {problema}")
    if finalizadas < 10:
        print(f"Aviso: Se recomiendan al menos 10 partidas finalizadas (hay {finalizadas}).")
    print(f"Ubicacion de resultados: {carpeta.resolve()}")
    print("==========================================")
    return 0 if generados else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as e:
        print(f"Error en estadisticas_juego.py: {e}", file=sys.stderr)
        sys.exit(1)

"""Mide el nivel del modelo contra jugadores más simples.

Cada reparto se juega dos veces intercambiando las parejas, para que la
suerte de las fichas no favorezca a nadie:

    python torneo.py --repartos 100 --jugadores 2
"""
import argparse
import random
import statistics
from functools import partial
from multiprocessing import Pool

from jugador import (Robot, politicaAzar, politicaBotaGorda,
                     politicaHeuristica)
from reglas import todasLasFichas, Mesa

tiposDeRival = {
    "azar": politicaAzar,
    "bota gorda": politicaBotaGorda,
    "heurística": politicaHeuristica,
    "sin pesos": None,  # el mismo modelo, sin deducir de las jugadas
}


def jugarMano(manos, salidor, parejaRobot, rival, mundos, semilla, pozo=()):
    """Diferencia de puntos y victoria, vistas desde el bando del robot."""
    rng = random.Random(semilla)
    manos = [mano[:] for mano in manos]
    n = len(manos)
    pozo = list(pozo)
    mesa = Mesa(salidor, jugadores=n)
    robots = {j: Robot(j, [todasLasFichas[f] for f in manos[j]], salidor,
                       mundos=mundos, semilla=rng.random(),
                       inferir=j % 2 == parejaRobot, jugadores=n)
              for j in range(n) if j % 2 == parejaRobot or rival is None}
    while not mesa.terminada:
        j = mesa.turno
        legales = mesa.legales(manos[j])
        if not legales and mesa.pozo:
            f = pozo.pop()
            manos[j].append(f)
            mesa.robar()
            for r in robots.values():
                r.registrarRobo(todasLasFichas[f] if r.puesto == j else None)
            continue
        if j in robots:
            d = robots[j].decidir()
            ficha, lado = d.ficha, d.lado or "izquierda"
        elif legales:
            f, l = rival(mesa, manos[j], legales, rng)
            ficha, lado = todasLasFichas[f], ("izquierda", "derecha")[l]
        else:
            ficha = None
        if ficha is None:
            mesa.pasar()
            for r in robots.values():
                r.registrarPase()
        else:
            f = todasLasFichas.index(tuple(sorted(ficha)))
            manos[j].remove(f)
            mesa.jugar(f, ("izquierda", "derecha").index(lado))
            for r in robots.values():
                r.registrarJugada(ficha, lado)
    ganador, puntos = mesa.resultado(manos)
    return puntos[parejaRobot] - puntos[1 - parejaRobot], ganador == parejaRobot


def jugarReparto(semilla, rival, mundos, jugadores=4):
    rng = random.Random(semilla)
    fichas = list(range(28))
    rng.shuffle(fichas)
    manos = [fichas[i * 7:i * 7 + 7] for i in range(jugadores)]
    salidor = rng.randrange(jugadores)
    return [jugarMano(manos, salidor, p, tiposDeRival[rival], mundos, semilla,
                      fichas[jugadores * 7:])
            for p in (0, 1)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repartos", type=int, default=100)
    ap.add_argument("--mundos", type=int, default=60,
                    help="repartos imaginados por decisión")
    ap.add_argument("--jugadores", type=int, choices=(2, 4), default=4)
    args = ap.parse_args()
    with Pool() as pool:
        for nombre in tiposDeRival:
            res = pool.map(partial(jugarReparto, rival=nombre,
                                   mundos=args.mundos,
                                   jugadores=args.jugadores), range(args.repartos))
            medias = [(a[0] + b[0]) / 2 for a, b in res]
            gana = sum(a[1] + b[1] for a, b in res) / (2 * len(res))
            error = 1.96 * statistics.stdev(medias) / len(medias) ** 0.5
            print(f"contra {nombre:<11} gana {gana:.1%} de {2 * len(res)} manos, "
                  f"{statistics.mean(medias):+.1f} ± {error:.1f} puntos por mano",
                  flush=True)


if __name__ == "__main__":
    main()

"""Juega contra el modelo, o úsalo de asistente en una mesa real.

    python jugar.py
"""
import random

from jugador import Robot
from reglas import (todasLasFichas, nombresDeLado, puntosDeFicha,
                    JugadaInvalida, Mesa,
                    leerFicha, quienSale, texto)

metaDePuntos = 200  # puntos para ganar la partida
tiempoPorJugada = 2.0  # segundos que piensa el modelo en cada jugada
ladosPorLetra = {"i": "izquierda", "d": "derecha"}
textoDeAyuda = "Escribe la ficha y el lado: '64 d' (derecha) o '64 i' (izquierda)."


def leerJugada(mesa, entrada):
    """Convierte '64 d' en (ficha, lado). El lado sobra si solo hay uno."""
    partes = entrada.lower().split()
    if not partes:
        raise JugadaInvalida(textoDeAyuda)
    f = leerFicha(partes[0])
    if len(partes) > 1:
        lado = ladosPorLetra.get(partes[1][0])
        if lado is None:
            raise JugadaInvalida(textoDeAyuda)
        return f, nombresDeLado.index(lado)
    if mesa.izq != mesa.der and {mesa.izq, mesa.der} <= set(todasLasFichas[f]):
        raise JugadaInvalida("Encaja en ambos lados: añade i o d")
    return f, int(mesa.izq not in todasLasFichas[f] and mesa.izq != mesa.der
                  and mesa.der in todasLasFichas[f])


def nombreLado(lado):
    return nombresDeLado[lado]


# --- Partida contra el modelo: la computadora reparte

def jugarMano(n, salidor, primera, tiempo=tiempoPorJugada):
    """Una mano; tú eres el puesto 0. Devuelve (jugador que ganó, puntos)."""
    nombres = (["Tú", "Rival 1", "Tu compañero", "Rival 2"] if n == 4
               else ["Tú", "El modelo"])
    fichas = list(range(28))
    random.shuffle(fichas)
    manos = [fichas[i * 7:i * 7 + 7] for i in range(n)]
    pozo = fichas[7 * n:]
    obligada = leerFicha("66")
    if primera:
        salidor, obligada = quienSale(manos)
    mesa = Mesa(salidor, primera, jugadores=n, fichaSalida=obligada)
    # Cada robot recibe solo su mano; del resto, lo mismo que verías tú.
    robots = [Robot(j, [todasLasFichas[f] for f in manos[j]], salidor, primera,
                    tiempo=tiempo, jugadores=n, fichaSalida=todasLasFichas[obligada])
              for j in range(1, n)]
    sale = "Sales tú" if salidor == 0 else f"Sale {nombres[salidor]}"
    print(f"\n--- Nueva mano. {sale}"
          + (f" con {texto(obligada)}." if primera else "."))

    while not mesa.terminada:
        j = mesa.turno
        legales = mesa.legales(manos[j])
        if j == 0:
            print("\nMesa:", mesa.dibujo())
            print("Quedan:", ", ".join(
                f"{nombres[k]} {mesa.cuentas[k]}" for k in range(1, n))
                + (f", pozo {mesa.pozo}" if n == 2 else ""))
            print("Tu mano:", "  ".join(texto(f) for f in sorted(manos[0])))
        if not legales and mesa.pozo:
            f = pozo.pop()
            if j == 0:
                input("No tienes jugada. Enter para robar: ")
                print("Robaste", texto(f))
            else:
                print(f"{nombres[j]} roba una ficha.")
            manos[j].append(f)
            mesa.robar()
            for r in robots:
                r.registrarRobo(todasLasFichas[f] if r.puesto == j else None)
            continue
        if not legales:
            if j == 0:
                input("No tienes jugada. Enter para pasar: ")
            else:
                print(f"{nombres[j]} pasa.")
            mesa.pasar()
            for r in robots:
                r.registrarPase()
            continue
        if j == 0:
            try:
                f, lado = leerJugada(mesa, input("Tu jugada: "))
                if f not in manos[0]:
                    raise JugadaInvalida(f"No tienes la ficha {texto(f)}")
                mesa.jugar(f, lado)
            except ValueError as e:
                print("  Error:", e)
                continue
        else:
            d = robots[j - 1].decidir()
            f = leerFicha(d.ficha)
            lado = nombresDeLado.index(d.lado or "izquierda")
            mesa.jugar(f, lado)
            print(f"{nombres[j]} juega {texto(f)}"
                  + (f" por la {d.lado}." if d.lado else "."))
        manos[j].remove(f)
        for r in robots:
            r.registrarJugada(todasLasFichas[f], nombreLado(lado))

    print("\nMesa:", mesa.dibujo())
    ganador = mesa.ganador(manos)
    _, puntos = mesa.resultado(manos)
    if mesa.trancada:
        print(f"Juego trancado por {nombres[mesa.ultimo]}.")
    elif mesa.capicua:
        print("¡Capicúa!")
    for k in range(n):
        if manos[k]:
            print(f"   Quedaron en la mano de {nombres[k]}:",
                  "  ".join(texto(f) for f in manos[k]),
                  f"({sum(puntosDeFicha[f] for f in manos[k])})")
    print("Ganaste la mano." if ganador == 0
          else f"Gana la mano: {nombres[ganador]}.")
    return ganador, puntos


def partida(n, tiempo=tiempoPorJugada):
    bandos = (["Tu pareja", "Los rivales"] if n == 4 else ["Tú", "El modelo"])
    if n == 4:
        print("\nTu compañero también es el modelo. Los dos rivales, también.")
    print(textoDeAyuda, f"Gana quien llegue a {metaDePuntos} puntos.")
    marcador = [0, 0]
    salidor, primera = 0, True
    while max(marcador) < metaDePuntos:
        salidor, puntos = jugarMano(n, salidor, primera, tiempo)
        primera = False
        marcador = [a + b for a, b in zip(marcador, puntos)]
        print(f"MARCADOR: {bandos[0]} {marcador[0]} - {bandos[1]} {marcador[1]}")
        if max(marcador) < metaDePuntos:
            input("Enter para la siguiente mano: ")
    # Si los bonos hacen que ambos lleguen, gana el que tenga más.
    if marcador[0] == marcador[1]:
        print("\nPartida empatada.")
    else:
        print("\n¡Ganaste la partida!" if marcador[0] > marcador[1]
              else f"\nGana la partida: {bandos[1]}.")


# --- Asistente: hace el papel que luego tendrá la cámara

def pedirRobot(n, nombres):
    while True:
        try:
            mano = input("Las 7 fichas del robot (ej. 66 64 53 50 41 22 10): ")
            print("Puestos:", ", ".join(f"{i}={x}" for i, x in enumerate(nombres)))
            salidor = int(input(f"¿Quién sale? (0-{n - 1}): "))
            if salidor not in range(n):
                raise ValueError("Puesto desconocido")
            obligada = input("¿Ficha obligada de salida? (ej. 66, Enter si no hay): ")
            return Robot(0, mano.split(), salidor, bool(obligada.strip()),
                         tiempo=tiempoPorJugada, jugadores=n,
                         fichaSalida=obligada.strip() or "66")
        except ValueError as e:
            print("  Error:", e)


def mostrarDeduccion(robot, nombres):
    """Las fichas más probables de cada jugador."""
    prob = robot.probabilidades()
    print(f"Repartos posibles: {robot.repartosPosibles():,}")
    for j in range(1, len(nombres)):
        orden = sorted(prob, key=lambda f: -prob[f][j])[:robot.mesa.cuentas[j]]
        print(f"   {nombres[j]:<15}", "  ".join(
            f"{a}/{b} {prob[(a, b)][j]:.0%}" for a, b in orden))


def asistente(n):
    nombres = (["Robot", "Rival siguiente", "Compañero", "Rival anterior"]
               if n == 4 else ["Robot", "Rival"])
    robot = pedirRobot(n, nombres)
    m = robot.mesa
    print("\n" + textoDeAyuda, "También 'paso'"
          + (" o 'robo' (una vez por cada ficha)." if n == 2 else "."))
    while not m.terminada:
        print("\nMesa:", m.dibujo())
        decision = None
        try:
            if robot.esMiTurno:
                mostrarDeduccion(robot, nombres)
                decision = robot.decidir()
                print("ROBOT:", decision)
                for (a, b), lado, puntos, gana in decision.opciones:
                    print(f"   {a}/{b} {lado or '':<10} {puntos:+6.1f} puntos, "
                          f"gana {gana:.0%}")
        except JugadaInvalida as e:
            print("  Error:", e)
            return
        if decision and decision.roba:
            entrada = "robo " + input("¿Qué ficha robó el robot?: ").strip()
        elif decision:
            entrada = input("Enter para aceptar, u otra jugada: ").strip().lower()
        else:
            entrada = input(f"{nombres[m.turno]}: ").strip().lower()
        try:
            if decision and not entrada:
                if decision.pasa:
                    robot.registrarPase()
                else:
                    robot.registrarJugada(decision.ficha,
                                          decision.lado or "izquierda")
            elif entrada.startswith("robo"):
                robot.registrarRobo(entrada[4:].strip() or None)
            elif entrada == "paso":
                robot.registrarPase()
            else:
                f, lado = leerJugada(m, entrada)
                robot.registrarJugada(todasLasFichas[f], nombreLado(lado))
        except ValueError as e:
            print("  Error:", e)

    print("\nMesa:", m.dibujo())
    if m.trancada:
        print(f"Juego trancado por {nombres[m.ultimo]}. Cuenten las fichas.")
    else:
        print(f"Dominó {nombres[m.ultimo]}"
              + (" con capicúa!" if m.capicua else "."))


def main():
    print("DOMINÓ DOMINICANO\n"
          "  1. Jugar contra el modelo: 4 jugadores, en parejas\n"
          "  2. Jugar contra el modelo: 2 jugadores, robando del pozo\n"
          "  3. Asistente para una mesa real de 4 jugadores\n"
          "  4. Asistente para una mesa real de 2 jugadores")
    opciones = {"1": (partida, 4), "2": (partida, 2),
                "3": (asistente, 4), "4": (asistente, 2)}
    while (elegida := input("Elige (1-4): ").strip()) not in opciones:
        pass
    funcion, n = opciones[elegida]
    funcion(n)


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        print("\nJuego terminado.")

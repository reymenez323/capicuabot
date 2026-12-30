"""El modelo: decide qué ficha jugar sin ver las manos de los demás.

1. Deduce qué fichas puede tener cada jugador (por lo jugado y los pases).
2. Imagina muchos repartos de las fichas ocultas compatibles con eso y da más
   peso a los que mejor explican lo que cada uno decidió jugar.
3. En cada reparto prueba cada jugada posible y termina la mano simulando.
4. Elige la jugada con mejor diferencia media de puntos para su bando.

Sirve para 4 jugadores en parejas y para 2 jugadores robando del pozo.
"""
import math
import random
import time
from dataclasses import dataclass, field
from functools import lru_cache

from reglas import (ladoDer, todasLasFichas, ladoIzq, nombresDeLado,
                    puntosDeFicha,
                    JugadaInvalida, Mesa, leerFicha, rangoSalida, texto)


# --- Políticas simples: rivales de prueba y jugadores dentro de la simulación

def politicaAzar(mesa, mano, legales, rng):
    return rng.choice(legales)


def politicaBotaGorda(mesa, mano, legales, rng):
    """Siempre suelta la ficha de más puntos."""
    return max(legales, key=lambda m: puntosDeFicha[m[0]] + rng.random())


def valorar(mesa, mano, legales):
    """Valor de cada jugada: soltar puntos y dobles, y dejar extremos propios."""
    lleva = [0] * 7
    for f in mano:
        a, b = todasLasFichas[f]
        lleva[a] += 1
        if a != b:
            lleva[b] += 1
    rival = mesa.noTiene[(mesa.turno + 1) % mesa.n]
    companero = mesa.noTiene[(mesa.turno + 2) % 4] if mesa.n == 4 else 0
    valores = []
    for f, lado in legales:
        a, b = todasLasFichas[f]
        if mesa.izq < 0:
            e1, e2 = a, b
        else:
            tocado, e2 = ((mesa.izq, mesa.der) if lado == ladoIzq
                          else (mesa.der, mesa.izq))
            e1 = b if a == tocado else a
        valor = puntosDeFicha[f] * 0.5 + (4 if a == b else 0)
        # Fichas propias que seguirían sirviendo (sin contar la que sale).
        valor += 1.5 * (lleva[e1] - (e1 == a or e1 == b))
        if e2 != e1:
            valor += 1.5 * (lleva[e2] - (e2 == a or e2 == b))
        if (rival >> e1) & 1 and (rival >> e2) & 1:
            valor += 5
        if (companero >> e1) & 1 and (companero >> e2) & 1:
            valor -= 3
        valores.append(valor)
    return valores


def politicaHeuristica(mesa, mano, legales, rng):
    """Juega lo mejor valorado, con un poco de azar."""
    if len(legales) == 1:
        return legales[0]
    mejor, mejorValor = None, -1e9
    for jugada, valor in zip(legales, valorar(mesa, mano, legales)):
        valor += rng.random() * 2
        if valor > mejorValor:
            mejor, mejorValor = jugada, valor
    return mejor


def terminarMano(mesa, manos, politicas, rng, pozo=()):
    """Juega hasta el final modificando `mesa`, `manos` y `pozo`."""
    while not mesa.terminada:
        j = mesa.turno
        legales = mesa.legales(manos[j])
        if legales:
            f, lado = politicas[j](mesa, manos[j], legales, rng)
            manos[j].remove(f)
            mesa.jugar(f, lado)
        elif mesa.pozo:
            mesa.robar()
            manos[j].append(pozo.pop())
        else:
            mesa.pasar()
    return mesa.resultado(manos)


# --- Reparto de las fichas ocultas

class Repartidor:
    """Reparte fichas en grupos; todos los repartos válidos son igual de probables.

    `permitidos[i]` son los grupos donde puede estar la ficha i, y `tamanos`
    cuántas fichas lleva cada grupo.
    """

    def __init__(self, fichas, permitidos, tamanos):
        self.fichas = fichas
        self.permitidos = permitidos
        self.tamanos = tuple(tamanos)
        self.formas = lru_cache(maxsize=None)(self._formas)
        if sum(self.tamanos) != len(fichas) or not self.total():
            raise JugadaInvalida(
                "Ningún reparto explica lo observado: revisa la mano leída, "
                "las jugadas, los robos y los pases")

    def total(self):
        return self.formas(0, self.tamanos)

    def _formas(self, i, libres):
        """Cuántas maneras hay de repartir las fichas desde la i."""
        if i == len(self.fichas):
            return 1
        return sum(self.formas(i + 1, _quitar(libres, k))
                   for k in self.permitidos[i] if libres[k])

    def repartir(self, rng):
        grupos = [[] for _ in self.tamanos]
        libres = self.tamanos
        for i, f in enumerate(self.fichas):
            x = rng.randrange(self.formas(i, libres))
            for k in self.permitidos[i]:
                if not libres[k]:
                    continue
                resto = _quitar(libres, k)
                n = self.formas(i + 1, resto)
                if x < n:
                    grupos[k].append(f)
                    libres = resto
                    break
                x -= n
        return grupos


def _bits(f):
    a, b = todasLasFichas[f]
    return (1 << a) | (1 << b)


def _quitar(libres, k):
    return libres[:k] + (libres[k] - 1,) + libres[k + 1:]


# Cuánto se confía en que los demás juegan con lógica. Más temperatura o más
# despiste significan sacar conclusiones más prudentes de cada jugada.
temperatura = 3.0
despiste = 0.15
candidatosPorReparto = 4  # repartos que se examinan por cada uno que se simula


@dataclass
class Reparto:
    """Una posibilidad: qué tiene cada uno, el pozo y qué vino en cada robo."""
    manos: list
    pozo: list
    lotes: list


@dataclass
class Suceso:
    """Un turno de otro jugador. `lote` es el número de robo si robó."""
    mesa: Mesa  # antes de jugar
    ficha: int = None
    lado: int = ladoIzq
    lote: int = None


def verosimilitud(reparto, historial):
    """Qué tan bien explica este reparto las jugadas que hicieron los demás.

    Se recorre la partida hacia atrás desde las fichas que les quedan,
    devolviendo cada ficha jugada (y quitando las robadas), para saber entre
    cuáles podía elegir cada uno.
    """
    antes = [mano[:] for mano in reparto.manos]
    peso = 1.0
    for s in reversed(historial):
        mesa = s.mesa
        mano = antes[mesa.turno]
        if s.lote is not None:  # tuvo que robar: no eligió nada
            for f in reparto.lotes[s.lote]:
                mano.remove(f)
            continue
        mano.append(s.ficha)
        legales = mesa.legales(mano)
        if len(legales) == 1:
            continue
        valores = valorar(mesa, mano, legales)
        tope = max(valores)
        exps = [math.exp((v - tope) / temperatura) for v in valores]
        p = exps[legales.index((s.ficha, s.lado))] / sum(exps)
        peso *= despiste / len(legales) + (1 - despiste) * p
    return peso


# --- El jugador

@dataclass
class Decision:
    ficha: tuple = None  # None significa robar o pasar
    lado: str = None  # "izquierda", "derecha" o None si abre la mesa
    conecta: int = None  # número de la ficha que toca la mesa
    simulaciones: int = 0
    # Por cada opción: (ficha, lado, puntos medios, probabilidad de ganar)
    opciones: list = field(default_factory=list)
    roba: bool = False  # tomar una ficha del pozo y volver a decidir

    @property
    def pasa(self):
        return self.ficha is None and not self.roba

    def __str__(self):
        if self.roba:
            return "ROBAR una ficha"
        if self.pasa:
            return "PASO"
        ficha = f"{self.ficha[0]}/{self.ficha[1]}"
        if self.lado is None:
            return f"Salir con {ficha}"
        return f"Jugar {ficha} por la {self.lado} (conecta el {self.conecta})"


class Robot:
    """Un jugador que solo conoce su mano y lo que ocurre en la mesa.

    `tiempo` es el máximo de segundos por jugada. Si se da `mundos`, se usa
    ese número fijo de repartos en lugar del tiempo.
    """

    def __init__(self, puesto, mano, salidor, primeraMano=False, reglas=None,
                 tiempo=2.0, mundos=None, semilla=None,
                 inferir=True, jugadores=4, fichaSalida=(6, 6)):
        self.puesto = puesto
        self.mano = [leerFicha(f) for f in mano]
        if len(set(self.mano)) != 7:
            raise JugadaInvalida("La mano debe tener 7 fichas distintas")
        salida = leerFicha(fichaSalida)
        if primeraMano and (salida in self.mano) != (salidor == puesto):
            raise JugadaInvalida(
                f"En la primera mano sale quien tiene el {texto(salida)}")
        self.mesa = Mesa(salidor, primeraMano, reglas, jugadores, salida)
        self.tiempo = tiempo
        self.mundos = mundos
        self.rng = random.Random(semilla)
        self.inferir = inferir  # False: todos los repartos pesan igual
        self.historial = []  # sucesos de los demás
        # Solo con 2 jugadores:
        self.robos = 0  # fichas robadas por el rival en su turno actual
        self.lotes = []  # por cada turno robando: (cuántas no servían, máscara)
        self.deSuMano = []  # (ficha jugada, cuántos lotes había entonces)
        # En la primera mano nadie tiene una ficha mejor que la de salida.
        self.rangoMaximo = rangoSalida(salida) if primeraMano else None

    @property
    def esMiTurno(self):
        return not self.mesa.terminada and self.mesa.turno == self.puesto

    def registrarJugada(self, ficha, lado="izquierda"):
        """Anota la ficha que puso el jugador en turno (también la propia)."""
        f = leerFicha(ficha)
        if lado not in nombresDeLado:
            raise JugadaInvalida(f"Lado desconocido: {lado!r}")
        if self.esMiTurno and f not in self.mano:
            raise JugadaInvalida(f"El robot no tiene la ficha {texto(f)}")
        if not self.esMiTurno and f in self.mano:
            raise JugadaInvalida(f"La ficha {texto(f)} la tiene el robot")
        propia = self.esMiTurno
        antes = self.mesa.copia()
        nLado = nombresDeLado.index(lado)
        self.mesa.jugar(f, nLado)
        if propia:
            self.mano.remove(f)
        else:
            # Con extremos iguales (o mesa vacía) ambos lados son la misma jugada.
            if self.robos:
                # Jugó la última que robó; las anteriores no le servían.
                self._cerrarRobo(antes, self.robos - 1)
                return
            self.deSuMano.append((f, len(self.lotes)))
            self.historial.append(Suceso(
                antes, f, ladoIzq if antes.izq == antes.der else nLado))

    def registrarRobo(self, ficha=None):
        """Anota que el jugador en turno robó una ficha del pozo.

        La ficha solo se indica si la robó el robot; la del rival no se ve.
        """
        if not self.esMiTurno:
            self.mesa.robar()
            self.robos += 1
            return
        if self.mesa.legales(self.mano):
            raise JugadaInvalida("El robot no puede robar: tiene jugada")
        if ficha is None:
            raise JugadaInvalida("Hay que indicar qué ficha robó el robot")
        f = leerFicha(ficha)
        if f in self.mano or f in self.mesa.jugadas:
            raise JugadaInvalida(f"La ficha {texto(f)} no estaba en el pozo")
        self.mesa.robar()
        self.mano.append(f)

    def registrarPase(self):
        """Anota que el jugador en turno pasó."""
        if self.esMiTurno and self.mesa.legales(self.mano):
            raise JugadaInvalida("El robot no puede pasar: tiene jugada")
        propio = self.esMiTurno
        antes = self.mesa.copia()
        self.mesa.pasar()
        if self.mesa.n == 2 and not propio:
            self._cerrarRobo(antes, self.robos)

    def _cerrarRobo(self, antes, inservibles):
        """El rival no podía jugar: ni su mano ni lo robado le servían."""
        mascara = (1 << antes.izq) | (1 << antes.der)
        self.historial.append(Suceso(antes, lote=len(self.lotes)))
        self.lotes.append((inservibles, mascara))
        self.robos = 0

    def _repartidor(self):
        mesa = self.mesa
        ocultas = [f for f in range(28)
                   if f not in self.mano and f not in mesa.jugadas]
        if mesa.n == 4:
            otros = [j for j in range(4) if j != self.puesto]
            permitidos = [tuple(k for k, j in enumerate(otros)
                                if not mesa.noTiene[j] & _bits(f))
                          for f in ocultas]
            return Repartidor(ocultas, permitidos,
                              [mesa.cuentas[j] for j in otros])

        # Grupos: 0 = mano inicial del rival, 1..L = cada robo, L+1 = pozo.
        # También se reparten las fichas que el rival jugó de su mano, porque
        # no se sabe si las tenía desde el inicio o las robó.
        if self.robos:
            raise JugadaInvalida("El rival está robando: falta su jugada")
        ultimo = len(self.lotes)
        permitidos = []
        fichas = ocultas + [f for f, _ in self.deSuMano]
        momentos = [ultimo] * len(ocultas) + [m for _, m in self.deSuMano]
        for i, (f, momento) in enumerate(zip(fichas, momentos)):
            grupos = [ultimo + 1] if i < len(ocultas) else []
            # Estuvo en su mano hasta `momento`: no servía en ningún robo
            # ocurrido desde que la tuvo.
            for g in range(momento, -1, -1):
                if g and self.lotes[g - 1][1] & _bits(f):
                    break  # con ella no habría tenido que robar
                if g == 0 and self.rangoMaximo is not None \
                        and rangoSalida(f) > self.rangoMaximo:
                    break  # habría salido con ella
                if g == 0 or self.lotes[g - 1][0]:
                    grupos.append(g)
            permitidos.append(tuple(grupos))
        return Repartidor(fichas, permitidos,
                          [7] + [n for n, _ in self.lotes] + [mesa.pozo])

    def _repartir(self, repartidor):
        grupos = repartidor.repartir(self.rng)
        manos = [[] for _ in range(self.mesa.n)]
        if self.mesa.n == 4:
            otros = [j for j in range(4) if j != self.puesto]
            for j, grupo in zip(otros, grupos):
                manos[j] = grupo
            return Reparto(manos, [], [])
        pozo = grupos.pop()
        self.rng.shuffle(pozo)
        jugadas = self.mesa.jugadas
        manos[1 - self.puesto] = [f for g in grupos for f in g
                                  if f not in jugadas]
        return Reparto(manos, pozo, grupos[1:])

    def _imaginar(self, repartidor, n):
        """n repartos; salen más los que mejor explican lo jugado."""
        if not self.inferir or not self.historial:
            return [self._repartir(repartidor) for _ in range(n)]
        candidatos = [self._repartir(repartidor) for _ in range(n * candidatosPorReparto)]
        pesos = [verosimilitud(r, self.historial) for r in candidatos]
        return self.rng.choices(candidatos, pesos, k=n)

    def repartosPosibles(self):
        """Cuántos repartos de las fichas ocultas siguen siendo posibles.

        Con 2 jugadores también distingue en qué robo llegó cada ficha.
        """
        return self._repartidor().total()

    def probabilidades(self, muestras=2000):
        """{ficha: {jugador: probabilidad}} de cada ficha oculta.

        Con 2 jugadores, la clave "pozo" es la probabilidad de que esté ahí.
        """
        repartidor = self._repartidor()
        total = 0.0
        suma = {}
        for _ in range(muestras):
            r = self._repartir(repartidor)
            peso = verosimilitud(r, self.historial) if self.inferir else 1.0
            total += peso
            lugares = [(j, m) for j, m in enumerate(r.manos) if j != self.puesto]
            if self.mesa.n == 2:
                lugares.append(("pozo", r.pozo))
            for lugar, fichas in lugares:
                for f in fichas:
                    fila = suma.setdefault(f, {k: 0.0 for k, _ in lugares})
                    fila[lugar] += peso
        return {todasLasFichas[f][::-1]: {j: p / total for j, p in suma[f].items()}
                for f in sorted(suma)}

    def decidir(self):
        """Devuelve la mejor jugada. No la aplica: hay que registrarla."""
        if not self.esMiTurno:
            raise JugadaInvalida("No es el turno del robot")
        mesa = self.mesa
        legales = mesa.legales(self.mano)
        if not legales:
            if mesa.izq < 0:
                raise JugadaInvalida("Al robot le toca salir, pero no tiene "
                                     "la ficha obligada")
            return Decision(roba=mesa.pozo > 0)
        if len(legales) == 1:
            return self._decision(legales[0], 0, [])

        repartidor = self._repartidor()
        politicas = [politicaHeuristica] * mesa.n
        pareja = self.puesto % 2
        puntos = [0] * len(legales)
        ganadas = [0] * len(legales)
        n = 0
        limite = time.perf_counter() + self.tiempo
        tanda = []
        while (n < self.mundos if self.mundos
               else n == 0 or time.perf_counter() < limite):
            if not tanda:
                tanda = self._imaginar(repartidor, self.mundos or 50)
            reparto = tanda.pop()
            for i, (f, lado) in enumerate(legales):
                manos = [mano[:] for mano in reparto.manos]
                manos[self.puesto] = [x for x in self.mano if x != f]
                copia = mesa.copia()
                copia.jugar(f, lado)
                ganador, p = terminarMano(copia, manos, politicas, self.rng,
                                          reparto.pozo[:])
                puntos[i] += p[pareja] - p[1 - pareja]
                ganadas[i] += ganador == pareja
            n += 1

        orden = sorted(range(len(legales)), key=lambda i: -puntos[i])
        opciones = [(todasLasFichas[legales[i][0]][::-1],
                     None if mesa.izq < 0 else nombresDeLado[legales[i][1]],
                     puntos[i] / n, ganadas[i] / n) for i in orden]
        return self._decision(legales[orden[0]], n * len(legales), opciones)

    def _decision(self, jugada, simulaciones, opciones):
        f, lado = jugada
        ficha = todasLasFichas[f][::-1]
        if self.mesa.izq < 0:
            return Decision(ficha, None, None, simulaciones, opciones)
        conecta = self.mesa.der if lado == ladoDer else self.mesa.izq
        return Decision(ficha, nombresDeLado[lado], conecta, simulaciones, opciones)

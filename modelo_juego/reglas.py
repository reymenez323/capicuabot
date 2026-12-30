"""Reglas del dominó dominicano: fichas, mesa, tranque y puntuación.

Con 4 jugadores, los puestos van de 0 a 3 en orden de turno y las parejas son
0-2 y 1-3. Con 2 jugadores, los puestos son 0 y 1 y quedan 14 fichas en el pozo:
quien no puede jugar roba hasta poder, y solo pasa si el pozo está vacío.
Internamente cada ficha es un número de 0 a 27 (su posición en FICHAS).
"""
from dataclasses import dataclass

todasLasFichas = [(a, b) for a in range(7) for b in range(a, 7)]
indiceDeFicha = {}
for _i, (_a, _b) in enumerate(todasLasFichas):
    indiceDeFicha[(_a, _b)] = indiceDeFicha[(_b, _a)] = _i
puntosDeFicha = [a + b for a, b in todasLasFichas]
dobleSeis = indiceDeFicha[(6, 6)]

ladoIzq, ladoDer = 0, 1
nombresDeLado = ("izquierda", "derecha")


class JugadaInvalida(ValueError):
    """La jugada no es posible; en el robot suele indicar una mala lectura."""


@dataclass(frozen=True)
class Reglas:
    """Ajusta estos valores a como se juega en tu mesa."""

    bonoCapicua: int = 25
    bonoPaseCorrido: int = 25  # los otros tres jugadores pasan seguidos
    bonoPaseSalida: int = 25  # el segundo jugador pasa ante la salida
    # Quién gana cuando se tranca el juego:
    #   "lado":       el que trancó contra el jugador siguiente
    #   "individual": el jugador con menos puntos de los cuatro
    #   "parejas":    la pareja que sume menos puntos
    # En caso de empate gana el lado del que trancó.
    tranque: str = "lado"

    def __post_init__(self):
        if self.tranque not in ("lado", "individual", "parejas"):
            raise ValueError(f"Regla de tranque desconocida: {self.tranque}")


class Mesa:
    """Lo que todos pueden ver: extremos, turno, pases y fichas jugadas."""

    __slots__ = (
        "reglas", "izq", "der", "turno", "cuentas", "porNumero", "jugadas",
        "noTiene", "pasesSeguidos", "ultimo", "bonos", "terminada",
        "trancada", "capicua", "fichaSalida", "cadena", "n", "pozo",
    )

    def __init__(self, salidor=0, primeraMano=False, reglas=None,
                 jugadores=4, fichaSalida=dobleSeis):
        if jugadores not in (2, 4):
            raise ValueError("Solo se puede jugar con 2 o 4 jugadores")
        self.n = jugadores
        self.pozo = 28 - 7 * jugadores  # fichas en reposo
        self.reglas = reglas or Reglas()
        self.izq = self.der = -1  # -1: mesa vacía
        self.turno = salidor
        self.cuentas = [7] * jugadores
        self.porNumero = [0] * 7  # fichas jugadas de cada número
        self.jugadas = []
        self.noTiene = [0] * jugadores  # máscara de números que no lleva cada uno
        self.pasesSeguidos = 0
        self.ultimo = -1  # último jugador que puso ficha
        self.bonos = [0, 0]
        self.terminada = self.trancada = self.capicua = False
        # Ficha con la que es obligado salir, o -1 si se sale con cualquiera.
        self.fichaSalida = fichaSalida if primeraMano else -1
        self.cadena = []  # fichas orientadas, de izquierda a derecha

    def copia(self):
        """Copia para simular; no conserva la cadena dibujable."""
        m = Mesa.__new__(Mesa)
        for campo in Mesa.__slots__:
            setattr(m, campo, getattr(self, campo))
        m.cuentas = self.cuentas[:]
        m.porNumero = self.porNumero[:]
        m.jugadas = self.jugadas[:]
        m.noTiene = self.noTiene[:]
        m.bonos = self.bonos[:]
        m.cadena = None
        return m

    def legales(self, mano):
        """Lista de (ficha, lado) que se pueden jugar con esa mano."""
        izq, der = self.izq, self.der
        if izq < 0:
            if self.fichaSalida >= 0:
                return ([(self.fichaSalida, ladoIzq)]
                        if self.fichaSalida in mano else [])
            return [(f, ladoIzq) for f in mano]
        salida = []
        for f in mano:
            a, b = todasLasFichas[f]
            if a == izq or b == izq:
                salida.append((f, ladoIzq))
            if der != izq and (a == der or b == der):
                salida.append((f, ladoDer))
        return salida

    def jugar(self, f, lado=ladoIzq):
        """Pone una ficha del jugador en turno."""
        if self.terminada:
            raise JugadaInvalida("La mano ya terminó")
        if f in self.jugadas:
            raise JugadaInvalida(f"La ficha {texto(f)} ya está en la mesa")
        a, b = todasLasFichas[f]
        izq, der = self.izq, self.der
        encajaAmbos = False
        if izq < 0:
            if self.fichaSalida not in (-1, f):
                raise JugadaInvalida(
                    f"La primera mano sale con el {texto(self.fichaSalida)}")
            self.izq, self.der = a, b
            if self.cadena is not None:
                self.cadena.append((a, b))
        else:
            extremo = izq if lado == ladoIzq else der
            if a == extremo:
                nuevo = b
            elif b == extremo:
                nuevo = a
            else:
                raise JugadaInvalida(
                    f"La ficha {texto(f)} no encaja en la {nombresDeLado[lado]} "
                    f"({extremo})")
            encajaAmbos = izq != der and izq in (a, b) and der in (a, b)
            if lado == ladoIzq:
                self.izq = nuevo
                if self.cadena is not None:
                    self.cadena.insert(0, (nuevo, extremo))
            else:
                self.der = nuevo
                if self.cadena is not None:
                    self.cadena.append((extremo, nuevo))

        self.jugadas.append(f)
        self.porNumero[a] += 1
        if a != b:
            self.porNumero[b] += 1
        j = self.turno
        self.cuentas[j] -= 1
        self.ultimo = j
        self.pasesSeguidos = 0
        if self.cuentas[j] == 0:
            self.terminada = True
            if encajaAmbos:
                self.capicua = True
                self.bonos[j % 2] += self.reglas.bonoCapicua
        elif self.izq == self.der and self.porNumero[self.izq] == 7:
            # Solo se tranca con el mismo número en ambos extremos.
            self.terminada = self.trancada = True
        else:
            self.turno = (j + 1) % self.n

    def robar(self):
        """El jugador en turno toma una ficha del pozo y sigue en turno."""
        if self.terminada:
            raise JugadaInvalida("La mano ya terminó")
        if self.izq < 0:
            raise JugadaInvalida("El que sale no puede robar")
        if not self.pozo:
            raise JugadaInvalida("No quedan fichas en el pozo")
        j = self.turno
        self.pozo -= 1
        self.cuentas[j] += 1
        # Las fichas robadas antes podrían llevar otros números: solo vale
        # lo que se sabe ahora.
        self.noTiene[j] = (1 << self.izq) | (1 << self.der)

    def pasar(self):
        """El jugador en turno pasa: no lleva ninguno de los extremos."""
        if self.terminada:
            raise JugadaInvalida("La mano ya terminó")
        if self.izq < 0:
            raise JugadaInvalida("El que sale no puede pasar")
        if self.pozo:
            raise JugadaInvalida("No se puede pasar: quedan fichas en el pozo")
        if self.pasesSeguidos == self.n - 1:
            raise JugadaInvalida(
                "Pasaron todos sin haber tranque: falta o sobra una jugada")
        j = self.turno
        self.noTiene[j] |= (1 << self.izq) | (1 << self.der)
        self.pasesSeguidos += 1
        if self.n == 4:  # los bonos por pase son solo del juego en parejas
            if len(self.jugadas) == 1 and self.pasesSeguidos == 1:
                self.bonos[self.ultimo % 2] += self.reglas.bonoPaseSalida
            if self.pasesSeguidos == 3:
                self.bonos[self.ultimo % 2] += self.reglas.bonoPaseCorrido
        self.turno = (j + 1) % self.n

    def ganador(self, manos):
        """El jugador que ganó, dadas las fichas que quedaron en cada mano."""
        if not self.terminada:
            raise ValueError("La mano no ha terminado")
        quedan = [sum(puntosDeFicha[f] for f in mano) for mano in manos]
        j = self.ultimo
        if not self.trancada:
            return j
        if self.n == 2 or self.reglas.tranque == "lado":
            sig = (j + 1) % self.n
            return j if quedan[j] <= quedan[sig] else sig
        if self.reglas.tranque == "parejas":
            mia = quedan[j] + quedan[(j + 2) % 4]
            return j if 2 * mia <= sum(quedan) else (j + 1) % 4
        orden = [j, (j + 2) % 4, (j + 1) % 4, (j + 3) % 4]
        return min(orden, key=lambda p: quedan[p])

    def resultado(self, manos):
        """(bando ganador, [puntos bando 0, puntos bando 1]).

        Con 4 jugadores los bandos son las parejas 0-2 y 1-3; con 2, cada uno.
        El ganador cobra las fichas que quedaron en las manos (no las del pozo).
        """
        bando = self.ganador(manos) % 2
        puntos = self.bonos[:]
        puntos[bando] += sum(puntosDeFicha[f] for mano in manos for f in mano)
        return bando, puntos

    def dibujo(self):
        if not self.cadena:
            return "(mesa vacía)"
        return " ".join(f"[{a}|{b}]" for a, b in self.cadena)


def texto(f):
    a, b = todasLasFichas[f]
    return f"{b}/{a}"


def rangoSalida(f):
    """Orden para salir: primero los dobles y luego la ficha más alta."""
    a, b = todasLasFichas[f]
    return (a == b, a + b, b)


def quienSale(manos):
    """(jugador, ficha) que abre la primera mano: el doble más alto.

    Con 4 jugadores siempre es el 6/6. Con 2 puede estar en el pozo; si nadie
    tiene dobles, sale la ficha de más puntos.
    """
    return max(((j, f) for j, mano in enumerate(manos) for f in mano),
               key=lambda x: rangoSalida(x[1]))


def leerFicha(valor):
    """Acepta (6, 4), "6/4", "6-4" o "64" y devuelve el número interno."""
    if isinstance(valor, str):
        numeros = [int(c) for c in valor if c in "0123456789"]
    else:
        numeros = list(valor)
    if len(numeros) != 2 or tuple(numeros) not in indiceDeFicha:
        raise JugadaInvalida(f"Ficha no reconocida: {valor!r}")
    return indiceDeFicha[tuple(numeros)]

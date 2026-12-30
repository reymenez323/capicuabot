"""Pruebas:  python -m unittest"""
import random
import unittest
from collections import Counter

from jugador import Repartidor, Robot, politicaAzar, terminarMano
from reglas import (ladoDer, todasLasFichas, indiceDeFicha, ladoIzq,
                    JugadaInvalida, Mesa, Reglas,
                    leerFicha, quienSale, rangoSalida)


def ids(*fichas):
    return [leerFicha(f) for f in fichas]


class TestReglas(unittest.TestCase):
    def testJuegoDeFichas(self):
        self.assertEqual(len(todasLasFichas), 28)
        self.assertEqual((todasLasFichas[0], todasLasFichas[-1]), ((0, 0), (6, 6)))

    def testPrimeraManoExigeDobleSeis(self):
        m = Mesa(primeraMano=True)
        self.assertEqual(m.legales(ids("66", "64")), [(indiceDeFicha[(6, 6)], ladoIzq)])
        with self.assertRaises(JugadaInvalida):
            m.jugar(leerFicha("64"))

    def testCadenaYLados(self):
        m = Mesa()
        m.jugar(leerFicha("64"))
        m.jugar(leerFicha("63"), ladoDer)
        m.jugar(leerFicha("41"), ladoIzq)
        self.assertEqual(m.dibujo(), "[1|4] [4|6] [6|3]")
        self.assertEqual((m.izq, m.der, m.turno), (1, 3, 3))
        with self.assertRaises(JugadaInvalida):
            m.jugar(leerFicha("55"), ladoDer)
        with self.assertRaises(JugadaInvalida):
            m.jugar(leerFicha("41"), ladoIzq)

    def testCapicua(self):
        m = Mesa()
        m.jugar(leerFicha("64"))
        m.cuentas[1] = 1
        m.jugar(leerFicha("41"), ladoIzq)
        self.assertTrue(m.terminada)
        self.assertFalse(m.capicua)
        m = Mesa()
        m.jugar(leerFicha("64"))
        m.jugar(leerFicha("63"), ladoDer)
        m.cuentas[2] = 1
        m.jugar(leerFicha("43"), ladoIzq)
        self.assertTrue(m.capicua)
        self.assertEqual(m.resultado([ids("10"), ids("22"), [], ids("00")]),
                         (0, [25 + 5, 0]))

    def testBonosDePase(self):
        m = Mesa()
        m.jugar(leerFicha("66"))
        m.pasar()
        self.assertEqual(m.bonos, [25, 0])
        m.pasar()
        m.pasar()
        self.assertEqual(m.bonos, [50, 0])
        with self.assertRaises(JugadaInvalida):
            m.pasar()

    def testReglasDeTranque(self):
        manos = [ids("30"), ids("21", "10"), ids("65"), ids("20")]
        # Tranca el 0 con 3; siguiente 4; compañero 11; el otro rival 2.
        esperado = {"lado": 0, "individual": 1, "parejas": 1}
        for modo, pareja in esperado.items():
            m = Mesa(reglas=Reglas(tranque=modo))
            m.terminada = m.trancada = True
            m.ultimo = 0
            ganador, puntos = m.resultado(manos)
            self.assertEqual((ganador, puntos[pareja]), (pareja, 20), modo)

    def testPartidasAlAzar(self):
        """El tranque se detecta exactamente cuando nadie puede jugar."""
        rng = random.Random(1)
        trancadas = 0
        for _ in range(3000):
            fichas = list(range(28))
            rng.shuffle(fichas)
            manos = [fichas[i * 7:i * 7 + 7] for i in range(4)]
            m = Mesa(rng.randrange(4))
            terminarMano(m, manos, [politicaAzar] * 4, rng)
            nadie = not any(m.legales(mano) for mano in manos)
            if m.trancada:
                trancadas += 1
                self.assertTrue(nadie)
            else:
                self.assertEqual(manos[m.ultimo], [])
            for (_, a), (b, _) in zip(m.cadena, m.cadena[1:]):
                self.assertEqual(a, b)
            self.assertEqual([len(x) for x in manos], m.cuentas)
        self.assertGreater(trancadas, 0)


class TestRobot(unittest.TestCase):
    manoDePrueba = ["66", "64", "53", "50", "41", "22", "10"]

    def testRepartoRespetaPasesYEsUniforme(self):
        # El jugador 1 no lleva seis: quedan cuatro repartos posibles.
        rep = Repartidor(ids("61", "21", "31"),
                         [(1, 2), (0, 1, 2), (0, 1, 2)], [1, 1, 1])
        rng = random.Random(3)
        c = Counter(str(rep.repartir(rng)) for _ in range(4000))
        self.assertEqual(len(c), 4)
        for n in c.values():
            self.assertAlmostEqual(n / 4000, 0.25, delta=0.04)

    def testProbabilidadesSumanYRespetanPases(self):
        r = Robot(0, self.manoDePrueba, 1, semilla=1)
        inicial = Robot(0, self.manoDePrueba, 0).repartosPosibles()
        self.assertEqual(inicial, 399072960)  # 21! / (7! 7! 7!)
        r.registrarJugada("55")
        r.registrarPase()
        self.assertLess(r.repartosPosibles(), inicial)
        prob = r.probabilidades(300)
        self.assertEqual(len(prob), 20)
        for (a, b), fila in prob.items():
            self.assertAlmostEqual(sum(fila.values()), 1)
            if 5 in (a, b):
                self.assertEqual(fila[2], 0)
        for j, n in ((1, 6), (2, 7), (3, 7)):
            self.assertAlmostEqual(sum(p[j] for p in prob.values()), n)

    def testDeduceDeLoQueNoJugaron(self):
        """Quien sale con 1/0 probablemente no lleva fichas mejores como 5/5."""
        mano = ["66", "64", "53", "50", "41", "22", "20"]
        r = Robot(0, mano, 1, semilla=1)
        r.registrarJugada("10")
        p = r.probabilidades(4000)[(5, 5)]
        self.assertLess(p[1], 0.9 * 6 / 20)

    def testDeduccionConExtremosIguales(self):
        r = Robot(0, self.manoDePrueba, 1, mundos=5, semilla=1)
        r.registrarJugada("55")
        r.registrarJugada("54", "derecha")
        r.registrarJugada("44", "derecha")
        r.decidir()

    def testAbreObligadoConDobleSeis(self):
        r = Robot(0, self.manoDePrueba, 0, primeraMano=True)
        self.assertEqual(r.decidir().ficha, (6, 6))

    def testPasaSiNoLleva(self):
        r = Robot(0, ["66", "64", "53", "50", "41", "22", "10"], 3)
        r.registrarJugada("33")
        self.assertEqual(r.decidir().ficha, (5, 3))
        r = Robot(0, ["66", "64", "55", "50", "41", "22", "10"], 3)
        r.registrarJugada("33")
        self.assertTrue(r.decidir().pasa)

    def testRechazaLecturasImposibles(self):
        r = Robot(0, self.manoDePrueba, 3)
        with self.assertRaises(JugadaInvalida):
            r.registrarJugada("64")  # la tiene el robot
        r.registrarJugada("63")
        with self.assertRaises(JugadaInvalida):
            r.registrarPase()  # el robot sí puede jugar
        with self.assertRaises(JugadaInvalida):
            Robot(0, ["66"] * 7, 0)
        with self.assertRaises(JugadaInvalida):
            Robot(0, self.manoDePrueba, 1, primeraMano=True)  # el 6/6 lo tiene el robot

    def testGanaSiPuedeDominar(self):
        """Con una sola ficha y dos lados, cierra por capicúa o domina."""
        r = Robot(0, self.manoDePrueba, 0, mundos=20, semilla=1)
        r.mano = ids("41")
        r.mesa.cuentas[0] = 1
        r.mesa.izq, r.mesa.der = 4, 1
        r.mesa.jugadas = ids("66", "64", "61", "44", "11", "42", "21", "22",
                             "55", "54", "51", "33", "43", "31")
        r.mesa.cuentas[1:] = [5, 4, 4]
        d = r.decidir()
        self.assertEqual(d.ficha, (4, 1))
        self.assertEqual(d.opciones[0][3], 1.0)

    def testDecisionNoCambiaElEstado(self):
        r = Robot(0, self.manoDePrueba, 0, mundos=10, semilla=1)
        d = r.decidir()
        self.assertEqual((len(r.mano), r.mesa.jugadas), (7, []))
        self.assertIsNone(d.lado)
        r.registrarJugada(d.ficha)
        self.assertEqual(len(r.mano), 6)



class TestDosJugadores(unittest.TestCase):
    manoDePrueba = ["66", "64", "53", "50", "41", "22", "10"]

    def testRobarYPasar(self):
        m = Mesa(jugadores=2)
        self.assertEqual(m.pozo, 14)
        with self.assertRaises(JugadaInvalida):
            m.robar()  # el que sale no roba
        m.jugar(leerFicha("66"))
        with self.assertRaises(JugadaInvalida):
            m.pasar()  # queda pozo
        m.robar()
        self.assertEqual((m.turno, m.pozo, m.cuentas), (1, 13, [6, 8]))
        for _ in range(13):
            m.robar()
        with self.assertRaises(JugadaInvalida):
            m.robar()
        m.pasar()
        self.assertEqual((m.turno, m.bonos), (0, [0, 0]))

    def testQuienSale(self):
        self.assertEqual(quienSale([ids("33", "65"), ids("44", "10")]),
                         (1, indiceDeFicha[(4, 4)]))
        self.assertEqual(quienSale([ids("32", "65"), ids("64", "10")]),
                         (0, indiceDeFicha[(5, 6)]))

    def testRobotRoba(self):
        r = Robot(0, ["66", "64", "55", "50", "41", "22", "10"], 1, jugadores=2)
        r.registrarJugada("33")
        self.assertTrue(r.decidir().roba)
        with self.assertRaises(JugadaInvalida):
            r.registrarRobo("33")
        r.registrarRobo("20")
        self.assertTrue(r.decidir().roba)
        r.registrarRobo("30")
        self.assertEqual(r.decidir().ficha, (3, 0))

    def testDeduceDeLosRobos(self):
        r = Robot(0, self.manoDePrueba, 0, jugadores=2, semilla=1)
        self.assertEqual(r.repartosPosibles(), 116280)  # 21 sobre 7
        r.registrarJugada("66")
        for _ in range(3):
            r.registrarRobo()
        with self.assertRaises(JugadaInvalida):
            r.probabilidades()  # aún no jugó
        r.registrarJugada("63")
        prob = r.probabilidades(300)
        self.assertEqual(len(prob), 28 - 6 - 2)
        for ficha, fila in prob.items():
            if 6 in ficha:
                self.assertEqual(fila[1], 0)
        self.assertAlmostEqual(sum(p[1] for p in prob.values()), 9)
        self.assertAlmostEqual(sum(p["pozo"] for p in prob.values()), 11)

    def testElRepartoRealSiempreEsPosible(self):
        """En partidas al azar, lo deducido nunca descarta la verdad, y los
        repartos imaginados son coherentes con todo lo observado."""
        rng = random.Random(5)
        conRobo = 0
        for partida in range(300):
            fichas = list(range(28))
            rng.shuffle(fichas)
            manos, pozo = [fichas[:7], fichas[7:14]], fichas[14:]
            primera = partida % 2 == 0
            sale, ficha = quienSale(manos) if primera else (rng.randrange(2), 27)
            m = Mesa(sale, primera, jugadores=2, fichaSalida=ficha)
            r = Robot(0, [todasLasFichas[f] for f in manos[0]], sale, primera,
                      jugadores=2, fichaSalida=todasLasFichas[ficha], semilla=partida)
            while not m.terminada:
                j = m.turno
                if j == 0:
                    rep = r._repartidor()
                    permitidos = dict(zip(rep.fichas, rep.permitidos))
                    for f in manos[1]:
                        self.assertTrue(any(g <= len(r.lotes)
                                            for g in permitidos[f]))
                    for f in pozo:
                        self.assertIn(len(r.lotes) + 1, permitidos[f])
                    x = r._repartir(rep)
                    self.assertEqual((len(x.manos[1]), len(x.pozo)),
                                     (len(manos[1]), len(pozo)))
                    self.assertFalse(
                        any(r.mesa.noTiene[1] & (1 << n)
                            for f in x.manos[1] for n in todasLasFichas[f])
                        and not r.lotes)
                    conRobo += bool(r.lotes)
                legales = m.legales(manos[j])
                if legales:
                    f, lado = rng.choice(legales)
                    manos[j].remove(f)
                    m.jugar(f, lado)
                    r.registrarJugada(todasLasFichas[f], ("izquierda", "derecha")[lado])
                elif m.pozo:
                    manos[j].append(pozo.pop())
                    m.robar()
                    r.registrarRobo(todasLasFichas[manos[j][-1]] if j == 0 else None)
                else:
                    m.pasar()
                    r.registrarPase()
                self.assertEqual([len(x) for x in manos], m.cuentas)
                self.assertEqual(m.cuentas, r.mesa.cuentas)
            if m.trancada:
                self.assertFalse(any(m.legales(x) for x in manos))
        self.assertGreater(conRobo, 100)

    def testDeduccionCoincideConLaFrecuenciaReal(self):
        """Compara lo deducido con barajar millones de veces la misma historia:
        aquí, sale el robot con 6/6, el rival roba 1 que no sirve y juega 6/3."""
        r = Robot(0, self.manoDePrueba, 0, jugadores=2, semilla=2, inferir=False)
        r.registrarJugada("66")
        r.registrarRobo()
        r.registrarRobo()
        r.registrarJugada("63")
        p = r.probabilidades(6000)
        rng = random.Random(9)
        otras = [f for f in range(28) if f not in ids(*self.manoDePrueba)]
        n = tiene = 0
        while n < 1500:
            rng.shuffle(otras)
            if otras[8] == indiceDeFicha[(3, 6)] and \
                    not any(6 in todasLasFichas[f] for f in otras[:8]):
                n += 1
                tiene += indiceDeFicha[(5, 5)] in otras[:8]
        self.assertAlmostEqual(p[(5, 5)][1], tiene / n, delta=0.05)


if __name__ == "__main__":
    unittest.main()

"""Pruebas de la página web:  python -m unittest"""
import json
import threading
import time
import unittest
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from web import Simulacion, crear_servidor


class TestSimulacion(unittest.TestCase):
    def test_manos_completas(self):
        for n in (4, 2):
            for _ in range(3):
                s = Simulacion(n, tiempo=0.001, pausa=0)
                self.assertEqual(s.estado()["mano"], [])
                s.jugar()
                while s.activa.is_set():
                    s.avanzar()
                    e = s.estado()
                    json.dumps(e)
                    self.assertEqual(len(e["mano"]), e["jugadores"][0]["fichas"])
                    self.assertEqual(
                        len(e["cadena"]) + e["pozo"]
                        + sum(j["fichas"] for j in e["jugadores"]), 28)
                    self.assertEqual(tuple(sorted(e["cadena"][e["inicio"]])),
                                     tuple(sorted(s.robots[0].mesa.cadena[e["inicio"]])))
                self.assertIn("Gana la mano", s.estado()["mensaje"])
                s.jugar()  # reparte otra
                self.assertEqual(s.estado()["cadena"], [])

    def test_detener_y_seguir(self):
        s = Simulacion(4, tiempo=0.001, pausa=0.01)
        threading.Thread(target=s.ejecutar, daemon=True).start()
        s.jugar()
        time.sleep(0.05)
        s.detener()
        antes = s.estado()["cadena"][:]
        time.sleep(0.2)
        self.assertEqual(s.estado()["cadena"], antes)
        self.assertFalse(s.estado()["corriendo"])
        s.jugar()
        time.sleep(0.2)
        self.assertGreater(len(s.estado()["cadena"]), len(antes))
        s.detener()


class TestServidor(unittest.TestCase):
    def setUp(self):
        self.partida = Simulacion(4, tiempo=0.001, pausa=0)
        self.servidor = crear_servidor(self.partida, 0)
        self.url = f"http://localhost:{self.servidor.server_port}"
        threading.Thread(target=self.servidor.serve_forever, daemon=True).start()

    def tearDown(self):
        self.servidor.shutdown()
        self.servidor.server_close()

    def test_rutas(self):
        with urlopen(self.url + "/") as r:
            self.assertIn("Vista de la cámara", r.read().decode())
        with urlopen(Request(self.url + "/jugar", method="POST")) as r:
            self.assertTrue(json.load(r)["corriendo"])
        with urlopen(Request(self.url + "/detener", method="POST")) as r:
            self.assertFalse(json.load(r)["corriendo"])

    def test_rechaza_otras_paginas(self):
        with self.assertRaises(HTTPError) as c:
            urlopen(Request(self.url + "/jugar", method="POST",
                            headers={"Origin": "http://otra.com"}))
        self.assertEqual(c.exception.code, 403)
        c.exception.close()
        self.assertFalse(self.partida.activa.is_set())


if __name__ == "__main__":
    unittest.main()

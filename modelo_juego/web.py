"""Página web del robot: cámara, fichas a jugar y fichas jugadas.

    python web.py                 4 jugadores
    python web.py --jugadores 2   2 jugadores, robando del pozo

Abre http://localhost:8000 en el navegador. Solo se puede abrir desde esta
computadora. Para cerrarla, pulsa Ctrl+C en la consola.

Por ahora la partida es una SIMULACIÓN: el programa reparte y el modelo juega
todos los puestos. La página solo muestra lo que sabe el robot del puesto 0,
así que cuando la cámara reconozca fichas bastará con sustituir `Simulacion`
por una clase que le informe las jugadas reales a ese robot.
"""
import argparse
import json
import random
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from jugador import Robot
from reglas import todasLasFichas, nombresDeLado, Mesa, leerFicha, quienSale, texto

archivoPagina = Path(__file__).with_name("pagina.html")
nombresDeJugadores = {4: ["Robot", "Rival 1", "Compañero", "Rival 2"],
                      2: ["Robot", "Rival"]}


class Simulacion:
    """Una mano que avanza sola en un hilo y se puede detener y seguir."""

    def __init__(self, jugadores=4, tiempo=2.0, pausa=1.2):
        self.n = jugadores
        self.nombres = nombresDeJugadores[jugadores]
        self.tiempo = tiempo  # segundos que piensa el modelo
        self.pausa = pausa  # segundos entre jugadas, para poder seguirlas
        self.candado = threading.Lock()
        self.activa = threading.Event()  # encendido mientras se juega
        self.robots = []
        self.mesa = None
        self.recomendada = None
        self.mensaje = "Pulsa Jugar para empezar."

    # --- Botones

    def jugar(self):
        """Empieza una mano, o sigue la que estaba detenida."""
        with self.candado:
            if self.mesa is None or self.mesa.terminada:
                self._repartir()
            elif not self.activa.is_set():
                self.mensaje = "La mano continúa."
            self.activa.set()

    def detener(self):
        """Congela la mano tal como está."""
        with self.candado:
            if self.activa.is_set():
                self.activa.clear()
                self.mensaje = "Detenido. Pulsa Jugar para continuar."

    # --- Partida

    def _repartir(self):
        fichas = list(range(28))
        random.shuffle(fichas)
        self.manos = [fichas[i * 7:i * 7 + 7] for i in range(self.n)]
        self.pozo = fichas[7 * self.n:]
        sale, ficha = quienSale(self.manos)
        self.mesa = Mesa(sale, True, jugadores=self.n, fichaSalida=ficha)
        self.robots = [
            Robot(j, [todasLasFichas[f] for f in mano], sale, True, tiempo=self.tiempo,
                  jugadores=self.n, fichaSalida=todasLasFichas[ficha])
            for j, mano in enumerate(self.manos)]
        self.recomendada = None
        self.mensaje = f"Nueva mano. Sale {self.nombres[sale]} con {texto(ficha)}."

    def ejecutar(self):
        """Bucle del hilo de la partida."""
        while True:
            self.activa.wait()
            self.avanzar()

    def avanzar(self):
        """Decide y hace una jugada. Si se detiene a mitad, espera."""
        robot = self.robots[self.mesa.turno]
        decision = robot.decidir()  # fuera del candado: puede tardar
        with self.candado:
            if robot.puesto == 0:
                self.recomendada = decision
        self._esperar(self.pausa)
        while True:
            self.activa.wait()
            with self.candado:
                # Pudo detenerse justo ahora; en ese caso no se juega.
                if self.activa.is_set():
                    self._aplicar(robot.puesto, decision)
                    return

    def _esperar(self, segundos):
        if segundos:
            threading.Event().wait(segundos)

    def _aplicar(self, j, d):
        nombre = self.nombres[j]
        self.recomendada = None
        if d.roba:
            f = self.pozo.pop()
            self.manos[j].append(f)
            self.mesa.robar()
            for r in self.robots:
                r.registrarRobo(todasLasFichas[f] if r.puesto == j else None)
            self.mensaje = f"{nombre} roba una ficha."
        elif d.pasa:
            self.mesa.pasar()
            for r in self.robots:
                r.registrarPase()
            self.mensaje = f"{nombre} pasa."
        else:
            f = leerFicha(d.ficha)
            lado = d.lado or "izquierda"
            self.mesa.jugar(f, nombresDeLado.index(lado))
            self.manos[j].remove(f)
            for r in self.robots:
                r.registrarJugada(d.ficha, lado)
            self.mensaje = (f"{nombre} juega {texto(f)}"
                            + (f" por la {d.lado}." if d.lado else "."))
        if self.mesa.terminada:
            self.activa.clear()
            ganador = self.mesa.ganador(self.manos)
            bando, puntos = self.mesa.resultado(self.manos)
            como = ("Juego trancado. " if self.mesa.trancada
                    else "¡Capicúa! " if self.mesa.capicua else "")
            self.mensaje = (f"{como}Gana la mano {self.nombres[ganador]}: "
                            f"{puntos[bando]} puntos.")

    # --- Lo que ve la página

    def estado(self):
        with self.candado:
            base = {"corriendo": self.activa.is_set(), "mensaje": self.mensaje}
            if not self.robots:
                return base | {"mano": [], "cadena": [], "inicio": 0,
                               "jugadores": [], "pozo": 0, "ultima": None}
            robot = self.robots[0]
            mesa = robot.mesa
            lados = {}
            if not mesa.terminada:
                for f, lado in mesa.legales(robot.mano):
                    lados.setdefault(f, []).append(nombresDeLado[lado])
            elegida = self.recomendada and self.recomendada.ficha
            elegida = leerFicha(elegida) if elegida else None
            # Posición en la cadena de la ficha con la que se salió.
            inicio = 0
            if mesa.jugadas:
                salida = todasLasFichas[mesa.jugadas[0]]
                inicio = [tuple(sorted(c)) for c in mesa.cadena].index(salida)
            return base | {
                "mano": [{"ficha": todasLasFichas[f][::-1], "lados": lados.get(f, []),
                          "elegida": f == elegida} for f in sorted(robot.mano)],
                "cadena": list(mesa.cadena),
                "inicio": inicio,
                "ultima": todasLasFichas[mesa.jugadas[-1]] if mesa.jugadas else None,
                "jugadores": [
                    {"nombre": nombre, "fichas": mesa.cuentas[j],
                     "turno": j == mesa.turno and not mesa.terminada}
                    for j, nombre in enumerate(self.nombres)],
                "pozo": mesa.pozo,
            }


def crearServidor(partida, puerto):
    class Peticion(BaseHTTPRequestHandler):
        def do_GET(self):
            if not self._esLocal():
                return
            if self.path == "/":
                self._responder(archivoPagina.read_bytes(), "text/html; charset=utf-8")
            elif self.path == "/estado":
                self._json(partida.estado())
            else:
                self.send_error(404)

        def do_POST(self):
            if not self._esLocal():
                return
            if self.path == "/jugar":
                partida.jugar()
            elif self.path == "/detener":
                partida.detener()
            else:
                self.send_error(404)
                return
            self._json(partida.estado())

        def _esLocal(self):
            """Impide que otra página abierta en el navegador use los botones."""
            permitidos = {f"{h}:{self.server.server_port}"
                          for h in ("localhost", "127.0.0.1")}
            origen = self.headers.get("Origin")
            if self.headers.get("Host") in permitidos and (
                    origen is None or origen.removeprefix("http://") in permitidos):
                return True
            self.send_error(403)
            return False

        def _json(self, datos):
            self._responder(json.dumps(datos).encode(), "application/json")

        def _responder(self, cuerpo, tipo):
            self.send_response(200)
            self.send_header("Content-Type", tipo)
            self.send_header("Content-Length", str(len(cuerpo)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(cuerpo)

        def log_message(self, *args):
            pass  # la página consulta el estado varias veces por segundo

    class Servidor(ThreadingHTTPServer):
        # En Windows, reutilizar la dirección dejaría abrir dos a la vez.
        allow_reuse_address = False
        daemon_threads = True

    return Servidor(("127.0.0.1", puerto), Peticion)


def main():
    ap = argparse.ArgumentParser(description="Página web del robot de dominó")
    ap.add_argument("--jugadores", type=int, choices=(2, 4), default=4)
    ap.add_argument("--puerto", type=int, default=8000)
    ap.add_argument("--sin-navegador", dest="sinNavegador", action="store_true",
                    help="no abrir el navegador automáticamente")
    args = ap.parse_args()
    partida = Simulacion(args.jugadores)
    try:
        servidor = crearServidor(partida, args.puerto)
    except OSError:
        raise SystemExit(f"El puerto {args.puerto} está ocupado. ¿Ya está abierta "
                         f"la página? Prueba con --puerto {args.puerto + 1}")
    threading.Thread(target=partida.ejecutar, daemon=True).start()
    direccion = f"http://localhost:{args.puerto}"
    print(f"Página abierta en {direccion}  (Ctrl+C para cerrar)", flush=True)
    if not args.sinNavegador:
        webbrowser.open(direccion)
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        print("Página cerrada.")


if __name__ == "__main__":
    main()

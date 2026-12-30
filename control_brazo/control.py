"""Mueve el brazo a mano y guarda las 7 posiciones donde van las fichas.

    pip install pyserial
    python control.py
"""
import json
import math
import threading
import time
import tkinter as tk
from pathlib import Path
from tkinter import messagebox, ttk

import serial
from serial.tools import list_ports

archivoFichas = Path(__file__).with_name("fichas.json")
cantidadFichas = 7
alturaSegura = 40  # mm por encima de la ficha al llegar
alcance = 239  # del hombro a la muñeca con el brazo casi estirado (150 + 90)
gripperBajoHombro = 48.07  # largo del gripper menos la altura del hombro (145.44 - 97.37)

nombresCoordenadas = ["X", "Y", "Z"]
incrementos = ["0.5", "1", "2", "5", "10", "20"]
incrementosMuneca = ["1", "5", "10", "15", "45", "90"]  # grados enteros, por ser un servo


class ErrorBrazo(Exception):
    pass


def acercarAlBrazo(x, y, z):
    """Si a esa altura el brazo no llega, da el punto más cercano en la misma dirección."""
    distancia = math.hypot(x, y)
    maxima = math.sqrt(max(alcance ** 2 - (z + gripperBajoHombro) ** 2, 0))
    if distancia <= maxima:
        return x, y, z
    return x * maxima / distancia, y * maxima / distancia, z


class Brazo:
    """Envía comandos al Arduino y espera su respuesta."""

    def __init__(self):
        self.puerto = None
        self.parado = False
        self.candado = threading.Lock()

    def conectar(self, nombre):
        self.desconectar()
        puerto = serial.Serial(baudrate=115200, timeout=0.5, write_timeout=2)
        puerto.port = nombre
        puerto.dtr = False  # para que el Arduino no se reinicie al conectar
        puerto.rts = False
        puerto.open()
        self.puerto = puerto
        time.sleep(2.5)
        try:
            self.enviar("donde", espera=5)
        except ErrorBrazo as error:
            if "cero" not in str(error):  # es normal que todavía falte el home
                self.desconectar()
                raise

    def desconectar(self):
        if self.puerto:
            self.puerto.close()
        self.puerto = None

    def enviar(self, comando, espera=180):
        """Devuelve las líneas que respondió el Arduino antes de LISTO."""
        if not self.puerto:
            raise ErrorBrazo("no hay conexión con el Arduino")
        with self.candado:
            if self.parado:
                raise ErrorBrazo("detenido")
            self.puerto.reset_input_buffer()
            self.puerto.write(f"{comando}\n".encode())

        lineas = []
        limite = time.time() + espera
        while time.time() < limite:
            linea = self.puerto.readline().decode(errors="replace").strip()
            if linea == "LISTO":
                return lineas
            if linea.startswith("ERROR"):
                raise ErrorBrazo(linea.removeprefix("ERROR:").strip())
            if linea:
                lineas.append(linea)
        raise ErrorBrazo("el Arduino no respondió")

    def parar(self):
        with self.candado:
            self.parado = True
            if self.puerto:
                self.puerto.write(b"parar\n")

    def posicion(self):
        """Devuelve [x, y, z, giro]. El giro es el de la muñeca respecto al brazo."""
        return [float(n) for n in self.enviar("donde", espera=5)[-1].split()]

    def ir(self, x, y, z):
        self.enviar(f"{x:.2f} {y:.2f} {z:.2f}")

    def girar(self, grados):
        self.enviar(f"girar {grados:.0f}")

    def irAFicha(self, ficha):
        """Sube, se pone encima de la ficha, gira la muñeca y baja. No mueve los dedos."""
        x, y, z, giro = (ficha[k] for k in ("x", "y", "z", "giro"))
        arriba = z + alturaSegura
        actual = self.posicion()
        if actual[2] < arriba:
            self.ir(*acercarAlBrazo(actual[0], actual[1], arriba))
        self.ir(*acercarAlBrazo(x, y, arriba))
        self.girar(giro)
        self.ir(x, y, z)
        return [x, y, z, giro]


def leerFichas():
    if archivoFichas.exists():
        return json.loads(archivoFichas.read_text(encoding="utf-8"))
    return {}


def guardarFichas(fichas):
    archivoFichas.write_text(json.dumps(fichas, indent=2, sort_keys=True), encoding="utf-8")


class Ventana(tk.Tk):
    titulo = "Control del brazo"
    unidad = "mm"

    def __init__(self, brazo):
        super().__init__()
        self.title(self.titulo)
        self.resizable(False, False)
        self.brazo = brazo
        self.fichas = leerFichas()
        self.punto = None  # donde está el brazo, None si falta el home
        self.objetivo = None  # el último punto pedido, sin redondeos del motor
        self.trabajo = None

        self.estado = tk.StringVar(value="Elige el puerto y conecta.")
        self.coordenadas = tk.StringVar()
        self.incremento = tk.StringVar(value="5")
        self.incrementoMuneca = tk.StringVar(value="5")

        self.crearConexion()
        self.crearPosicion()
        self.crearMovimientos()
        self.crearFichas()
        ttk.Label(self, textvariable=self.estado, padding=8, wraplength=640).grid(
            row=4, column=0, columnspan=2, sticky="w")

        self.mostrarPosicion()
        self.protocol("WM_DELETE_WINDOW", self.cerrar)

    # --- Partes de la ventana

    def crearConexion(self):
        marco = ttk.Frame(self, padding=8)
        marco.grid(row=0, column=0, columnspan=2, sticky="ew")
        self.puertos = ttk.Combobox(marco, width=12)
        self.puertos.pack(side="left")
        self.buscarPuertos()
        ttk.Button(marco, text="Buscar", command=self.buscarPuertos).pack(side="left", padx=4)
        ttk.Button(marco, text="Conectar", command=self.conectar).pack(side="left")
        ttk.Button(marco, text="Desconectar", command=self.desconectar).pack(side="left", padx=4)
        tk.Button(marco, text="PARAR", bg="#c62828", fg="white", width=14,
                  font=("Segoe UI", 12, "bold"), command=self.brazo.parar).pack(side="right")

    def crearPosicion(self):
        marco = ttk.LabelFrame(self, text="Posición", padding=8)
        marco.grid(row=1, column=0, columnspan=2, sticky="ew", padx=8)
        ttk.Label(marco, textvariable=self.coordenadas, font=("Consolas", 16)).pack(anchor="w")

    def crearMovimientos(self):
        marco = ttk.LabelFrame(self, text="Mover", padding=8)
        marco.grid(row=2, column=0, sticky="n", padx=8, pady=8)
        pasos = self.crearIncremento(marco, f"Paso ({self.unidad})", incrementos, self.incremento)
        pasos.pack(anchor="w")
        ttk.Entry(pasos, textvariable=self.incremento, width=6).pack(side="left", padx=(6, 0))

        flechas = ttk.Frame(marco)
        flechas.pack(pady=10)
        self.crearFlechas(flechas)

        muneca = ttk.LabelFrame(marco, text="Muñeca", padding=8)
        muneca.pack(fill="x", pady=(0, 8))
        self.crearIncremento(muneca, "Paso (grados)", incrementosMuneca, self.incrementoMuneca).pack(anchor="w")
        giros = ttk.Frame(muneca)
        giros.pack(pady=(8, 0))
        self.crearFlecha(giros, "↺\nG−", lambda: self.girar(-1)).pack(side="left", padx=2)
        self.crearFlecha(giros, "↻\nG+", lambda: self.girar(1)).pack(side="left", padx=2)

        self.crearFila(marco, "Home", ("Hacer home", "cero"), ("Volver al home", "inicio"))
        self.crearFila(marco, "Motores", ("Poner duros", "activar"), ("Soltar", "soltar"))
        self.crearFila(marco, "Dedos", ("Abrir", "abrir"), ("Cerrar", "cerrar"), ("Agarrar", "agarrar"))

    def crearFlechas(self, padre):
        self.crearCruceta(padre).pack(side="left")
        self.crearColumna(padre, "Z", 2, "▲\nZ+", "▼\nZ−").pack(side="left", padx=(20, 0))

    def crearIncremento(self, padre, texto, valores, variable):
        marco = ttk.Frame(padre)
        ttk.Label(marco, text=texto, width=14).pack(side="left", padx=(0, 6))
        for valor in valores:
            tk.Radiobutton(marco, text=valor, value=valor, variable=variable, indicatoron=False,
                           width=4, selectcolor="#90caf9").pack(side="left")
        return marco

    def crearFlecha(self, padre, texto, accion):
        return tk.Button(padre, text=texto, width=5, height=2, bg="#e3f2fd", activebackground="#90caf9",
                         font=("Segoe UI", 12, "bold"), command=accion)

    def crearCruceta(self, padre):
        """X y Y como se ven desde arriba, con el brazo en home apuntando hacia arriba (Y+)."""
        marco = ttk.Frame(padre)
        self.crearFlecha(marco, "▲\nY+", lambda: self.mover(1, 1)).grid(row=0, column=1, padx=2, pady=2)
        self.crearFlecha(marco, "◀\nX+", lambda: self.mover(0, 1)).grid(row=1, column=0, padx=2, pady=2)
        ttk.Label(marco, text="XY", font=("Segoe UI", 12, "bold")).grid(row=1, column=1)
        self.crearFlecha(marco, "▶\nX−", lambda: self.mover(0, -1)).grid(row=1, column=2, padx=2, pady=2)
        self.crearFlecha(marco, "▼\nY−", lambda: self.mover(1, -1)).grid(row=2, column=1, padx=2, pady=2)
        return marco

    def crearColumna(self, padre, nombre, i, mas, menos):
        marco = ttk.Frame(padre)
        self.crearFlecha(marco, mas, lambda: self.mover(i, 1)).pack(pady=2)
        ttk.Label(marco, text=nombre, font=("Segoe UI", 12, "bold")).pack(pady=16)
        self.crearFlecha(marco, menos, lambda: self.mover(i, -1)).pack(pady=2)
        return marco

    def crearFila(self, padre, nombre, *botones):
        marco = ttk.Frame(padre)
        marco.pack(anchor="w", pady=2)
        ttk.Label(marco, text=nombre, width=9).pack(side="left")
        for texto, comando in botones:
            ttk.Button(marco, text=texto, width=15,
                       command=lambda t=texto, c=comando: self.comando(t, c)).pack(side="left", padx=2)

    def crearFichas(self):
        marco = ttk.LabelFrame(self, text="Posiciones de las fichas", padding=8)
        marco.grid(row=2, column=1, sticky="n", padx=(0, 8), pady=8)
        ttk.Label(marco, text="x, y, z, giro").grid(row=0, column=1, sticky="w", padx=4)

        self.guardados = {}
        for n in range(1, cantidadFichas + 1):
            clave = str(n)
            self.guardados[clave] = tk.StringVar(value="sin guardar")
            ttk.Label(marco, text=clave).grid(row=n, column=0)
            ttk.Label(marco, textvariable=self.guardados[clave], width=30).grid(row=n, column=1, padx=4)
            ttk.Button(marco, text="Guardar", command=lambda c=clave: self.guardar(c)).grid(row=n, column=2, pady=2)
            ttk.Button(marco, text="Ir", width=5, command=lambda c=clave: self.irAFicha(c)).grid(row=n, column=3)

        ttk.Label(marco, text="Guardar anota la posición actual del brazo.").grid(
            row=cantidadFichas + 1, column=0, columnspan=4, sticky="w", pady=(6, 0))
        self.mostrarFichas()

    # --- Movimiento. Se hace en otro hilo para que PARAR siempre responda

    def hacer(self, nombre, accion):
        if self.trabajo:
            return
        self.estado.set(f"{nombre}...")
        self.brazo.parado = False
        resultado = {}

        def trabajar():
            try:
                resultado["objetivo"] = accion()
                resultado["texto"] = f"{nombre}: listo."
            except (ErrorBrazo, serial.SerialException) as error:
                resultado["texto"] = f"{nombre}: {error}."
            try:
                self.brazo.parado = False
                resultado["punto"] = self.brazo.posicion()
            except (ErrorBrazo, serial.SerialException, ValueError, IndexError):
                pass  # sin home no hay posición

        self.trabajo = threading.Thread(target=trabajar, daemon=True)
        self.trabajo.start()
        self.after(50, self.revisar, resultado)

    def revisar(self, resultado):
        if self.trabajo.is_alive():
            self.after(50, self.revisar, resultado)
            return
        self.trabajo = None
        self.punto = resultado.get("punto")
        self.objetivo = resultado.get("objetivo")
        if self.punto and not self.objetivo:
            self.objetivo = self.punto[:]
        self.estado.set(resultado["texto"])
        self.mostrarPosicion()

    def leerIncremento(self):
        try:
            valor = float(self.incremento.get().replace(",", "."))
        except ValueError:
            valor = 0
        if not 0 < valor <= 90:
            self.estado.set("El incremento debe ser un número entre 0 y 90.")
            return None
        return valor

    def mover(self, i, signo):
        incremento = self.leerIncremento()
        if not incremento:
            return
        if not self.punto:
            self.estado.set("Primero haz home.")
            return
        destino = self.objetivo[:]
        destino[i] += signo * incremento

        def accion():
            self.brazo.ir(*destino[:3])
            return destino

        self.hacer(f"Mover {nombresCoordenadas[i]}", accion)

    def girar(self, signo):
        if not self.punto:
            self.estado.set("Primero haz home.")
            return
        x, y, z, giro = self.objetivo
        # La muñeca solo puede girar de 0 a 180 grados
        giro = min(max(giro + signo * int(self.incrementoMuneca.get()), 0), 180)

        def accion():
            self.brazo.girar(giro)
            return [x, y, z, giro]

        self.hacer("Girar muñeca", accion)

    def comando(self, nombre, comando):
        if self.trabajo:
            return
        if comando == "soltar" and not messagebox.askokcancel(
                "Soltar los motores", "El brazo puede caerse: sostenlo antes de continuar.\n"
                "Después habrá que hacer home otra vez."):
            return
        # Los dedos no cambian el punto; el home sí
        objetivo = None if comando in ("cero", "inicio") else self.objetivo

        def accion():
            self.brazo.enviar(comando)
            return objetivo

        self.hacer(nombre, accion)

    # --- Fichas

    def guardar(self, clave):
        if self.trabajo:
            return
        if not self.punto:
            self.estado.set("Primero haz home y lleva los dedos a la ficha.")
            return
        if clave in self.fichas and not messagebox.askyesno(
                "Reemplazar", f"La posición {clave} ya está guardada. ¿Reemplazarla?"):
            return
        x, y, z, giro = self.objetivo
        self.fichas[clave] = {"x": x, "y": y, "z": z, "giro": giro}
        guardarFichas(self.fichas)
        self.mostrarFichas()
        self.estado.set(f"Posición {clave} guardada en {archivoFichas.name}.")

    def irAFicha(self, clave):
        if clave not in self.fichas:
            self.estado.set(f"La posición {clave} todavía no está guardada.")
            return
        ficha = self.fichas[clave]
        self.hacer(f"Ir a la posición {clave}", lambda: self.brazo.irAFicha(ficha))

    # --- Lo que se ve

    def mostrarPosicion(self):
        if self.punto:
            x, y, z, giro = self.punto
            self.coordenadas.set(f"x {x:7.2f}   y {y:7.2f}   z {z:7.2f}   giro {giro:6.2f}")
        elif self.brazo.puerto:
            self.coordenadas.set("Sin posición: falta hacer home")
        else:
            self.coordenadas.set("Sin conexión")

    def mostrarFichas(self):
        for clave, ficha in self.fichas.items():
            self.guardados[clave].set("{x:.1f}, {y:.1f}, {z:.1f}, {giro:.1f}".format(**ficha))

    def buscarPuertos(self):
        nombres = [p.device for p in list_ports.comports()]
        self.puertos["values"] = nombres
        if nombres and self.puertos.get() not in nombres:
            self.puertos.set(nombres[0])

    def conectar(self):
        nombre = self.puertos.get()
        if nombre:
            self.hacer(f"Conectar a {nombre}", lambda: self.brazo.conectar(nombre))

    def desconectar(self):
        self.hacer("Desconectar", self.brazo.desconectar)

    def cerrar(self):
        if self.trabajo:
            self.brazo.parar()
        self.destroy()


if __name__ == "__main__":
    Ventana(Brazo()).mainloop()

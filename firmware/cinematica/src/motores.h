#pragma once
#include "cinematica.h"

void prepararMotores();
void activarMotores();
void soltarMotores();

void hacerCero();
bool tieneCero();

bool moverBrazo(Angulos destino);
Angulos dondeEstaElBrazo();

void abrirDedos();
void cerrarDedos();
void agarrarFicha();

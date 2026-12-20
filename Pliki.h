// funkcje do operacji na plikach
#ifndef PLIKI_H_INCLUDED
#define PLIKI_H_INCLUDED

#include <stdio.h>
#include <math.h>
#include <fstream>
#include <iostream>
#include <SDL2/SDL.h>
#include "Kwantyzacja.h"

void zapiszPlik6(const QuantizationResult& obraz, Uint8 tryb, Uint8 dithering, const char* nazwaPliku);
bool odczytajPlik6(const char* nazwaPliku, QuantizationResult& obraz, Uint8& tryb, Uint8& dithering);

#endif // PLIKI_H_INCLUDED
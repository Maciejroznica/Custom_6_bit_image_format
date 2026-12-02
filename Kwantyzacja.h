//
// Created by Maciej Styczeń on 02/12/2026.
//

#ifndef CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H
#define CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H

#endif //CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H

#pragma once
#include <vector>
#include <SDL2/SDL.h>

enum class TrybKoloru {
    NarzuconyKolor,
    NarzuconaSzarosc,
    DedykowanyKolor,
    DedykowanaSzarosc,
};

struct ObrazRGB {
    int szerokosc;
    int wysokosc;
    std::vector<SDL_Color> piksele;
};

struct WynikKwantyzacji {
    int szerokosc;
    int wysokosc;
    TrybKoloru tryb;
    std::vector<Uint8> piksele6bit; //wartosci w zakresie 0-63
    SDL_Color paleta[64];//tylko dla trybow z dedykowana paleta
    bool maPalete;
};

WynikKwantyzacji kwantyzuj(const ObrazRGB& obraz, TrybKoloru tryb, bool dithering);
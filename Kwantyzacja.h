//
// Created by Maciej Styczeń on 02/12/2026.
//

#ifndef CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H
#define CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H

#endif //CUSTOM_6_BIT_IMAGE_FORMAT_KWANTYZACJA_H

#pragma once
#include <vector>
#include <SDL2/SDL.h>

enum class ColorMode {
    ImposedColor,       //paleta kolorowa narzucona
    ImposedGrayscale,   //skala szarości narzucona
    DedicatedColor,     //paleta kolorowa dedykowana
    DedicatedGrayscale  //skala szarości dedykowana
};

struct ImageRGB {
    int width;                      //szerokość wczytanego obrazu w pikselach
    int height;                     //wysokość wczytanego obrazu w pikselach
    std::vector<SDL_Color> pixels;  //tablica pikseli 24-bitowych
};

struct QuantizationResult {
    int width;                       //szerokość przetworzonego obrazu
    int height;                      //wysokość przetworzonego obrazu
    ColorMode mode;                  //wybrany tryb koloru do zapisu w nagłówku pliku
    std::vector<Uint8> pixels6bit;   //wartości 6-bitowe (0-63) lub indeksy do palety
    std::vector<SDL_Color> palette;  //wygenerowana paleta 64 barw (dla trybów dedykowanych)
};

//Konwersje narzucone
Uint8 from24Kto6K(SDL_Color color);
Uint8 from24Kto6Kbayer(SDL_Color color, int x, int y);
SDL_Color from6Kto24K(Uint8 color6bit);

Uint8 from24Kto6S(SDL_Color color);
SDL_Color from6Sto24K(Uint8 gray6bit);
Uint8 from24Kto6Sbayer(SDL_Color color, int x, int y);

//Palety dedykowane
std::vector<SDL_Color> generateDedicatedColorPalette(const ImageRGB& image);
std::vector<SDL_Color> generateDedicatedGrayPalette(const ImageRGB& image);
Uint8 findNearestColor(SDL_Color color, const std::vector<SDL_Color>& palette);
Uint8 findNearestGray(Uint8 grayValue, const std::vector<SDL_Color>& palette);


//rozpraszanie bledu
std::vector<Uint8> applyFloydSteinbergColor(const ImageRGB& image, const std::vector<SDL_Color>& palette);
std::vector<Uint8> applyFloydSteinbergGray(const ImageRGB& image, const std::vector<SDL_Color>& palette);

//funkcja przeksztalca obraz rgb do 6-bit
QuantizationResult quantize(const ImageRGB& image, ColorMode mode, bool dithering);


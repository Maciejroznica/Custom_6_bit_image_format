#include <iostream>
#include <cstring>
#include <string>
#include <limits>
#include "Kwantyzacja.h"
#include "Pliki.h"

// Wczytanie pliku BMP do struktury ImageRGB
ImageRGB loadBMP(const char* path) {
    SDL_Surface* surface = SDL_LoadBMP(path); // wczytanie obrazka z dysku
    ImageRGB img;
    if (!surface) {
        std::cout << "Blad: nie mozna wczytac pliku BMP '" << path
                  << "' (" << SDL_GetError() << ")!\n";
        return img; // zwrócenie pustej struktury (width = 0, height = 0)
    }

    img.width = surface->w;
    img.height = surface->h;
    img.pixels.resize(static_cast<size_t>(img.width) * img.height);

    SDL_LockSurface(surface);
    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {
            Uint8* p = static_cast<Uint8*>(surface->pixels)
                       + y * surface->pitch
                       + x * surface->format->BytesPerPixel;
            Uint32 pixel = 0;
            std::memcpy(&pixel, p, surface->format->BytesPerPixel);

            SDL_Color color;
            SDL_GetRGB(pixel, surface->format, &color.r, &color.g, &color.b);
            color.a = 255;
            img.pixels[static_cast<size_t>(y) * img.width + x] = color;
        }
    }
    SDL_UnlockSurface(surface);
    SDL_FreeSurface(surface);
    return img;
}

// Dekodowanie QuantizationResult z powrotem do pliku BMP
bool saveQuantizedToBMP(const QuantizationResult& res, const char* path) {
    if (res.width <= 0 || res.height <= 0 || res.pixels6bit.empty()) {
        std::cout << "Blad: brak poprawnych danych obrazu do zapisu BMP!\n";
        return false;
    }

    SDL_Surface* surface = SDL_CreateRGBSurface(0, res.width, res.height, 24, 0, 0, 0, 0);
    if (!surface) {
        std::cout << "Blad: nie mozna utworzyc powierzchni SDL (" << SDL_GetError() << ")!\n";
        return false;
    }

    SDL_LockSurface(surface);
    for (int y = 0; y < res.height; y++) {
        for (int x = 0; x < res.width; x++) {
            size_t idx = static_cast<size_t>(y) * res.width + x;
            Uint8 val6bit = res.pixels6bit[idx];
            SDL_Color color = {0, 0, 0, 255};

            if (res.mode == ColorMode::ImposedColor) {
                color = from6Kto24K(val6bit);
            } else if (res.mode == ColorMode::ImposedGrayscale) {
                color = from6Sto24K(val6bit);
            } else if (val6bit < res.palette.size()) {
                color = res.palette[val6bit];
            }

            Uint32 mapped = SDL_MapRGB(surface->format, color.r, color.g, color.b);
            Uint8* p = static_cast<Uint8*>(surface->pixels)
                       + y * surface->pitch
                       + x * surface->format->BytesPerPixel;
            std::memcpy(p, &mapped, surface->format->BytesPerPixel);
        }
    }
    SDL_UnlockSurface(surface);

    bool ok = (SDL_SaveBMP(surface, path) == 0);
    if (!ok) {
        std::cout << "Blad: nie mozna zapisac pliku BMP '" << path
                  << "' (" << SDL_GetError() << ")!\n";
    }
    SDL_FreeSurface(surface);
    return ok;
}

int wczytajLiczbe(const std::string& komunikat, int minVal, int maxVal) {
    int wybor = 0;
    while (true) {
        std::cout << komunikat;
        if (std::cin >> wybor) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (wybor >= minVal && wybor <= maxVal) {
                return wybor;
            }
            std::cout << "Niepoprawny wybor. Podaj liczbe od " << minVal << " do " << maxVal << ".\n";
        } else {
            if (std::cin.eof()) {
                return 0;
            }
            std::cout << "Niepoprawne dane. Podaj liczbe od " << minVal << " do " << maxVal << ".\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

std::string wczytajNazwePliku(const std::string& komunikat) {
    std::string nazwa;
    while (true) {
        std::cout << komunikat;
        if (!std::getline(std::cin, nazwa)) {
            return "";
        }
        if (!nazwa.empty()) {
            return nazwa;
        }
        std::cout << "Nazwa pliku nie moze byc pusta.\n";
    }
}

void konwertujBMPnaDG6() {
    std::string plikWe = wczytajNazwePliku("Podaj nazwe pliku wejsciowego BMP (np. obrazek1.bmp): ");
    if (plikWe.empty()) return;

    ImageRGB img = loadBMP(plikWe.c_str());
    if (img.pixels.empty()) {
        return;
    }

    std::string plikWy = wczytajNazwePliku("Podaj nazwe pliku wyjsciowego DG6 (np. wynik.dg6): ");
    if (plikWy.empty()) return;

    std::cout << "\nWybierz tryb koloru:\n"
              << "  1 - Paleta kolorowa narzucona (64 kolory)\n"
              << "  2 - Skala szarosci narzucona (64 odcienie)\n"
              << "  3 - Paleta wykryta (bezstratna dla <= 64 kolorow, inaczej MedianCut)\n"
              << "  4 - Dedykowana skala szarosci (MedianCut)\n"
              << "  5 - Dedykowana paleta kolorowa (MedianCut)\n";
    int wyborTrybu = wczytajLiczbe("Tryb (1-5): ", 1, 5);

    ColorMode wybranyMode = ColorMode::ImposedColor;
    if (wyborTrybu == 1) wybranyMode = ColorMode::ImposedColor;
    else if (wyborTrybu == 2) wybranyMode = ColorMode::ImposedGrayscale;
    else if (wyborTrybu == 3) wybranyMode = ColorMode::DetectedColor;
    else if (wyborTrybu == 4) wybranyMode = ColorMode::DedicatedGrayscale;
    else wybranyMode = ColorMode::DedicatedColor;

    bool uzyjDitheringu = false;
    if (wyborTrybu == 1 || wyborTrybu == 2) {
        uzyjDitheringu = (wczytajLiczbe("Zastosowac dithering Bayera 4x4? (0 - nie, 1 - tak): ", 0, 1) == 1);
    } else if (wyborTrybu == 4 || wyborTrybu == 5) {
        uzyjDitheringu = (wczytajLiczbe("Zastosowac dithering Floyda-Steinberga? (0 - nie, 1 - tak): ", 0, 1) == 1);
    } else {
        uzyjDitheringu = (wczytajLiczbe("Jesli obraz ma > 64 kolory (MedianCut), zastosowac dithering? (0 - nie, 1 - tak): ", 0, 1) == 1);
    }

    QuantizationResult res = quantize(img, wybranyMode, uzyjDitheringu);

    Uint8 tryb = 1;
    Uint8 dithering = 0;

    if (res.mode == ColorMode::ImposedColor) {
        tryb = 1;
        dithering = uzyjDitheringu ? 1 : 0;
    } else if (res.mode == ColorMode::ImposedGrayscale) {
        tryb = 2;
        dithering = uzyjDitheringu ? 1 : 0;
    } else if (res.mode == ColorMode::DetectedColor) {
        tryb = 3;
        dithering = 0; // paleta wykryta jest bezstratna (bez ditheringu)
        std::cout << "Wykryto palete " << res.palette.size() << " unikalnych kolorow (tryb 3 - bezstratny).\n";
    } else if (res.mode == ColorMode::DedicatedGrayscale) {
        tryb = 4;
        dithering = uzyjDitheringu ? 2 : 0;
    } else {
        tryb = 5;
        dithering = uzyjDitheringu ? 2 : 0;
        if (wyborTrybu == 3) {
            std::cout << "Obraz ma wiecej niz 64 kolory - przelaczono na palete dedykowana MedianCut (tryb 5).\n";
        }
    }

    zapiszPlik6(res, tryb, dithering, plikWy.c_str());
    std::cout << "Gotowe! Zapisano " << res.width << "x" << res.height
              << " (tryb=" << static_cast<int>(tryb)
              << ", dithering=" << static_cast<int>(dithering) << ").\n";
}

void konwertujDG6naBMP() {
    std::string plikWe = wczytajNazwePliku("Podaj nazwe pliku wejsciowego DG6 (np. wynik.dg6): ");
    if (plikWe.empty()) return;

    std::string plikWy = wczytajNazwePliku("Podaj nazwe pliku wyjsciowego BMP (np. odczytany.bmp): ");
    if (plikWy.empty()) return;

    QuantizationResult res;
    Uint8 tryb = 0;
    Uint8 dithering = 0;

    if (!odczytajPlik6(plikWe.c_str(), res, tryb, dithering)) {
        std::cout << "Konwersja przerwana z powodu bledu odczytu pliku DG6.\n";
        return;
    }

    if (saveQuantizedToBMP(res, plikWy.c_str())) {
        std::cout << "Gotowe! Zapisano obraz BMP do '" << plikWy << "'.\n";
    }
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cout << "Blad inicjalizacji SDL: " << SDL_GetError() << "\n";
        return 1;
    }

    while (true) {
        std::cout << "\n=== KONWERTER OBRAZOW 6-BIT (DG6 <-> BMP) ===\n"
                  << "1. Konwersja BMP -> DG6\n"
                  << "2. Konwersja DG6 -> BMP\n"
                  << "0. Wyjscie\n";

        int wybor = wczytajLiczbe("Wybierz opcje: ", 0, 2);
        if (wybor == 0) {
            break;
        } else if (wybor == 1) {
            konwertujBMPnaDG6();
        } else if (wybor == 2) {
            konwertujDG6naBMP();
        }
    }

    SDL_Quit();
    return 0;
}
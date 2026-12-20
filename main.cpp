#include <iostream>
#include "Kwantyzacja.h"
#include <cstring>

//funkcje testowe do szybkiego sprawdzania algorytmow
//Wczytanie pliku BMP do struktury ImageRGB
ImageRGB loadBMP(const char* path) {
    SDL_Surface* surface = SDL_LoadBMP(path); //wczytanie obrazka z dysku
    ImageRGB img;
    if (!surface) {
        return img; //zwrócenie pustej struktury w razie błędu
    }

    img.width = surface->w;
    img.height = surface->h;
    img.pixels.resize(img.width * img.height);

    SDL_LockSurface(surface);
    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {
            Uint8* p = static_cast<Uint8*>(surface->pixels) + y * surface->pitch + x * surface->format->BytesPerPixel; //wskaźnik na piksel
            Uint32 pixel = 0;
            std::memcpy(&pixel, p, surface->format->BytesPerPixel); //bezpieczny odczyt bajtów piksela

            SDL_Color color;
            SDL_GetRGB(pixel, surface->format, &color.r, &color.g, &color.b); //konwersja na RGB
            color.a = 255;
            img.pixels[y * img.width + x] = color;
        }
    }
    SDL_UnlockSurface(surface);
    SDL_FreeSurface(surface);
    return img;
}

//Dekodowanie QuantizationResult z powrotem do podglądowego pliku BMP
void saveQuantizedToBMP(const QuantizationResult& res, const char* path) {
    SDL_Surface* surface = SDL_CreateRGBSurface(0, res.width, res.height, 24, 0, 0, 0, 0); //nowa powierzchnia 24-bitowa
    if (!surface) {
        return;
    }

    SDL_LockSurface(surface);
    for (int y = 0; y < res.height; y++) {
        for (int x = 0; x < res.width; x++) {
            int idx = y * res.width + x; //indeks piksela w tablicy 1D
            Uint8 val6bit = res.pixels6bit[idx]; //wartość 0-63 lub indeks palety
            SDL_Color color;

            if (res.mode == ColorMode::ImposedColor) {
                color = from6Kto24K(val6bit); //odtworzenie narzuconego koloru
            } else if (res.mode == ColorMode::ImposedGrayscale) {
                color = from6Sto24K(val6bit); //odtworzenie narzuconej szarości
            } else {
                color = res.palette[val6bit]; //pobranie koloru z palety dedykowanej
            }

            Uint32 mapped = SDL_MapRGB(surface->format, color.r, color.g, color.b); //zmapowanie koloru do formatu powierzchni
            Uint8* p = static_cast<Uint8*>(surface->pixels) + y * surface->pitch + x * surface->format->BytesPerPixel;
            std::memcpy(p, &mapped, surface->format->BytesPerPixel); //zapis piksela do bufora
        }
    }
    SDL_UnlockSurface(surface);
    SDL_SaveBMP(surface, path); //zapis wynikowego podglądu BMP
    SDL_FreeSurface(surface);
}


int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    ImageRGB img = loadBMP("obrazek1.bmp");
    QuantizationResult res = quantize(img, ColorMode::DedicatedColor, true);
    saveQuantizedToBMP(res, "out_ded_color_dith.bmp");
    return 0;

}


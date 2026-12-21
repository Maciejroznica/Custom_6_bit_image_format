//
// Created by Maciej Styczeń on 02/12/2026.
//
#include "Kwantyzacja.h"
#include <cmath>
#include <algorithm>

//Sekcja narzucona paleta

Uint8 from24Kto6K(SDL_Color color) {
    //składowe przeskalowane do zakresu 0-3
    Uint8 newR = static_cast<Uint8>(std::round(color.r / 85.0));
    Uint8 newG = static_cast<Uint8>(std::round(color.g / 85.0));
    Uint8 newB = static_cast<Uint8>(std::round(color.b / 85.0));

    Uint8 newColor = (newR << 4) | (newG << 2) | newB; //złożenie w układ 00RRGGBB
    return newColor;
}

Uint8 from24Kto6Kbayer(SDL_Color color, int x, int y) {
    static const int bayer[4][4] = {
        { 6, 14,  8, 16},
        {10,  2, 12,  4},
        { 7, 15,  5, 13},
        {11,  3,  9,  1}
    };

    int i = x % 4; //współrzędna kolumny w macierzy Bayera
    int j = y % 4; //współrzędna wiersza w macierzy Bayera

    //bazowe poziomu jasności
    int levelR = color.r / 85;
    int levelG = color.g / 85;
    int levelB = color.b / 85;

    int remR = color.r % 85;
    int remG = color.g % 85;
    int remB = color.b % 85;

    Uint8 newR = 0; //docelowe 2 bity dla kanału R ustawione na pozycjach 5-4
    if (remR * 16 < 85 * bayer[i][j]) {
        newR = levelR << 4;
    } else {
        newR = std::min(3, levelR + 1) << 4; //ograniczenie do 3 chroni przed przepełnieniem 2 bitów
    }

    Uint8 newG = 0;
    if (remG * 16 < 85 * bayer[i][j]) {
        newG = levelG << 2;
    } else {
        newG = std::min(3, levelG + 1) << 2;
    }

    Uint8 newB = 0;
    if (remB * 16 < 85 * bayer[i][j]) {
        newB = levelB;
    } else {
        newB = std::min(3, levelB + 1);
    }

    return newR | newG | newB;
}

SDL_Color from6Kto24K(Uint8 color6bit) {
    SDL_Color color;
    //odczyt bitów i powrót do range 0-255
    color.r = ((color6bit >> 4) & 0b11) * 85;
    color.g = ((color6bit >> 2) & 0b11) * 85;
    color.b = (color6bit & 0b11) * 85;
    color.a = 255;
    return color;
}

//Sekcja narzucona skala szrosci

Uint8 from24Kto6S(SDL_Color color) {
    double gray = 0.299 * color.r + 0.587 * color.g + 0.114 * color.b; //wyliczenie szarości
    Uint8 gray6bit = static_cast<Uint8>(std::round(gray * 63.0 / 255.0)); //normlaizacja do 64 poziomów
    return gray6bit;
}

SDL_Color from6Sto24K(Uint8 gray6bit) {
    Uint8 gray = static_cast<Uint8>(std::round(gray6bit * 255.0 / 63.0)); //odtworzenie jasności z zakresu 0-63 na 0-255
    return {gray, gray, gray, 255};
}

Uint8 from24Kto6Sbayer(SDL_Color color, int x, int y) {
    static const int bayer[4][4] = { //macierz progów Bayera 4x4
        { 6, 14,  8, 16},
        {10,  2, 12,  4},
        { 7, 15,  5, 13},
        {11,  3,  9,  1}
    };

    double gray = 0.299 * color.r + 0.587 * color.g + 0.114 * color.b; //luminancja piksela (0-255)
    double step = 255.0 / 63.0; //rozmiar jednego z 63 przedziałów jasności

    int i = x % 4; //współrzędna kolumny w macierzy Bayera
    int j = y % 4; //współrzędna wiersza w macierzy Bayera

    int level = static_cast<int>(gray / step); //bazowy poziom szarości (0-63)
    double rem = gray - (level * step);        //reszta jasności decydująca o podbiciu poziomu

    Uint8 gray6bit = 0; //wynikowy indeks odcienia szarości (0-63)
    if (rem * 16.0 < step * bayer[i][j]) {
        gray6bit = static_cast<Uint8>(level);
    } else {
        gray6bit = static_cast<Uint8>(std::min(63, level + 1)); //ograniczenie do 63 chroni przed wyjściem poza zakres
    }

    return gray6bit;
}



//Sekcja palety dedykowane

namespace {
    Uint8 findGreatestRange(const std::vector<SDL_Color>& pixels, int start, int end) {
        Uint8 minR = 255, minG = 255, minB = 255; //najmniejsze wartości składowych w badanym kubełku
        Uint8 maxR = 0,   maxG = 0,   maxB = 0;   //największe wartości składowych w badanym kubełku

        //wyszukiwanie najbardziej skrajnych kolorów
        for (int i = start; i <= end; i++) {
            minR = std::min(minR, pixels[i].r);
            minG = std::min(minG, pixels[i].g);
            minB = std::min(minB, pixels[i].b);
            maxR = std::max(maxR, pixels[i].r);
            maxG = std::max(maxG, pixels[i].g);
            maxB = std::max(maxB, pixels[i].b);
        }

        //wyliczenie rozpiętości kolorów
        int rangeR = maxR - minR;
        int rangeG = maxG - minG;
        int rangeB = maxB - minB;
        int maxRange = std::max({rangeR, rangeG, rangeB}); //największa rozpiętość decydująca o osi podziału

        if (maxRange == rangeR) return 1; //1 oznacza sortowanie po kanale R
        if (maxRange == rangeG) return 2; //2 oznacza sortowanie po kanale G
        return 3;                         //3 oznacza sortowanie po kanale B
    }

    void sortBucketColor(std::vector<SDL_Color>& pixels, int start, int end, Uint8 channel) {
        std::sort(pixels.begin() + start, pixels.begin() + end + 1,
            [channel](const SDL_Color& a, const SDL_Color& b) {
                if (channel == 1) return a.r < b.r;
                if (channel == 2) return a.g < b.g;
                return a.b < b.b;
            });
    }

    void medianCutColorStep(std::vector<SDL_Color>& pixels, int start, int end, int depth, std::vector<SDL_Color>& palette) {
        if (start > end) return;

        if (depth > 0) {
            Uint8 channel = findGreatestRange(pixels, start, end); //wybór kanału o największym zróżnicowaniu
            sortBucketColor(pixels, start, end, channel);          //posortowanie pikseli w kubełku według wybranego kanału
            int mid = (start + end + 1) / 2;                       //indeks podziału kubełka na dwie równe części
            medianCutColorStep(pixels, start, mid - 1, depth - 1, palette);
            medianCutColorStep(pixels, mid, end, depth - 1, palette);
        } else {
            long sumR = 0, sumG = 0, sumB = 0; //sumy składowych do wyliczenia średniego koloru kubełka
            int count = end + 1 - start;       //liczba pikseli w końcowym kubełku
            for (int p = start; p <= end; p++) {
                sumR += pixels[p].r;
                sumG += pixels[p].g;
                sumB += pixels[p].b;
            }
            palette.push_back({ //dodanie uśrednionego koloru kubełka jako kolejnego wpisu palety
                static_cast<Uint8>(sumR / count),
                static_cast<Uint8>(sumG / count),
                static_cast<Uint8>(sumB / count),
                255
            });
        }
    }

    void medianCutGrayStep(std::vector<Uint8>& pixels, int start, int end, int depth, std::vector<SDL_Color>& palette) {
        if (start > end) return;

        if (depth > 0) {
            std::sort(pixels.begin() + start, pixels.begin() + end + 1); //sortowanie pikseli od najciemniejszego do najjaśniejszego
            int mid = (start + end + 1) / 2;                             //indeks podziału kubełka na połowę
            medianCutGrayStep(pixels, start, mid - 1, depth - 1, palette);
            medianCutGrayStep(pixels, mid, end, depth - 1, palette);
        } else {
            long sumGray = 0;            //suma jasności pikseli w kubełku
            int count = end + 1 - start; //liczba pikseli w końcowym kubełku
            for (int p = start; p <= end; p++) {
                sumGray += pixels[p];
            }
            Uint8 avgGray = static_cast<Uint8>(sumGray / count); //średni odcień szarości dla tego kubełka
            palette.push_back({avgGray, avgGray, avgGray, 255});
        }
    }
}

bool detectPalette(const ImageRGB& image, std::vector<SDL_Color>& palette) {
    palette.clear();
    if (image.pixels.empty()) {
        return false;
    }
    palette.reserve(64);

    for (size_t i = 0; i < image.pixels.size(); i++) {
        SDL_Color px = image.pixels[i];
        bool exists = false;
        for (size_t j = 0; j < palette.size(); j++) {
            if (palette[j].r == px.r && palette[j].g == px.g && palette[j].b == px.b) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            if (palette.size() >= 64) {
                palette.clear();
                return false;
            }
            palette.push_back({px.r, px.g, px.b, 255});
        }
    }
    return true;
}

std::vector<SDL_Color> generateDedicatedColorPalette(const ImageRGB& image) {
    std::vector<SDL_Color> workingPixels = image.pixels; //kopia robocza pikseli, aby nie zmieniać oryginału podczas sortowania
    std::vector<SDL_Color> palette;                      //wynikowa paleta 64 kolorów
    palette.reserve(64);
    medianCutColorStep(workingPixels, 0, static_cast<int>(workingPixels.size()) - 1, 6, palette); //głębokość 6 daje 2^6 = 64 kubełki
    return palette;
}

std::vector<SDL_Color> generateDedicatedGrayPalette(const ImageRGB& image) {
    std::vector<Uint8> grayPixels; //bufor jednokanałowych wartości jasności obrazu
    grayPixels.reserve(image.pixels.size());
    for (const auto& px : image.pixels) {
        grayPixels.push_back(static_cast<Uint8>(0.299 * px.r + 0.587 * px.g + 0.114 * px.b));
    }

    std::vector<SDL_Color> palette; //wynikowa paleta 64 odcieni szarości
    palette.reserve(64);
    medianCutGrayStep(grayPixels, 0, static_cast<int>(grayPixels.size()) - 1, 6, palette);
    return palette;
}

Uint8 findNearestColor(SDL_Color color, const std::vector<SDL_Color>& palette) {
    int minDistSq = 999999; //najmniejszy znaleziony kwadrat odległości w przestrzeni RGB
    Uint8 minIndex = 0;     //indeks najbliższego koloru w palecie (0-63)

    for (size_t i = 0; i < palette.size(); i++) {
        int dr = color.r - palette[i].r;
        int dg = color.g - palette[i].g;
        int db = color.b - palette[i].b;
        int distSq = dr * dr + dg * dg + db * db;
        if (distSq < minDistSq) {
            minDistSq = distSq;
            minIndex = static_cast<Uint8>(i);
        }
    }
    return minIndex;
}

Uint8 findNearestGray(Uint8 grayValue, const std::vector<SDL_Color>& palette) {
    int minDist = 999;  //najmniejsza różnica jasności między pikselem a wpisem z palety
    Uint8 minIndex = 0; //indeks najbliższego odcienia w palecie (0-63)

    for (size_t i = 0; i < palette.size(); i++) {
        int dist = std::abs(static_cast<int>(grayValue) - static_cast<int>(palette[i].r));
        if (dist < minDist) {
            minDist = dist;
            minIndex = static_cast<Uint8>(i);
        }
    }
    return minIndex;
}

std::vector<Uint8> applyFloydSteinbergColor(const ImageRGB& image, const std::vector<SDL_Color>& palette) {
    int width = image.width;   //szerokość obrazu
    int height = image.height; //wysokość obrazu

    std::vector<float> bufferR(width * height); //bufor przechowujący wartosci r
    std::vector<float> bufferG(width * height); //bufor przechowujący wartosci g
    std::vector<float> bufferB(width * height); //bufor przechowujący wartosci b
    for (size_t i = 0; i < image.pixels.size(); i++) {
        SDL_Color px = image.pixels[i]; //bieżący piksel źródłowy
        bufferR[i] = px.r;
        bufferG[i] = px.g;
        bufferB[i] = px.b;
    }

    std::vector<Uint8> result(width * height);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = y * width + x; //indeks bieżącego piksela w tablicy jednowymiarowej

            float oldR = bufferR[idx]; //wartość R uwzględniająca błędy z poprzednich pikseli
            if (oldR < 0.0f) {
                oldR = 0.0f; //przycięcie dolnej granicy zakresu
            }
            if (oldR > 255.0f) {
                oldR = 255.0f; //przycięcie górnej granicy zakresu
            }

            float oldG = bufferG[idx]; //wartość G uwzględniająca błędy z poprzednich pikseli
            if (oldG < 0.0f) {
                oldG = 0.0f; //przycięcie dolnej granicy zakresu
            }
            if (oldG > 255.0f) {
                oldG = 255.0f; //przycięcie górnej granicy zakresu
            }

            float oldB = bufferB[idx]; //wartość B uwzględniająca błędy z poprzednich pikseli
            if (oldB < 0.0f) {
                oldB = 0.0f; //przycięcie dolnej granicy zakresu
            }
            if (oldB > 255.0f) {
                oldB = 255.0f; //przycięcie górnej granicy zakresu
            }

            SDL_Color roundedColor;
            //zaokrąglone wartśości do porównania z paletą
            roundedColor.r = static_cast<Uint8>(std::round(oldR));
            roundedColor.g = static_cast<Uint8>(std::round(oldG));
            roundedColor.b = static_cast<Uint8>(std::round(oldB));

            Uint8 paletteIndex = findNearestColor(roundedColor, palette); //indeks najbliższego odcienia w palecie dedykowanej
            result[idx] = paletteIndex; //zapis indeksu do wyniku

            float newR = static_cast<float>(palette[paletteIndex].r);
            float newG = static_cast<float>(palette[paletteIndex].g);
            float newB = static_cast<float>(palette[paletteIndex].b);
            float errorR = oldR - newR; //błąd kwantyzacji do rozproszenia na sąsiadów
            float errorG = oldG - newG;
            float errorB = oldB - newB;

            // Rozproszenie błędów R, G, B na istniejących sąsiadów
            if (x + 1 < width) {
                bufferR[y * width + (x + 1)] += errorR * (7.0f / 16.0f); //prawy sąsiad
                bufferG[y * width + (x + 1)] += errorG * (7.0f / 16.0f);
                bufferB[y * width + (x + 1)] += errorB * (7.0f / 16.0f);
            }
            if (y + 1 < height) {
                if (x - 1 >= 0) {
                    bufferR[(y + 1) * width + (x - 1)] += errorR * (3.0f / 16.0f); //lewy-dolny sąsiad
                    bufferG[(y + 1) * width + (x - 1)] += errorG * (3.0f / 16.0f);
                    bufferB[(y + 1) * width + (x - 1)] += errorB * (3.0f / 16.0f);
                }
                bufferR[(y + 1) * width + x] += errorR * (5.0f / 16.0f); //dolny sąsiad
                bufferG[(y + 1) * width + x] += errorG * (5.0f / 16.0f);
                bufferB[(y + 1) * width + x] += errorB * (5.0f / 16.0f);
                if (x + 1 < width) {
                    bufferR[(y + 1) * width + (x + 1)] += errorR * (1.0f / 16.0f); //prawy-dolny sąsiad
                    bufferG[(y + 1) * width + (x + 1)] += errorG * (1.0f / 16.0f);
                    bufferB[(y + 1) * width + (x + 1)] += errorB * (1.0f / 16.0f);
                }
            }
        }
    }

    return result;
};

std::vector<Uint8> applyFloydSteinbergGray(const ImageRGB& image, const std::vector<SDL_Color>& palette) {
    int width = image.width;   //szerokość obrazu
    int height = image.height; //wysokość obrazu

    std::vector<float> buffer(width * height); //bufor przechowujący jasności i kumulujący błędy
    for (size_t i = 0; i < image.pixels.size(); i++) {
        SDL_Color px = image.pixels[i]; //bieżący piksel źródłowy
        buffer[i] = 0.299f * px.r + 0.587f * px.g + 0.114f * px.b; //przeliczenie na szary
    }

    std::vector<Uint8> result(width * height);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = y * width + x; //indeks bieżącego piksela w tablicy jednowymiarowej

            float oldGray = buffer[idx]; //wartość jasności uwzględniająca błędy z poprzednich pikseli
            if (oldGray < 0.0f) {
                oldGray = 0.0f; //przycięcie dolnej granicy zakresu
            }
            if (oldGray > 255.0f) {
                oldGray = 255.0f; //przycięcie górnej granicy zakresu
            }

            Uint8 roundedGray = static_cast<Uint8>(std::round(oldGray)); //zaokrąglona jasność do porównania z paletą
            Uint8 paletteIndex = findNearestGray(roundedGray, palette); //indeks najbliższego odcienia w palecie dedykowanej
            result[idx] = paletteIndex; //zapis indeksu do wyniku

            float newGray = static_cast<float>(palette[paletteIndex].r); //faktyczna jasność wybrana z palety
            float error = oldGray - newGray; //błąd kwantyzacji do rozproszenia na sąsiadów

            if (x + 1 < width) {
                buffer[y * width + (x + 1)] += error * (7.0f / 16.0f); //przekazanie 7/16 błędu w prawo
            }
            if (y + 1 < height) {
                if (x - 1 >= 0) {
                    buffer[(y + 1) * width + (x - 1)] += error * (3.0f / 16.0f); //przekazanie 3/16 błędu w dół-lewo
                }
                buffer[(y + 1) * width + x] += error * (5.0f / 16.0f); //przekazanie 5/16 błędu w dół
                if (x + 1 < width) {
                    buffer[(y + 1) * width + (x + 1)] += error * (1.0f / 16.0f); //przekazanie 1/16 błędu w dół-prawo
                }
            }
        }
    }

    return result;
}

QuantizationResult quantize(const ImageRGB& image, ColorMode mode, bool dithering) {
    QuantizationResult result; //struktura wynikowa przekazywana dalej do zapisu pliku
    if (image.width <= 0 || image.height <= 0 || image.pixels.empty()) {
        return result;
    }
    result.width = image.width;
    result.height = image.height;
    result.mode = mode;
    result.pixels6bit.resize(image.width * image.height); //rezerwacja miejsca na 6-bitowe piksele

    if (mode == ColorMode::ImposedColor) {
        for (int y = 0; y < image.height; y++) {
            for (int x = 0; x < image.width; x++) {
                int idx = y * image.width + x; //indeks piksela w tablicy 1D
                if (dithering) {
                    result.pixels6bit[idx] = from24Kto6Kbayer(image.pixels[idx], x, y);
                } else {
                    result.pixels6bit[idx] = from24Kto6K(image.pixels[idx]);
                }
            }
        }
    }
    else if (mode == ColorMode::ImposedGrayscale) {
        for (int y = 0; y < image.height; y++) {
            for (int x = 0; x < image.width; x++) {
                int idx = y * image.width + x; //indeks piksela w tablicy 1D
                if (dithering) {
                    result.pixels6bit[idx] = from24Kto6Sbayer(image.pixels[idx], x, y);
                } else {
                    result.pixels6bit[idx] = from24Kto6S(image.pixels[idx]);
                }
            }
        }
    }
    else if (mode == ColorMode::DetectedColor) {
        if (detectPalette(image, result.palette)) {
            for (size_t i = 0; i < image.pixels.size(); i++) {
                result.pixels6bit[i] = findNearestColor(image.pixels[i], result.palette);
            }
        } else {
            return quantize(image, ColorMode::DedicatedColor, dithering);
        }
    }
    else if (mode == ColorMode::DedicatedColor) {
        result.palette = generateDedicatedColorPalette(image); //wyznaczenie 64 barw metodą MedianCut
        if (dithering) {
            result.pixels6bit = applyFloydSteinbergColor(image, result.palette);
        } else {
            for (size_t i = 0; i < image.pixels.size(); i++) {
                result.pixels6bit[i] = findNearestColor(image.pixels[i], result.palette);
            }
        }
    }
    else if (mode == ColorMode::DedicatedGrayscale) {
        result.palette = generateDedicatedGrayPalette(image); //wyznaczenie 64 odcieni szarości metodą MedianCut
        if (dithering) {
            result.pixels6bit = applyFloydSteinbergGray(image, result.palette);
        } else {
            for (size_t i = 0; i < image.pixels.size(); i++) {
                SDL_Color px = image.pixels[i]; //bieżący piksel źródłowy
                double gray = 0.299 * px.r + 0.587 * px.g + 0.114 * px.b; //luminancja piksela
                Uint8 roundedGray = static_cast<Uint8>(std::round(gray));
                result.pixels6bit[i] = findNearestGray(roundedGray, result.palette);
            }
        }
    }

    return result;
}

// funkcje do operacji na plikach
#include "Pliki.h"

using namespace std;

void zapiszPlik6(const QuantizationResult& obraz, Uint8 tryb, Uint8 dithering, const char* nazwaPliku) {
    char identyfikator[] = "DG";
    Uint16 szerokoscObrazka = obraz.width;
    Uint16 wysokoscObrazka = obraz.height;
    Uint32 liczbaPaskow = (szerokoscObrazka + 7) / 8;
    Uint32 rozmiarDanych = liczbaPaskow * wysokoscObrazka * 6;

    cout << "Zapisujemy plik '" << nazwaPliku << "' uzywajac metody write()" << endl;
    ofstream wyjscie(nazwaPliku, ios::binary);
    if (!wyjscie) {
        cout << "Blad: nie mozna otworzyc pliku do zapisu!" << endl;
        return;
    }

    // naglowek (12 bajtow)
    wyjscie.write((char*)&identyfikator, sizeof(char) * 2);
    wyjscie.write((char*)&szerokoscObrazka, sizeof(Uint16));
    wyjscie.write((char*)&wysokoscObrazka, sizeof(Uint16));
    wyjscie.write((char*)&tryb, sizeof(Uint8));
    wyjscie.write((char*)&dithering, sizeof(Uint8));
    wyjscie.write((char*)&rozmiarDanych, sizeof(Uint32));

    // paleta 64 kolorow RGB (tylko dla trybow 3, 4, 5)
    if (tryb == 3 || tryb == 4 || tryb == 5) {
        for (int k = 0; k < 64; k++) {
            SDL_Color kolor = {0, 0, 0, 255};
            if (k < (int)obraz.palette.size()) {
                kolor = obraz.palette[k];
            }
            wyjscie.write((char*)&kolor, sizeof(Uint8) * 3);
        }
    }

    // dane obrazu (pionowe pasy po 8 pikseli, 6 plaszczyzn bitowych)
    for (int x = 0; x < szerokoscObrazka; x += 8) {
        for (int y = 0; y < wysokoscObrazka; y++) {

            Uint8 piksele[8] = {0};

            for (int i = 0; i < 8; i++) {
                if (x + i < szerokoscObrazka) {
                    piksele[i] = obraz.pixels6bit[(Uint32)y * szerokoscObrazka + (x + i)];
                }
            }

            for (int bit = 0; bit < 6; bit++) {
                Uint8 bajt = 0;
                for (int i = 0; i < 8; i++) {
                    bajt = bajt << 1;
                    if ((piksele[i] & (1 << bit)) != 0) {
                        bajt = bajt + 1;
                    }
                }
                wyjscie.write((char*)&bajt, sizeof(Uint8));
            }
        }
    }

    wyjscie.close();
}

bool odczytajPlik6(const char* nazwaPliku, QuantizationResult& obraz, Uint8& tryb, Uint8& dithering) {
    char identyfikator[] = "  ";
    Uint16 szerokoscObrazka = 0;
    Uint16 wysokoscObrazka = 0;
    Uint32 rozmiarDanych = 0;
    tryb = 0;
    dithering = 0;

    cout << "Odczytujemy plik '" << nazwaPliku << "' uzywajac metody read()" << endl;
    ifstream wejscie(nazwaPliku, ios::binary);
    if (!wejscie) {
        cout << "Blad: nie mozna otworzyc pliku!" << endl;
        return false;
    }

    // odczyt naglowka (12 bajtow)
    wejscie.read((char*)&identyfikator, sizeof(char) * 2);
    wejscie.read((char*)&szerokoscObrazka, sizeof(Uint16));
    wejscie.read((char*)&wysokoscObrazka, sizeof(Uint16));
    wejscie.read((char*)&tryb, sizeof(Uint8));
    wejscie.read((char*)&dithering, sizeof(Uint8));
    wejscie.read((char*)&rozmiarDanych, sizeof(Uint32));

    Uint32 liczbaPaskow = (szerokoscObrazka + 7) / 8;
    Uint32 oczekiwanyRozmiar = liczbaPaskow * wysokoscObrazka * 6;

    if (!wejscie ||
        identyfikator[0] != 'D' || identyfikator[1] != 'G' ||
        szerokoscObrazka == 0 || wysokoscObrazka == 0 ||
        tryb < 1 || tryb > 5 ||
        dithering > 2 ||
        rozmiarDanych != oczekiwanyRozmiar) {
        cout << "Blad: plik jest uszkodzony!" << endl;
        wejscie.close();
        return false;
    }

    cout << "id: " << identyfikator << endl;
    cout << "szerokosc: " << szerokoscObrazka << endl;
    cout << "wysokosc: " << wysokoscObrazka << endl;
    cout << "tryb: " << (int)tryb << endl;
    cout << "dithering: " << (int)dithering << endl;
    cout << "rozmiar danych: " << rozmiarDanych << endl;

    // odczyt palety 64 kolorow RGB (tylko dla trybow 3, 4, 5)
    obraz.palette.clear();
    if (tryb == 3 || tryb == 4 || tryb == 5) {
        for (int k = 0; k < 64; k++) {
            SDL_Color kolor = {0, 0, 0, 255};
            wejscie.read((char*)&kolor, sizeof(Uint8) * 3);
            obraz.palette.push_back(kolor);
        }
        if (!wejscie) {
            cout << "Blad: niekompletna paleta!" << endl;
            wejscie.close();
            return false;
        }
    }

    obraz.width = szerokoscObrazka;
    obraz.height = wysokoscObrazka;
    obraz.pixels6bit.resize((Uint32)szerokoscObrazka * wysokoscObrazka);

    // odczyt danych obrazu (pionowe pasy po 8 pikseli, 6 plaszczyzn bitowych)
    for (int x = 0; x < szerokoscObrazka; x += 8) {
        for (int y = 0; y < wysokoscObrazka; y++) {

            Uint8 bajty[6] = {0};
            wejscie.read((char*)bajty, sizeof(Uint8) * 6);
            if (!wejscie) {
                cout << "Blad: niekompletne dane obrazu!" << endl;
                wejscie.close();
                return false;
            }

            Uint8 piksele[8] = {0};

            for (int bit = 5; bit >= 0; bit--) {
                Uint8 maska = 128;
                for (int i = 0; i < 8; i++) {
                    piksele[i] = piksele[i] << 1;
                    if ((bajty[bit] & maska) != 0) {
                        piksele[i] = piksele[i] + 1;
                    }
                    maska = maska >> 1;
                }
            }

            for (int i = 0; i < 8; i++) {
                if (x + i < szerokoscObrazka) {
                    obraz.pixels6bit[(Uint32)y * szerokoscObrazka + (x + i)] = piksele[i];
                }
            }
        }
    }

    // sprawdzenie, czy w pliku nie ma dopisanych zbednych bajtow
    Uint8 nadmiar = 0;
    if (wejscie.read((char*)&nadmiar, sizeof(Uint8))) {
        cout << "Blad: plik jest uszkodzony (za duzo danych)!" << endl;
        wejscie.close();
        return false;
    }

    wejscie.close();

    if (tryb == 1) obraz.mode = ColorMode::ImposedColor;
    else if (tryb == 2) obraz.mode = ColorMode::ImposedGrayscale;
    else if (tryb == 3) obraz.mode = ColorMode::DetectedColor;
    else if (tryb == 4) obraz.mode = ColorMode::DedicatedGrayscale;
    else obraz.mode = ColorMode::DedicatedColor; // tryb 5

    return true;
}
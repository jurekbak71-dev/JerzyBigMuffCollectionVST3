# Walidacja LV2 na RPi4 — 0.2.0

Wykonano 26 października 2026. Zbudowano binaria ARM64 i ARM32 hard-float kompilatorem GCC 10.2.1 z Debiana Bullseye, dla Cortex-A72. Wymagane wersje symboli obu plików: najwyżej GLIBC 2.29 i GLIBCXX 3.4.20; deklarowane wsparcie: glibc >= 2.31 / Bullseye lub nowszy.

| Sprawdzenie | Wynik |
|---|---|
| Natywny Linux x86_64, rzeczywisty interfejs LV2 przez dlopen | 120/120 przypadków |
| ARM64, QEMU 5.2 `cortex-a72`, runtime Bullseye | 120/120 przypadków |
| ARM32 hard-float, QEMU 5.2 `max`, runtime Bullseye | 120/120 przypadków |
| Lilv: wykrycie obu URI, porty, zakresy, domyślne wartości, 20 etykiet enum, 20 presetów na descriptor, instancjowanie | PASS |
| Zynthian: kontrakty obecnego i starszego API na fixture, zachowanie innych ustawień, kopie cache, rollback przy braku wykrycia | PASS |
| Instalator: staging obu architektur i aktualizacja z zachowaniem kopii poza LV2_PATH | PASS |
| Oryginalne testy regresyjne VST3 po wydzieleniu DSP | Linux 3/3, Windows/Wine 3/3 |
| Linux VST3 pluginval, pełny test z GUI, strictness 5 | PASS |
| Cztery kontrolne rendery przed/po refaktorze (V1 66#5, Ace Boost, Ram 73#18, Supa) | Identyczne bit po bicie |

Każde 120 przypadków obejmuje wszystkie 20 modeli × mono/stereo × 44,1/48/96 kHz. Test ładuje rzeczywisty `.so`, porównuje audio z niezależną instancją współdzielonego silnika (tolerancja 1e-6), zmienia Tone/Sustain/model/bypass, sprawdza zgłoszoną latencję, przetwarzanie in-place, NaN na wejściu, bloki 0/1/63/256/511/17 próbek, ponowną aktywację i brak podłączonych portów. Instancja porównawcza ma zero zgłoszonych błędów solvera. Na ARM testuje się kod maszynowy ARM pod emulacją, nie tylko wynik cross-kompilacji.

Adapter LV2 używa klasycznych portów kontrolnych, nie komunikatów patch/Atom JUCE LV2. Zależności binariów to biblioteki systemowe C/C++/math/thread/dl, bez X11, GTK czy ALSA. Nie zadeklarowano `hardRTCapable`: solver ma zmienny koszt, a wydajność fizycznego CPU nie została zmierzona. Bufory i stany są alokowane w aktywacji; `run()` dzieli duże bloki na stałe fragmenty po 256 próbek.

Ograniczenia: brak fizycznego Raspberry Pi 4B, brak pomiaru xruns/opóźnienia całego toru i brak testu działających hostów MODEP/Zynthian. MOD GUI przygotowano według szablonów MOD SDK, ale jego obsługi w przeglądarce hosta nie zweryfikowano na urządzeniu. Automatyczna rejestracja Zynthiana ma testy kontraktów API, nie integracyjny test całego obrazu systemu. Nie porównano brzmienia z fizycznym analogowym pedałem. CI skonfigurowano do ponawiania testów; status uruchomienia zdalnego należy sprawdzić w GitHub Actions.

Powtórzenie na Linuxie:

```sh
cmake -S lv2 -B build-lv2 -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=/path/to/JUCE-7.0.12
cmake --build build-lv2 --parallel 2
ctest --test-dir build-lv2 --output-on-failure
python3 tools/validate_lv2.py build-lv2/JerzyMuffCollection.lv2
python3 tests/Lv2InstallerTests.py
```

Walidator metadanych wymaga systemowej `liblilv-0`; sam plugin jej nie wymaga. Logi ARM i Lilv: `docs/validation/lv2-*.txt`. Pełne źródła testów: `lv2/Tests.cpp`, `tools/validate_lv2.py`, `tests/Lv2InstallerTests.py`.

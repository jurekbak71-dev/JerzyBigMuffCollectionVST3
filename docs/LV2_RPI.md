# Jerzy Muff Collection LV2 — Raspberry Pi 4B

Pakiet LV2 0.2.0 dla MODEP i Zynthiana: dwie architektury w jednym ZIP, **mono i stereo**, 14 schematowych trybów / 13 rewizji oraz 6 jawnie oznaczonych brzmień Legacy. Domyślnie Colorsound Supa ToneBender. Wersja mono ma mniejsze zapotrzebowanie na CPU niż niezależne stereo.

[Pobierz pakiet RPi4 LV2](https://github.com/jurekbak71-dev/JerzyBigMuffCollectionVST3/raw/refs/heads/main/downloads/JerzyMuffCollection-RPi4-LV2-0.2.0.zip) · [SHA-256](../downloads/JerzyMuffCollection-RPi4-LV2-0.2.0.zip.sha256)

Wymagania: Raspberry Pi 4B / Cortex-A72, Linux z glibc co najmniej 2.31, np. Raspberry Pi OS / Debian Bullseye lub nowszy, Python 3. Paczka zawiera `aarch64` (64-bit) i `armhf` (32-bit hard-float). Instalator sprawdza architekturę **systemu użytkowego**, nie sam kernel. Stare obrazy Stretch/Buster wymagają aktualizacji systemu. Nie dodano zależności od X11, GTK ani JUCE GUI.

## Instalacja bez interaktywnych pytań

Rozpakuj ZIP na Raspberry Pi, wejdź do katalogu `JerzyMuffCollection-RPi4-LV2-0.2.0`, uruchom:

```sh
sudo bash install-lv2.sh
```

Instalator sam wybierze binaria i rozpozna standardową instalację MODEP lub Zynthiana. **Restart usług przerwie na chwilę dźwięk.** Istniejącą wersję zachowa w katalogu `jerzy-muff-backups` obok katalogu `lv2`, poza ścieżką skanowania wtyczek.

- MODEP: kopiuje do `/var/modep/lv2/JerzyMuffCollection.lv2`, restartuje działające `modep-mod-host` i `modep-mod-ui`. W przeglądarce dodaj `Jerzy Muff Collection (mono)` lub `(stereo)`. MOD GUI ma trzy gałki, wybór układu, LED i przełącznik.
- Zynthian: kopiuje do `/zynthian/zynthian-plugins/lv2/JerzyMuffCollection.lv2` (uwzględnia `ZYNTHIAN_PLUGINS_DIR`), odświeża katalog z użyciem zainstalowanego modułu `zynthian_lv2`, włącza obie pozycje i restartuje działającą usługę `zynthian`. Efekt znajdziesz w wyborze efektów audio LV2; kontrolujesz go enkoderami i standardowym interfejsem Zynthiana. MOD GUI nie jest natywnym ekranem Zynthiana.

Nie trzeba osobno wybierać 32/64 bit ani ręcznie edytować JSON. Przy aktualizacji cache Zynthiana powstaje kopia `*.before-jerzy-*`; instalator zachowuje ustawienia innych efektów. Obsłużono API `generate_engines_config_file` i starsze `generate_plugins_config_file`. Nietypowa lub zmieniona wersja API powoduje czytelny błąd i przywrócenie poprzednich cache. Wtedy wtyczka pozostaje skopiowana, a wykrywanie/włączenie można dokończyć w Webconf, w narzędziach skanowania LV2.

Opcje dla niestandardowych obrazów:

```sh
sudo bash install-lv2.sh modep
sudo bash install-lv2.sh zynthian --no-restart
bash install-lv2.sh user --no-restart
bash install-lv2.sh --arch aarch64 --prefix /tmp/lv2-stage --dry-run
```

`--prefix /pełna/ścieżka` nadpisuje katalog docelowy. `--arch aarch64|armhf` pozwala przygotować katalog obrazu offline; zwykle nie należy go podawać. Bez rozpoznanego MODEP/Zynthiana tryb automatyczny używa `~/.lv2`; dla zwykłego użytkownika uruchom go bez `sudo`.

## Parametry i brzmienie

Volume, Tone, Sustain: 0–1. Circuit: 0–13 modele schematowe, 14–19 Legacy. On: 1 = efekt, 0 = bypass. Port wyjściowy Latency zgłasza opóźnienie do hosta. W każdym wariancie jest 20 presetów fabrycznych, z ustawieniem gałek 50%. Stan portów i przypisania MIDI zapisuje host.

To ten sam współdzielony tor DSP co w VST3: nominalny solver tranzystorów/diod i RC, oversampling JUCE 4× przy 44,1/48 kHz, 2× przy 88,2/96 kHz, wygładzanie gałek i przełączania modeli. Bypass również przechodzi przez filtr oversamplingu. Nie ma wzmacniacza, kolumny ani limitera. Kalibracja modelu: 1 FS = 1 V, źródło 1 kΩ / obciążenie 1 MΩ. Przy mocnym wejściu i dużym Volume możliwe jest przekroczenie 0 dBFS; tryb Ace Tone Boost potrafi wzmacniać szczególnie mocno.

Na Pi zacznij od mono, 48 kHz i bufora 256 próbek. Obserwuj obciążenie DSP i xruns w swoim hoście. To punkt startowy, **nie potwierdzone ustawienie do pracy na żywo**: nie mieliśmy fizycznego Pi 4B. Pełny solver jest kosztowny, a przełączanie modeli chwilowo oblicza dwa tory. Większy bufor pomaga w zapasie czasowym, lecz nie usuwa przeciążenia CPU. Sześć modeli Legacy ma znacznie prostszy tor; to przybliżenia brzmień, nie solver schematu. Nie obniżono po cichu jakości modeli analogowych na ARM.

[Wyniki testów i ograniczenia](LV2_VALIDATION.md) · [Założenia modelu analogowego](ANALOG_MODEL.md)

## Budowanie ze źródeł

ZIP zawiera kompletny projekt oraz JUCE 7.0.12 ze wskazanego commita, zgodnie z GPL-3.0. Po rozpakowaniu można budować offline na Pi:

```sh
cmake -S source/project/lv2 -B build-lv2 -DCMAKE_BUILD_TYPE=Release \
  -DJUCE_DIR="$PWD/source/JUCE" \
  -DCMAKE_CXX_FLAGS="-mcpu=cortex-a72"
cmake --build build-lv2 --parallel 2
ctest --test-dir build-lv2 --output-on-failure
```

Dla 32-bitowego systemu można dodatkowo użyć `-mfpu=neon-vfpv4 -mfloat-abi=hard`. Zbudowany katalog `build-lv2/JerzyMuffCollection.lv2` należy skopiować do właściwej ścieżki LV2 hosta. `cmake --install` domyślnie instaluje do `/usr/local/lib/lv2`, którego MODEP nie musi skanować.

Budowanie z repozytorium: `cmake -S lv2 -B build-lv2 -DCMAKE_BUILD_TYPE=Release`; CMake pobierze przypięte JUCE, jeśli nie podasz `JUCE_DIR`. Nie potrzeba zależności pulpitu. Dla cross-compilacji przygotowano `cmake/rpi-aarch64.cmake` i `cmake/rpi-armhf.cmake`; CI buduje w Debianie Bullseye, aby zachować zgodność bibliotek. Nie należy zastępować tej bazy nowszym sysrootem i zakładać zgodności ze starym Pi OS.

## Licencja i źródła

GPL-3.0. Schematowe wartości z transkrypcji dostarczonych przez użytkownika schematów Kit Rae / BigMuffPage; parametry urządzeń są nominalne, nie skalibrowane pomiarami fizycznych pedałów. Nazwy modeli identyfikują punkty odniesienia; brak afiliacji z producentami. Grafika MOD GUI jest własna, bez oryginalnych logotypów.

Ścieżki instalacji sprawdzono w źródłach `BlokasLabs/modep-debs` (usługi mod-host/mod-ui) oraz `zynthian/zynthian-sys` (`LV2_PATH`). API rejestracji porównano ze źródłami `zynthian/zynthian-ui`, gałęzie master i stable. To weryfikacja kodu i formatów, nie test na uruchomionym urządzeniu.

Testy na komputerze (g++, bez ESP32), uruchamiane w katalogu src:

Kanaly, komendy glosowe, dotyk, przygaszanie:
  g++ -std=gnu++17 -I../tests/shim -I. ../tests/test_logic.cpp channels.cpp announce.cpp voice_match.cpp voice_alarm.cpp weather_say.cpp place_find.cpp cities.cpp icons.cpp -o test_logic && ./test_logic

Podglad ekranow (zapisuje pliki .ppm w biezacym katalogu):
  g++ -std=gnu++17 -fpermissive -I../tests/shim -I. ../tests/preview.cpp ui.cpp channels.cpp announce.cpp icons.cpp wxicons.cpp -o preview && ./preview

Protokol SUPLA (<atrapa> = katalog z plikiem esp8266-compat.h zawierajacym '#define ICACHE_FLASH_ATTR'):
  gcc -c -w -DESP32 -DARDUINO -DARDUINO_ARCH_ESP32 -I<atrapa> -I. supla_common/*.c
  g++ -w -std=c++17 -DESP32 -DARDUINO -DARDUINO_ARCH_ESP32 -I<atrapa> -I. ../tests/test_proto.cpp supla_proto.cpp *.o -o test_proto && ./test_proto

Aktualizacja z internetu (<br> = katalog z plikami .o biblioteki BearSSL, <wydanie> = folder z tools/podpisz.py z wersja wyzsza niz w src/version.h):
  gcc -c -w -Ibr $(find br/bearssl -name '*.c')
  g++ -std=gnu++17 -fpermissive -w -I../tests/shim_upd -I../tests/shim -I. -Ibr ../tests/test_update.cpp <br>/*.o -o test_update && ./test_update <wydanie>

Logowanie bez wysylania hasla, porownanie C++, JS (node) i Pythona:
  g++ -std=gnu++17 -I. -Ibr ../tests/test_auth.cpp <br>/*.o -o test_auth && python3 ../tests/test_auth.py ./test_auth

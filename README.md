# Supla Watch – panel SUPLA na Waveshare ESP32-C6-Touch-LCD-1.83

![Supla Watch: lista kanałów, ekran bramy i wykres temperatury](grafiki/okladka.png)

Mały panel dotykowo-głosowy do SUPLA. Łączy się z serwerem SUPLA jak aplikacja na telefonie, pokazuje wybrane kanały ze stanem na żywo
i steruje nimi dotykiem oraz głosem.

- bramy, furtki, światła, ściemniacze, rolety, zawory, termostaty, termometry i czujniki, do 16 kanałów na ekranie,
- wykres temperatury z 24 godzin, 7 albo 30 dni,
- komendy głosowe po polsku i mówione komunikaty o zmianie stanu (opcjonalnie),
- wygaszacz z zegarem cyfrowym i pogodą,
- budzik i przypomnienia, ustawiane także głosem,
- ostrzeżenie, gdy brama, drzwi lub okno są za długo otwarte,
- instalacja z przeglądarki, ustawienia na stronie panelu, aktualizacja z internetu.

**[Zainstaluj z przeglądarki](https://lector81.github.io/SuplaWatch/)** · [Najnowsze wydanie](https://github.com/Lector81/SuplaWatch/releases/latest) · [Co się zmieniło](ZMIANY.md) · [Wesprzyj projekt](#wsparcie-projektu)

To projekt hobbystyczny, niezwiązany z producentem SUPLA. Działa na prawdziwej płytce i jest dalej rozwijany.

![Ekrany panelu: lista kanałów, budziki i przypomnienia, roleta, zegar i pogoda, termostat, wykres temperatury, ostrzeżenie o otwarciu, budzik](grafiki/ekrany.png)

## Instalacja z przeglądarki

Podłącz płytkę do komputera kablem USB-C i otwórz w Chrome, Edge lub Operze: **https://lector81.github.io/SuplaWatch/**. Strona wgrywa najnowsze
wydanie, bez instalowania programów na komputerze. Kasuje przy tym wszystko z płytki, także ustawienia.

## Pierwsze uruchomienie

1. Ekran pokazuje nazwę sieci **SuplaWatch-XXXX**. Połącz się z nią telefonem i otwórz `http://192.168.4.1`.
2. Nadaj hasło do strony (bez loginu, min. 8 znaków), wpisz sieć Wi-Fi, serwer SUPLA (np. `svr5.supla.org`) i e-mail konta. Zapisz.
3. W SUPLA Cloud, w zakładce **Aplikacje**, włącz rejestrację aplikacji. Gdy pojawi się „Supla Watch ESP32-C6”, przypisz jej identyfikator dostępu.
   Panel zobaczy tylko kanały z lokalizacji tego identyfikatora.
4. Po połączeniu otwórz stronę pod adresem z ekranu. Dopiero teraz widać resztę ustawień. Na stronie **Kanały** wybierz kanały i wpisz komendy głosowe.
   Kanały przypisane w SUPLA do innego kanału, np. czujnik bramy, nie są tam wymienione, bo ich stan widać przy kanale głównym.

![Strona Kanały: komendy głosowe, kolejność, ostrzeżenie o otwarciu i komunikaty](grafiki/strona-kanaly.png)

Sieć SuplaWatch-XXXX jest otwarta, a strona działa przez HTTP bez szyfrowania - konfiguruj panel w zaufanym miejscu.

## Aktualizacja

### Aktualizacja z internetu

Naciśnij **BOOT** i dotknij **Sprawdź**. Jeśli jest nowsza wersja, przycisk zmieni się w **Aktualizuj**. To samo jest na stronie „Aktualizacja”.
Panel sam niczego nie instaluje.

### Aktualizacja przez stronę

Strona **Aktualizacja** panelu przyjmuje plik `.bin` bez podłączania kabla. Wskaż `SuplaWatch.bin` z
[najnowszego wydania](https://github.com/Lector81/SuplaWatch/releases/latest) (plik `SuplaWatch_factory_0x0.bin` też zadziała, panel weźmie z niego właściwą część). Ustawienia, nagrania i historia zostają.

- Panel sprawdza, czy to program Supla Watch dla ESP32-C6, i sumę kontrolną całości. Nowa wersja zaczyna działać dopiero po poprawnym odebraniu.
- Jeśli nowa wersja zrestartuje się lub zawiesi w pierwszych 30 s, wraca poprzednia. Nie odłączaj zasilania przez pierwsze pół minuty po aktualizacji,
  bo to też cofnie zmianę.

Ustawienia ze starszej wersji (Wi-Fi, SUPLA, dwie bramy, ich komendy głosowe, opóźnienie) są przenoszone automatycznie.

## Ekran

- **Po włączeniu:** logo i stan Wi-Fi, adres IP oraz stan serwera. Po połączeniu z SUPLA zostaje sama lista kanałów. Ekran stanu
  wraca, gdy połączenie zniknie na dłużej niż 3 s, i zostaje do ponownego połączenia.
- **Kropki na ekranie stanu:** zielona = połączono, żółta = łączenie, pomarańczowa = brak konfiguracji, czerwona = brak połączenia. Bez połączenia ikony kanałów są szare.
- **Ikony:** kształt i kolor pokazują stan (zielona zamknięta, czerwona otwarta, pomarańczowa częściowo otwarta, żółte światło = włączone, szara = wyłączone
  lub offline, biała = SUPLA nie podaje stanu). Liczby są tylko przy pomiarach i procentach. Przy roletach procent oznacza zamknięcie.
- **Przewijanie:** palcem w górę i w dół.
- **Sterowanie:** przy każdym kanale (strona „Kanały”) wybierasz „Sterowanie na osobnym ekranie”:
  - włączone - **dotknięcie** kanału otwiera jego ekran,
  - wyłączone - **przytrzymanie 1 s** od razu steruje (brama otwórz/zamknij, furtka otwórz, światło włącz/wyłącz, roleta ruch/stop).
  Domyślnie włączone dla rolet i termostatów. Termometry zawsze otwierają wykres po dotknięciu.
- **Osobne ekrany:**
  - brama z czujnikiem: Otwórz i Zamknij (tylko gdy stan na to pozwala) oraz Impuls (zawsze, także zatrzymuje ruch); bez czujnika jeden przycisk,
  - furtka: Otwórz; światło, włącznik: Włącz / Wyłącz; zawór: Otwórz / Zamknij; czujnik: podgląd stanu,
  - roleta i ściemniacz: dodatkowo suwak co 5 % (działa po puszczeniu palca; odsunięcie palca od suwaka = rezygnacja),
  - termostat: pomiar, temperatura zadana co 0,5° (− / +, można przytrzymać), Wyłącz / Ręcznie / Program;
    dotknięcie zmierzonej temperatury otwiera wykres jego termometru (gest od dołu wraca do termostatu, drugi do listy),
  - termometr: wykres z 24 godzin, 7 albo 30 dni. Domyślny okres wybierasz na stronie „Ekran i dźwięk”, a dotknięcie wykresu przełącza go na chwilę.
- **Historia temperatury** pochodzi z SUPLA Cloud, tak jak w aplikacji na telefonie: panel prosi serwer SUPLA o tymczasowy token i pobiera brakujące
  pomiary po otwarciu wykresu (najczęściej co 5 minut). Nic nie trzeba konfigurować. Na czas pobierania panel nie słucha komend głosowych.
  Napis „zapis własny” oznacza, że Cloud był niedostępny i widać tylko to, co panel zapisał sam. Przyczyna jest w dzienniku (strona „System”).
- **Powrót do listy:** przesuń palcem od dołu ekranu do góry albo poczekaj minutę.
- Sterowanie dotykiem można całkiem wyłączyć na stronie „Ekran i dźwięk”; podgląd i wykresy działają nadal.
- **Przygaszanie:** domyślnie po 60 s. Pierwszy dotyk tylko rozjaśnia ekran.
- **Ekran stanu połączenia** (z adresem panelu): przesuń palcem od góry ekranu w dół. Zostaje, aż przesuniesz palcem od dołu do góry.
- **Gesty na liście kanałów:** w prawo = zegar i pogoda (z lewej), w lewo = strona aktualizacji (z prawej), od góry w dół = stan połączenia.
  Od dolnej krawędzi w górę = lista budzików i przypomnień, jeśli jakieś są. Powiadomienia wysuwają się z dołu same i znikają po naciśnięciu klawisza.
- **Klawisz BOOT:** krótko = strona aktualizacji, ponownie = powrót. Przytrzymanie 10 s pozwala przez 15 minut nadać nowe hasło do strony,
  po potwierdzeniu numerem i hasłem identyfikatora dostępu z SUPLA Cloud. Przytrzymanie 20 s kasuje **wszystkie** ustawienia. Nie trzymaj BOOT podczas włączania
  zasilania, bo płytka uruchomi się w trybie wgrywania.

## Sterowanie głosem

Powiedz słowo wywoławcze i komendę, np. „OK Supla, otwórz furtkę”. Każdy kanał ma dwie komendy (puste pole = wyłączona):

| Kanał | Komenda 1 | Komenda 2 |
|---|---|---|
| brama | otwórz | zamknij |
| furtka, drzwi | otwórz | otwórz (inne słowa) |
| światło, włącznik, ściemniacz, termostat | włącz | wyłącz |
| roleta, żaluzja, markiza | odsłoń | zasłoń |
| zawór | otwórz | zamknij |

**Bramy:** głos działa tylko wtedy, gdy czujnik pokazuje stan, z którego komenda ma sens. Przy stanie częściowym, nieznanym lub bez czujnika panel nic nie
wysyła, bo impuls mógłby zatrzymać albo odwrócić ruch bramy. „Otwórz obie bramy” otwiera drugą bramę po ustawionym czasie.

Gdy ta sama komenda jest przy dwóch kanałach, panel odpowie „niejednoznaczne” i nic nie zrobi. Na początek włącz **tryb testowy** na stronie „Głos”.

Panel stale słucha mikrofonu, a po wykryciu mowy wysyła do 7 s nagrania do **Groq (Whisper)** albo własnego serwera. Klucz Groq: console.groq.com.
Limit: 15 zapytań na minutę. Certyfikat Groq nie jest weryfikowany.

### Budzik i przypomnienia głosem

| Powiedz | Co się stanie |
|---|---|
| „OK Supla, obudź mnie jutro o siódmej” | budzik jutro o 7:00 |
| „OK Supla, ustaw budzik na 6:15 od poniedziałku do piątku” | budzik w dni robocze |
| „OK Supla, przypomnij za 20 minut o piekarniku” | przypomnienie za 20 minut |
| „OK Supla, przypomnij jutro o dziesiątej zadzwonić do mamy” | przypomnienie jutro o 10:00 |
| „OK Supla, wyłącz budzik” | wyłącza najbliższy budzik (tak samo „skasuj przypomnienie”) |

Panel powtarza na ekranie i głosem, co zrozumiał. Przypomnienie bez pory dnia trafia na najbliższą pasującą godzinę: „o trzeciej” powiedziane w południe to 15:00.
Budzik „o siódmej” to zawsze 7:00 rano; wieczorny ustawisz, mówiąc „o siódmej wieczorem”. Gdy budzik dzwoni, wyłącz go klawiszem, bo panel wtedy nie słucha.

### Pytanie o pogodę

| Powiedz | Panel odpowie |
|---|---|
| „OK Supla, jaka jest pogoda?” | „W Poznaniu jest pochmurno i jest 5,2 stopnia Celsjusza.” |
| „OK Supla, jaka będzie jutro pogoda?” | „Jutro w Poznaniu będzie pochmurno, od 2 do 7 stopni Celsjusza.” |

Zapytasz też o dzisiaj, pojutrze i dzień tygodnia oraz o inne miasto: „OK Supla, jaka będzie jutro pogoda w Warszawie?”. Panel zna ponad 3000 polskich miejscowości
(od 500 mieszkańców) i większe miasta w Europie; lista pochodzi z [GeoNames](https://www.geonames.org) (CC BY 4.0). Gdy kilka miejscowości nazywa się tak samo, wybiera największą. Miejscowość ustawiasz na stronie **Ekran i dźwięk**. Panel sam odmienia jej nazwę, a gdy zrobi to źle, wpisz własną
w polu „Miejscowość w zdaniu”. Gdy wygaszacz pokazuje własny czujnik z SUPLA, panel poda jego odczyt. Mówiona odpowiedź wymaga syntezy mowy, bez niej widać ją tylko na ekranie.

### Własny serwer rozpoznawania mowy (zamiast Groq)

Na stronie „Głos” można wpisać adres własnego serwera w sieci lokalnej (np. `http://192.168.8.50:8000`, opcjonalnie hasło).
Panel wysyła wtedy nagranie zwykłym HTTP bez szyfrowania zamiast do Groq. Serwer musi obsługiwać zapytanie
`POST /openai/v1/audio/transcriptions` w formacie API OpenAI. Puste pole adresu = Groq.

## Mówione komunikaty zwrotne

Po zmianie stanu panel mówi np. „Brama wjazdowa została otwarta.” albo „Oświetlenie podjazdu zostało zapalone.” - także wtedy, gdy zmiana przyszła
z telefonu lub pilota. Włączasz to suwakiem przy kanale na stronie **Kanały**. Końcówkę dobiera pierwsze słowo nazwy; własną treść możesz wpisać obok.
Komunikaty czekają w kolejce (do 8) i są odtwarzane jeden po drugim. Furtka lub brama bez czujnika: „Furtka: wysłano polecenie.”

Usługę wybierasz na stronie **Głos**:

- **Azure Speech** - głosy Zofia, Agnieszka, Marek. Utwórz w portal.azure.com zasób „Speech” (warstwa F0) i przepisz KEY 1 oraz region, np. `westeurope`.
- **ElevenLabs** - klucz API i ID głosu z elevenlabs.io.

Każde zdanie jest pobierane raz i potem działa bez internetu. Miejsce zapisu wybierasz na stronie „Głos”: **pamięć urządzenia** (ok. 1,3 MB, po zapełnieniu
czyszczona) albo **karta SD** (folder `/tts`, nazwy jak `Brama_wjazdowa_zostala_otwarta_1a2b3c4d.mp3`, nigdy nie czyszczony).
Gdy karta zawiedzie, panel zapisuje w pamięci urządzenia. Brakujące zdania panel pobiera sam po starcie.
Do usługi trafiają nazwy kanałów i treść komunikatów. Certyfikat serwera nie jest weryfikowany, więc podstawiony serwer mógłby przechwycić klucz.

Bez syntezy mowy panel nie mówi, tylko odtwarza krótkie sygnały po komendach głosowych.

### Powitanie po ruchu rolety

Na stronie **Głos** wybierz roletę i moment: gdy otworzy się całkowicie, zamknie całkowicie albo w obu przypadkach. Panel powie wtedy dzień tygodnia, godzinę
i aktualną pogodę dla ustawionej miejscowości. Domyślnie robi to tylko pierwszy raz w danym dniu. Po starcie panelu i powrocie połączenia samo odczytanie położenia rolety niczego nie uruchamia.

Głośnik podłącz do złącza MX1.25 (SPEAKER). Karta SD (opcjonalna): **FAT32, jedna partycja główna** (partycja rozszerzona/logiczna nie jest
obsługiwana). Głośność ustawiasz na stronie „Ekran i dźwięk”; tam i w `/log` widać też stan karty i wynik ostatniego odtwarzania.

## Wygaszacz: zegar i pogoda

Wygaszacz pokazuje zielony zegar cyfrowy, datę i aktualną pogodę. Wysuwa się z lewej po ustawionym czasie albo gdy przesuniesz palcem po liście w prawo.
Znika po dotknięciu, przy komunikacie i przy zmianie stanu kanału. Zmiana temperatury go nie chowa.

Na stronie **Ekran i dźwięk** ustaw „Wygaszacz po (s)” (0 = tylko gestem). Ten czas jest niezależny od przygaszania ekranu. Miejscowość wpisz w części
„Temperatura na wygaszaczu”, naciśnij „Szukaj”, wybierz ją z listy i zapisz. Bez miejscowości wygaszacz pokazuje sam zegar.

Pogodę panel pobiera co 20 minut z [Open-Meteo.com](https://open-meteo.com) (dane na licencji CC BY 4.0, bezpłatnie do użytku niekomercyjnego). Zapytanie idzie bez
szyfrowania i zawiera tylko położenie miejscowości zaokrąglone do około kilometra.

Zamiast pogody z internetu możesz wybrać **własny termometr z SUPLA** („Skąd pobierać”). Wygaszacz pokazuje wtedy samą temperaturę i nazwę czujnika, bez ikony
i opisu pogody, a panel łączy się z Open-Meteo tylko po pytaniu o pogodę głosem. Gdy czujnik jest niedostępny, widać napis „brak odczytu”.

## Drukarki 3D Bambu Lab

Panel może pokazywać stan drukarek z programu Bambu Lab Menager, który działa w sieci domowej (plik `/monitor.json`).

1. Na stronie **Połączenie**, w części **Drukarki 3D**, wpisz lokalny adres IP menedżera, np. `192.168.1.10:8088`. Panel odczytuje go co 10 s, także bez internetu. Nazwa domeny i adres z internetu nie działają.
2. Gdy karta pokazuje „brak połączenia” albo „brak dostępu”, naciśnij **Sprawdź odczyt**. Panel powie, na którym kroku jest problem. Jeśli panel i menedżer są w różnych sieciach (VLAN), zezwól w routerze na ruch z adresu panelu do menedżera.
3. Wybierz, kiedy karta drukarki ma być na liście: zawsze, gdy drukarka jest włączona (domyślnie) albo tylko podczas druku.

- Karta drukarki jest na początku listy. Dotknięcie otwiera ekran wydruku z linią postępu dookoła, a gest od dołu wraca do listy. Przesunięcie w bok pokazuje parametry i filament.
- Przy druku z AMS widać wszystkie sloty, a przy druku ze szpuli zewnętrznej tę szpulę. Jej rodzaj i kolor ustawiasz w drukarce; ilości drukarka nie zna.
- Kroki przygotowania, nadmuch, prędkość, średnica dyszy, Wi-Fi i szpula zewnętrzna wymagają aktualnej wersji Bambu Lab Menager.
- Gdy wydruk się skończy, zostanie przerwany albo drukarka czeka, panel pokazuje powiadomienie i gra sygnał. W czasie ciszy nocnej tylko na ekranie. Przy kilku drukarkach każda ma własne powiadomienie, a po „OK” pokazuje się następne.
- W czasie druku wygaszacz pokazuje postęp zamiast pogody.
- Panel tylko odczytuje dane, drukarką nie steruje. Pokazuje najwyżej trzy drukarki.

## Budzik i przypomnienia

Na stronie **Budzik** dodasz do 10 budzików i przypomnień. Zaznacz dni tygodnia, w które mają się powtarzać, albo wybierz jeden dzień. Bez dni i daty zadziałają raz,
o najbliższej takiej godzinie.

- **Budzik** dzwoni do naciśnięcia klawisza, najwyżej 10 minut. „Drzemka” odkłada go o ustawiony czas (domyślnie 10 min).
- **Przypomnienie** pokazuje treść i odzywa się 5 razy co minutę. Jednorazowe znika z listy po naciśnięciu „OK”.
- **Lista na ekranie:** przesuń palcem od dolnej krawędzi w górę. Dotknięcie pozycji włącza ją lub wyłącza.

Budzik i przypomnienia mają własną głośność i działają także przy wyłączonych dźwiękach, w czasie ciszy nocnej i bez połączenia z SUPLA. Panel bierze godzinę z internetu,
więc po zaniku prądu budzik zadziała dopiero po połączeniu z siecią. Przypomnienie, które wypadło, gdy panel był wyłączony, pokaże się po włączeniu (do doby po czasie).

## Ostrzeżenie o otwarciu

Panel może ostrzegać, gdy brama, furtka, drzwi lub okno są otwarte za długo. Kanał musi mieć czujnik otwarcia.

1. Na stronie **Kanały** włącz przy kanale „Ostrzegaj, gdy długo otwarte”.
2. Na stronie **Ekran i dźwięk** ustaw wspólny czas (1–120 min, domyślnie 10) i sygnał: gong, piski albo syrenę. „Odtwórz” gra wybrany sygnał na panelu.

Po przekroczeniu czasu ekran pokazuje, co jest otwarte i od kiedy, a sygnał powtarza się co minutę. Z włączoną syntezą mowy panel mówi też
np. „Brama wjazdowa jest nadal otwarta.” Ostrzeżenie wysuwa się z dołu. Klawisz „Wycisz” ucisza je do zamknięcia i ponownego otwarcia. W czasie **ciszy nocnej** ostrzeżenie
jest tylko na ekranie. Częściowe otwarcie liczy się jako otwarte. Po ponownym uruchomieniu panelu czas liczy się od nowa.

To przypomnienie, a nie system alarmowy: wymaga połączenia z SUPLA, a głośnik panelu jest mały.

## Ograniczenia

- Pomiar na ekranie termostatu widać, gdy jego termometr też jest dostępny dla panelu (ten sam identyfikator dostępu w SUPLA Cloud).
- Do 16 kanałów na ekranie; panel pamięta najwyżej 48 kanałów z SUPLA.
- „Zapisz” na stronach Kanały, Głos oraz Ekran i dźwięk, a także „Zapisz drukarki” działa od razu. Ponownego uruchomienia wymaga tylko zmiana Wi-Fi lub danych SUPLA.
- Strona panelu działa przez http. Hasło do niej nie jest wysyłane (logowanie jak w SCRAM-SHA-256) ani zapisywane, ale pozostałe dane, np. hasło
  Wi-Fi i klucze usług w chwili zapisu oraz ciasteczko sesji, idą siecią lokalną bez szyfrowania. Nie wystawiaj strony do internetu.
- Połączenia TLS nie weryfikują certyfikatu serwera. Pliki aktualizacji chroni za to podpis cyfrowy.
- Hasło do strony panelu nie jest nigdzie zapisane. W pamięci jest tylko klucz do jego sprawdzenia, z którego hasła nie da się wprost odczytać.
- Hasło Wi-Fi, opcjonalne hasło konta SUPLA i klucze usług głosowych panel musi znać, żeby się połączyć, dlatego są w pamięci flash niezaszyfrowane.
  Może je odczytać ktoś, kto podłączy płytkę do komputera. Przytrzymanie BOOT przez 20 s usuwa ustawienia z panelu,
  ale ślady haseł mogą zostać w pamięci. Przed oddaniem lub sprzedażą płytki skasuj ją całą, np. `esptool erase_flash`.

## Wsparcie projektu

Supla Watch jest darmowy. Jeśli Ci się przydaje i chcesz wesprzeć jego rozwój, możesz przekazać dowolną darowiznę:

- [PayPal](https://www.paypal.com/paypalme/Lector)
- [buycoffee.to](https://buycoffee.to/lector)

Darowizna jest dobrowolna i niczego nie odblokowuje: wszystkie funkcje są dostępne dla każdego. Dziękuję!

## Dla programistów

### Kompilacja i wgranie kablem

Wymagane: VS Code z PlatformIO albo `pip install platformio`.

```
pio run -t upload       # kompilacja i wgranie przez USB-C (zachowuje ustawienia)
pio device monitor      # podgląd logów
```

Plik `.pio/build/esp32c6/firmware.factory.bin` można też wgrać pod adres `0x0` przez https://espressif.github.io/esptool-js/ -
to **kasuje ustawienia** panelu.

### Źródło aktualizacji

Adres źródła jest wpisany na stałe w `src/version.h` (`UPDATE_URL`):

- `Lector81/SuplaWatch` (domyślnie) - najnowsze wydanie (Release) publicznego repozytorium na GitHubie,
- można go zmienić na `https://mojadomena.pl/folder` - zwykły serwer https, na którym leżą oba pliki.

### Wydanie nowej wersji

W wydaniu są dwa pliki: `SuplaWatch.bin` i podpisany opis `suplawatch.txt`. Panel instaluje tylko pliki podpisane kluczem prywatnym pasującym do
`src/update_key.h`, więc podmieniony plik zostanie odrzucony. Klucza prywatnego nie wolno umieszczać w repozytorium; bez niego nie da się wydać
aktualizacji dla paneli, które już działają.

**Wydanie nowej wersji na GitHubie:** zmień numer w `src/version.h`, opisz zmiany w `ZMIANY.md` i wyślij zmiany do repozytorium. Potem otwórz **Actions → Wydanie nowej wersji →
Run workflow**. Jeśli w Settings → Secrets and variables → Actions → **Variables** ustawisz `AUTO_WYDANIE` = `tak`, GitHub zrobi to sam po każdej zmianie numeru wersji. GitHub zbuduje, podpisze i opublikuje pliki. Wymaga to jednorazowo sekretu `PODPIS_KLUCZ` z całą zawartością klucza prywatnego
(Settings → Secrets and variables → Actions). Repozytorium musi być publiczne, bo panel pobiera pliki bez logowania.

**Ręcznie:** `python3 tools/podpisz.py .pio/build/esp32c6/firmware.bin klucz.pem wydanie`, a potem wyślij oba pliki z folderu `wydanie` na serwer.

**Własna wersja z własnym kluczem:** `openssl ecparam -name prime256v1 -genkey -noout -out klucz.pem` i wpisz jego część publiczną do `src/update_key.h`.

Stronę instalatora z przeglądarki buduje zadanie „Strona instalatora” po każdym wydaniu (raz trzeba włączyć Settings → Pages → Source: GitHub Actions).

## Licencja

- Do kodu SUPLA dochodzi dekoder MP3 Helix (RealNetworks RPSL/RCSL, katalog `src/libhelix-mp3`) i sterownik ES8311 (Apache-2.0, z przykładów Waveshare).
- Kod w `src/supla_common/` pochodzi z projektu SUPLA (AC SOFTWARE, GPL-2.0-or-later). Ten firmware, jako
  praca pochodna, również podlega GPL-2.0-or-later - do użytku własnego to bez znaczenia, ale przy udostępnianiu
  firmware'u trzeba udostępnić także źródła.

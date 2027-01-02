# Co się zmieniło

## 1.14.1
- Nowy przycisk **„Sprawdź odczyt”** przy adresie drukarek (strona „Połączenie”). Pokazuje krok po kroku, czy panel łączy się z maszyną, czy dostaje plik `monitor.json` i czy są w nim dane drukarki, a gdy coś nie działa, co sprawdzić.
- Komunikat na ekranie i w dzienniku rozróżnia odrzucone połączenie od braku odpowiedzi.

## 1.14.0
- Nowość: **drukarki 3D Bambu Lab**. Panel pokazuje na początku listy kartę drukarki z postępem. Dotknięcie otwiera ekran z linią postępu dookoła, a przesunięcie w bok - parametry i filament (AMS albo szpula zewnętrzna).
- W czasie przygotowania druku widać kroki: co już zrobione, co trwa i co jeszcze przed drukarką.
- Gdy wydruk się skończy, zostanie przerwany albo drukarka czeka (np. na filament), panel pokazuje powiadomienie i gra sygnał. W czasie ciszy nocnej tylko na ekranie.
- W czasie druku wygaszacz pokazuje postęp zamiast pogody.
- Dane pochodzą z programu Bambu Lab Menager w sieci domowej. Jego lokalny adres IP i to, kiedy karta jest widoczna, ustawiasz na stronie „Połączenie”. Bez adresu nic się nie zmienia.
- Przy kilku drukarkach każda ma własne powiadomienie. Po „OK” pokazuje się następne.

## 1.12.0
- Nowość: **pogoda w innym mieście**. „OK Supla, jaka będzie jutro pogoda w Warszawie?” – „Jutro w Warszawie będzie pochmurno, od 2 do 7 stopni Celsjusza.” Działa też „jaka jest pogoda w Krakowie” i dni tygodnia.
- Panel zna ponad 3000 polskich miejscowości i większe miasta w Europie. Gdy jakiejś nie zna, mówi o tym zamiast podawać pogodę dla Twojej.

## 1.11.0
- Nowość: **powitanie po ruchu rolety**. Gdy wybrana roleta otworzy się albo zamknie całkowicie, panel powie np. „Dzień dobry. Dziś mamy niedzielę, jest godzina 9:32. W Poznaniu jest słonecznie i jest 15 stopni Celsjusza.” Wieczorem wita słowami „Dobry wieczór”.
- Roletę i moment wybierasz na stronie „Głos”. Jest tam też przycisk próby.

## 1.10.0
- Nowość: **zapytaj o pogodę głosem**. „OK Supla, jaka jest pogoda?” – panel odpowie np. „W Poznaniu jest pochmurno i jest 5,2 stopnia Celsjusza.” „OK Supla, jaka będzie jutro pogoda?” – „Jutro w Poznaniu będzie pochmurno, od 2 do 7 stopni Celsjusza.” Działa też „pojutrze” i dni tygodnia.
- Panel sam odmienia nazwę miejscowości. Na stronie „Ekran i dźwięk” możesz ją poprawić.
- Gdy na wygaszaczu masz własny czujnik, w odpowiedzi usłyszysz jego odczyt.
- Dłuższe komunikaty odtwarzają się także wtedy, gdy brakuje wolnej pamięci.

## 1.9.5
- Zapis na stronach „Ekran i dźwięk” i „Głos” nie wybudza już ekranu i nie chowa wygaszacza. Nowa temperatura pojawia się na nim od razu.
- Ekran rozjaśnia się tylko po zmianie jasności, a do listy wraca po zapisie kanałów albo zmianie sterowania dotykiem.

## 1.9.4
- Nowość: temperatura na wygaszaczu może pochodzić z **Twojego termometru w SUPLA** zamiast z internetu. Wygaszacz pokazuje wtedy samą temperaturę dużymi cyframi i nazwę czujnika, bez ikony i opisu pogody. Wybierasz to na stronie „Ekran i dźwięk”.

## 1.9.3
- Temperatura na wygaszaczu ma teraz jedno miejsce po przecinku, np. 5,5°. Wcześniej była zaokrąglana do pełnych stopni.
- Pogoda odświeża się dalej także po nieudanej aktualizacji programu.

## 1.9.2
- Mówione potwierdzenie budzika i próba głosu działają także zaraz po chwilowym błędzie syntezy mowy. Wcześniej panel milczał wtedy przez minutę.
- Po chwilowym błędzie sieci panel od razu pobiera zdanie jeszcze raz, a powód milczenia zapisuje w dzienniku.

## 1.9.1
- Głosowe ustawianie budzika działa także wtedy, gdy rozpoznawanie mowy przekręci jedną literę, np. „buzik” zamiast „budzik”.
- Rozumie też „zbudź mnie”, „pobudka”, „ustaw alarm na…” i godzinę zapisaną bez kropki („1230”).

## 1.9.0
- Nowość: **budzik i przypomnienia ustawiane głosem**, np. „OK Supla, obudź mnie jutro o siódmej” albo „OK Supla, przypomnij za 20 minut o piekarniku”.
- Panel powtarza na ekranie i głosem, co zrozumiał. „OK Supla, wyłącz budzik” wyłącza najbliższy.
- Nagranie komendy może trwać do 7 s zamiast 4 s.

## 1.8.0
- Nowość: **budzik i przypomnienia**, razem do 10 pozycji. Dodajesz je na nowej stronie „Budzik”: godzina, dni tygodnia albo jedna data i treść.
- Budzik wysuwa się z dołu z klawiszami **Drzemka** i **Wyłącz**, przypomnienie z klawiszami **Za 10 min** i **OK**. Z włączoną syntezą mowy panel odczytuje treść.
- Przesunięcie palca od dolnej krawędzi w górę pokazuje listę budzików i przypomnień z przełącznikami. Gdy nic nie jest ustawione, z dołu nic się nie wysuwa.
- Osobny sygnał budzika i przypomnienia, własna głośność i długość drzemki. Działają także przy wyłączonych dźwiękach, w ciszy nocnej i bez połączenia z SUPLA.

## 1.7.0
- Strona aktualizacji wysuwa się z prawej: po naciśnięciu BOOT albo gdy przesuniesz palcem po liście w lewo. Chowa się gestem w prawo.
- Ostrzeżenie o otwarciu wysuwa się z dołu i ma klawisz **Wycisz**. Zjeżdża w dół po jego naciśnięciu albo po zamknięciu. Dotknięcie poza klawiszem nic nie robi.
- Poprawka: temperatura ustawiona na termostacie tuż przed naciśnięciem BOOT nie przepada.

## 1.6.0
- Nowość: **wygaszacz z zielonym zegarem cyfrowym, datą i pogodą**. Wysuwa się z lewej po ustawionym czasie albo gestem: przesuń palcem po liście w prawo.
- Znika w lewo po dotknięciu, komunikacie i zmianie stanu kanału (poza temperaturą). Dotknięcie wygaszacza niczym nie steruje.
- Czas wygaszacza (osobny od przygaszania, domyślnie wyłączony) i miejscowość ustawiasz na stronie „Ekran i dźwięk”. Pogoda pochodzi z Open-Meteo.com i nie wymaga konta ani klucza.
- Przesunięcie palca w bok przerywa przytrzymanie kanału, więc nie uruchomi go przypadkiem.

## 1.5.0
- Nowość: **ostrzeżenie o otwarciu**. Gdy brama, furtka, drzwi lub okno są otwarte dłużej niż ustawiony czas, panel pokazuje ostrzeżenie i co minutę gra sygnał,
  aż do zamknięcia albo dotknięcia ekranu. Z włączoną syntezą mowy mówi też, co jest otwarte.
- Włączasz je przy kanale na stronie „Kanały”. Wspólny czas (1–120 min), sygnał do wyboru (gong, piski, syrena) i ciszę nocną ustawiasz na stronie „Ekran i dźwięk”.

## 1.4.4
- Poprawka: jeden z przypisanych kanałów, na przykład czujnik bramy, nadal był widoczny na stronie „Kanały”. Panel gubił pierwsze powiązanie z listy przysłanej przez serwer.
  Jeśli było to powiązanie termometru z termostatem, w wersji 1.4.3 mogło też zabraknąć pomiaru na ekranie termostatu.

## 1.4.3
- Strona „Kanały” pokazuje tylko kanały główne. Kanały przypisane w SUPLA do innego kanału (czujnik bramy, termometr termostatu, licznik przekaźnika)
  nie są już wymienione osobno. Wybrane wcześniej zostają na liście, dopóki nie zostaną odznaczone.

## 1.4.2
- Ekran stanu połączenia pokazuje siłę Wi-Fi kreskami obok nazwy sieci.

## 1.4.1
- Nadawanie nowego hasła: dokładniejsza podpowiedź, który numer i hasło z SUPLA Cloud wpisać, oraz jaśniejsze komunikaty.

## 1.4.0
- Zapomniane hasło do strony: przytrzymanie BOOT przez 10 s nie kasuje już hasła, tylko na 15 minut pozwala nadać nowe. Trzeba to potwierdzić
  numerem i hasłem identyfikatora dostępu z SUPLA Cloud. Do tego czasu działa stare hasło.
- Przytrzymanie BOOT przez 20 s kasuje wszystkie ustawienia panelu. Ekran wcześniej ostrzega i odlicza.

## 1.3.1
- Bezpieczniejsze logowanie do strony: hasło nie jest już wysyłane przez sieć, ani przy logowaniu, ani przy jego ustawianiu.
- Panel nie przechowuje hasła, tylko klucz do jego sprawdzenia. Dotychczasowe hasło działa dalej.
- Po tej aktualizacji trzeba raz zalogować się ponownie.

## 1.3.0
- Strona „Kanały”: duże, dobrze widoczne przyciski do zmiany kolejności na liście.
- Ciemny wygląd pól wyboru i innych elementów strony.

## 1.2.9
- Aktualizacja uruchomiona ze strony: ekran panelu też pokazuje postęp i ewentualny błąd.

## 1.2.8
- „Odwróć logikę czujnika” jest tylko przy bramach, furtkach, drzwiach i czujnikach dwustanowych, a nie przy pomiarach.

## 1.2.7
- Usunięte gotowe nagrania MP3 dla bram. Komunikaty mówi tylko synteza mowy (Azure lub ElevenLabs).

## 1.2.6
- Wykres otwarty z ekranu termostatu nie zamyka się od razu.

## 1.2.5
- Pewniejsze rozpoznawanie dotknięć.
- Wykres termostatu otwiera dotknięcie zmierzonej temperatury.

## 1.2.4
- Wykres temperatury dostępny z ekranu termostatu.

## 1.2.3
- Przerwane pobieranie aktualizacji jest wznawiane od miejsca przerwania.
- Numer wersji na ekranie stanu połączenia.

## 1.2.2
- Ekran stanu połączenia zostaje, aż zwiniesz go gestem od dołu.

## 1.2.1
- Aktualizacja z internetu z ekranu panelu (klawisz BOOT) i ze strony.

#include "cities.h"
// Wygenerowane z danych GeoNames (geonames.org, CC BY 4.0): polskie miejscowosci od 500 mieszkancow i wieksze miasta Europy,
// od najwiekszych. Nazwy rozdzielone zerem, polozenie w setnych stopnia (szerokosc, dlugosc).
const int kCityCount = 3363, kCityBig = 314, kCityMid = 790;
const char kCityNames[] =
  "Warszawa\0Kraków\0Wrocław\0Łódź\0Poznań\0Gdańsk\0Szczecin\0Lublin\0Bydgoszcz\0Białystok\0Katowice\0Gdynia\0"
  "Częstochowa\0Sosnowiec\0Radom\0Gliwice\0Rzeszów\0Toruń\0Kielce\0Zabrze\0Bytom\0Bielsko-Biała\0Olsztyn\0Ruda Śląska\0"
  "Rybnik\0Tychy\0Białołeka\0Opole\0Elbląg\0Płock\0Wałbrzych\0Włocławek\0Zielona Góra\0Tarnów\0Dąbrowa Górnicza\0Gorzów Wielkopolski\0"
  "Chorzów\0Kalisz\0Koszalin\0Legnica\0Słupsk\0Jaworzno\0Jastrzębie Zdrój\0Grudziądz\0Nowy Sącz\0Konin\0Piotrków Trybunalski\0Inowrocław\0"
  "Lubin\0Jelenia Góra\0Siedlce\0Piła\0Ostrowiec Świętokrzyski\0Siemianowice Śląskie\0Ostrów Wielkopolski\0Mysłowice\0Stargard\0Pabianice\0Gniezno\0Suwałki\0"
  "Tomaszów Mazowiecki\0Przemyśl\0Stalowa Wola\0Zamość\0Kędzierzyn-Koźle\0Głogów\0Wrzeszcz\0Leszno\0Żory\0Bełchatów\0Łomża\0Tarnowskie Góry\0"
  "Świdnica\0Chełm\0Tczew\0Piekary Śląskie\0Mielec\0Racibórz\0Będzin\0Zgierz\0Biała Podlaska\0Ełk\0Świętochłowice\0Pruszków\0"
  "Ostrołęka\0Starachowice\0Zawiercie\0Żoliborz\0Legionowo\0Tarnobrzeg\0Puławy\0Wodzisław Śląski\0Skarżysko-Kamienna\0Skierniewice\0Kutno\0Krosno\0"
  "Dębica\0Nysa\0Starogard Gdański\0Wejherowo\0Ciechanów\0Rumia\0Radomsko\0Zduńska Wola\0Sieradz\0Kołobrzeg\0Otwock\0Bieńczyce\0"
  "Żyrardów\0Świnoujście\0Bolesławiec\0Nowa Sól\0Świdnik\0Chrzanów\0Knurów\0Sanok\0Mikołów\0Chojnice\0Żary\0Szczecinek\0"
  "Sochaczew\0Brzeg\0Jasło\0Olkusz\0Kwidzyn\0Mińsk Mazowiecki\0Oleśnica\0Malbork\0Wołomin\0Piaseczno\0Włochy\0Kraśnik\0"
  "Cieszyn\0Jarosław\0Lębork\0Sopot\0Czechowice-Dziedzice\0Police\0Czeladź\0Oświęcim\0Dzierżoniów\0Nowy Targ\0Ostróda\0Myszków\0"
  "Zgorzelec\0Oława\0Iława\0Żywiec\0Karłowice-Różanka\0Ołbin\0Łuków\0Śrem\0Kabaty\0Giżycko\0Ujeścisko-Łostowice\0Łowicz\0"
  "Augustów\0Turek\0Mława\0Bielawa\0Krotoszyn\0Bochnia\0Swarzędz\0Grzegórzki\0Czerwionka-Leszczyny\0Września\0Gorlice\0Gierłoż\0"
  "Nowy Dwór Mazowiecki\0Kętrzyn\0Brodnica\0Zakopane\0Piecki-Migowo\0Biłgoraj\0Grodzisk Mazowiecki\0Wyszków\0Bielsk Podlaski\0Luboń\0Szczytno\0Kluczbork\0"
  "Wałcz\0Świecie\0Żagań\0Kłodzko\0Wągrowiec\0Jarocin\0Pszczyna\0Sandomierz\0Nowa Ruda\0Gądów-Popowice Południowe\0Białogard\0Kościan\0"
  "Jawor\0Lubliniec\0Skawina\0Pruszcz Gdański\0Koło\0Bartoszyce\0Ząbki\0Środmieście\0Prudnik\0Kościerzyna\0Piastów\0Świebodzice\0"
  "Marki\0Zambrów\0Lubartów\0Grajewo\0Drzetowo-Grabowo\0Ostrów Mazowiecka\0Opoczno\0Goleniów\0Lubań\0Płońsk\0Hajnówka\0Łaziska Górne\0"
  "Mrągowo\0Andrychów\0Rembertów\0Rydułtowy\0Gajowice\0Świebodzin\0Środa Wielkopolska\0Kamienna Góra\0Łęczna\0Wrzeszcz Dolny\0Wieluń\0Polkowice\0"
  "Rawicz\0Gryfino\0Krzyki-Partynice\0Działdowo\0Wrzeszcz Górny\0Gostyń\0Końskie\0Ozorków\0Chełmno\0Przedmieście Oławskie\0Aleksandrów Łódzki\0Tomaszów Lubelski\0"
  "Strzelce Opolskie\0Wesoła\0Berlin\0Londyn\0Paryż\0Rzym\0Madryt\0Lizbona\0Praga\0Wiedeń\0Bratysława\0Budapeszt\0"
  "Wilno\0Ryga\0Tallin\0Helsinki\0Sztokholm\0Oslo\0Kopenhaga\0Amsterdam\0Bruksela\0Luksemburg\0Dublin\0Edynburg\0"
  "Manchester\0Ateny\0Sofia\0Bukareszt\0Belgrad\0Zagrzeb\0Lublana\0Kijów\0Lwów\0Kowno\0Monachium\0Hamburg\0"
  "Frankfurt\0Kolonia\0Drezno\0Lipsk\0Dortmund\0Hanower\0Brema\0Barcelona\0Walencja\0Malaga\0Sewilla\0Mediolan\0"
  "Wenecja\0Florencja\0Neapol\0Turyn\0Bolonia\0Marsylia\0Lyon\0Nicea\0Genewa\0Zurych\0Berno\0Brno\0"
  "Ostrawa\0Koszyce\0Stambuł\0Antalya\0Split\0Dubrownik\0Odessa\0Dubaj\0Tokio\0Pekin\0Chicago\0Toronto\0"
  "Sydney\0Nowy Jork\0Pionki\0Orunia Górna-Gdańsk Południe\0Chodzież\0Bieruń\0Nakło nad Notecią\0Krasnystaw\0Kęty\0Wadowice\0Pisz\0Sokółka\0"
  "Pułtusk\0Pyskowice\0Gostynin\0Sierpc\0Trzebinia\0Wieliczka\0Międzyrzecz\0Hrubieszów\0Szamotuły\0Łask\0Szczepin\0Orzesze\0"
  "Sulejówek\0Złotów\0Braniewo\0Konstantynów Łódzki\0Krapkowice\0Łańcut\0Sokołów Podlaski\0Reda\0Sulechów\0Oborniki\0Józefów\0Libiąż\0"
  "Kostrzyn nad Odrą\0Dęblin\0Rawa Mazowiecka\0Myślenice\0Kobyłka\0Pleszew\0Słubice\0Zielonka\0Radlin\0Radzionków\0Międzyrzec Podlaski\0Busko-Zdrój\0"
  "Kozienice\0Trzcianka\0Brzesko\0Jędrzejów\0Boguszów-Gorce\0Bytów\0Gryfice\0Przasnysz\0Nowogard\0Gubin\0Rypin\0Konstancin-Jeziorna\0"
  "Lidzbark Warmiński\0Bogatynia\0Łapy\0Namysłów\0Lędziny\0Ustka\0Staszów\0Strzegom\0Radzyń Podlaski\0Świerczewo\0Osowa\0Olecko\0"
  "Garwolin\0Przeworsk\0Milanówek\0Różanka-Polanka\0Choszczno\0Świdwin\0Ustroń\0Nisko\0Złotoryja\0Łęczyca\0Siemiatycze\0Chełmża\0"
  "Jelcz Laskowice\0Łomianki\0Jelcz\0Ropczyce\0Nowy Tomyśl\0Solec Kujawski\0Głuchołazy\0Głowno\0Ząbkowice Śląskie\0Kartuzy\0Cieplice Śląskie Zdrój\0Lubsko\0"
  "Władysławowo\0Grójec\0Nowy Dwór\0Lipno\0Kępno\0Skoczów\0Koźle\0Morąg\0Limanowa\0Nidzica\0Oliwa\0Słupca\0"
  "Wschowa\0Ostrzeszów\0Barlinek\0Chojnów\0Stabłowice\0Pszów\0Żnin\0Szerszenie\0Leżajsk\0Wąbrzeźno\0Przedmieście Świdnickie\0Grodzisk Wielkopolski\0"
  "Dębno\0Gołdap\0Głubczyce\0Wolsztyn\0Tuchola\0Sławno\0Zdzieszowice\0Człuchów\0Koluszki\0Złocieniec\0Darłowo\0Dąbie\0"
  "Grabiszyn-Grabiszynek\0Włodawa\0Muchobór Wielki\0Rabka-Zdrój\0Golub-Dobrzyń\0Kłobuck\0Pyrzyce\0Zlote Lany\0Maślice\0Szprotawa\0Góra\0Lubaczów\0"
  "Węgrów\0Brzeg Dolny\0Mogilno\0Wolin\0Strzelin\0Mosina\0Brwinów\0Aleksandrów Kujawski\0Brzeziny\0Wołów\0Krynica-Zdrój\0Pasłęk\0"
  "Trzebnica\0Błonie\0Krosno Odrzańskie\0Szydłowiec\0Myślibórz\0Zgorzelisko\0Kozy\0Węgorzewo\0Janów Lubelski\0Pińczów\0Miechów\0Czarnków\0"
  "Nowa Dęba\0Wronki\0Puck\0Wisła\0Milicz\0Biskupin\0Dąbrowa Tarnowska\0Drawsko Pomorskie\0Grabiszynek\0Warka\0Nowe Miasto Lubawskie\0Międzychód\0"
  "Koronowo\0Miastko\0Brzeźno Gdańskie\0Brzeszcze\0Bukowno\0Kowary\0Rogoźno\0Niedobczyce\0Ciechocinek\0Syców\0Góra Kalwaria\0Zakrzów\0"
  "Włoszczowa\0Kolno\0Łobez\0Mońki\0Drezdenko\0Dobre Miasto\0Wapienica\0Kolbuszowa\0Bystrzyca Kłodzka\0Biskupiec\0Trzebiatów\0Karczew\0"
  "Parczew\0Kokoszki\0Olesno\0Kudowa-Zdrój\0Sulęcin\0Poniatowa\0Skwierzyna\0Wielki Kack\0Murowana Goślina\0Maków Mazowiecki\0Strzelce Krajeńskie\0Krzeszowice\0"
  "Ozimek\0Pawłowice\0Blachownia\0Nadarzyn\0Nowy Dwór Gdański\0Sucha Beskidzka\0Sztum\0Kożuchów\0Lwówek Śląski\0Ryki\0Ustrzyki Dolne\0Czarna Białostocka\0"
  "Suchanino\0Kruszwica\0Wasilków\0Orneta\0Pieszyce\0Czersk\0Niepołomice\0Jagodno\0Ziębice\0Lubawa\0Sępólno Krajeńskie\0Szubin\0"
  "Wysokie Mazowieckie\0Suchedniów\0Janikowo\0Wolbrom\0Puszczykowo\0Tarnogaj\0Chełmek\0Kamień Pomorski\0Żuromin\0Żychlin\0Opalenica\0Kostrzyn\0"
  "Stary Sącz\0Wojkowice\0Środa Śląska\0Hałcnów\0Radzymin\0Opole Lubelskie\0Strzyżów\0Poręba\0Wieruszów\0Połczyn-Zdrój\0Pobiedziska\0Kalety\0"
  "Grodków\0Podjuchy\0Mierzyn\0Prabuty\0Jastrowie\0Oborniki Śląskie\0Zawadzkie\0Pelplin\0Karpackie\0Ożarów Mazowiecki\0Komorowice Krakowskie\0Chocianów\0"
  "Lidzbark\0Połaniec\0Praszka\0Paczków\0Imielin\0Zwoleń\0Gorzyce\0Zelów\0Osiek\0Bieruń Nowy\0Trzemeszno\0Poddębice\0"
  "Brzozów\0Witkowo\0Pniewy\0Sępolno\0Barcin\0Olsztynek\0Muchobór Mały\0Mszana Dolna\0Tłuszcz\0Brętowo\0Nasielsk\0Kleczków\0"
  "Chojna\0Białobrzegi\0Barczewo\0Wojszyce\0Gniewkowo\0Łosice\0Kórnik\0Zbąszyń\0Łazy\0Tuszyn\0Raszyn\0Sędziszów Małopolski\0"
  "Mikuszowice\0Sierakowice\0Bolszewo\0Luzino\0Miasteczko Śląskie\0Gądów Mały\0Kamienica\0Szklarska Poręba\0Polanica-Zdrój\0Bełżyce\0Ołtaszyn\0Skarszewy\0"
  "Czaplinek\0Łodygowice\0Sobótka\0Sławków\0Głuszyca\0Stare Bielsko\0Rakszawa\0Gryfów Śląski\0Twardogóra\0Witnica\0Opatów\0Sędziszów\0"
  "Rudnik nad Sanem\0Gniew\0Piława Górna\0Pajęczno\0Jaworze\0Żarów\0Kłodawa\0Tuchów\0Koźmin Wielkopolski\0Sianów\0Maślice Małe\0Jabłonna\0"
  "Żmigród\0Wilkowice\0Piechowice\0Żukowo\0Rzepin\0Przemków\0Łochów\0Lubawka\0Księże\0Sułkowice\0Sulejów\0Goczałkowice Zdrój\0"
  "Koniecpol\0Niemodlin\0Kietrz\0Krzyż Wielkopolski\0Lipnik\0Beskidzkie\0Ksawerów\0Mszczonów\0Nowa Sarzyna\0Działoszyn\0Wołczyn\0Zawoja\0"
  "Stronie Śląskie\0Przysucha\0Dobczyce\0Proszowice\0Lądek-Zdrój\0Nowe\0Buk\0Korczyna\0Sieraków\0Gogolin\0Wieleń\0Dynów\0"
  "Matarnia\0Dąbrowa Białostocka\0Czarne\0Szczawnica\0Terespol\0Lewin Brzeski\0Orzysz\0Grybów\0Białe Błota\0Więcbork\0Strzelno\0Stąporków\0"
  "Klucze\0Sejny\0Ścinawa\0Plewiska\0Szczyrk\0Brenna\0Karlino\0Boguchwała\0Grudki\0Biała Krakowska\0Pieńsk\0Murcki\0"
  "Piwniczna-Zdrój\0Górne Przedmieście\0Pakość\0Radziejów\0Głogówek\0Maków Podhalański\0Lipsko\0Lesko\0Kazimierza Wielka\0Chełm Śląski\0Jedlicze\0Stęszew\0"
  "Susz\0Szczawno-Zdrój\0Pilczyce\0Kuźniki\0Księże Małe-Księże Wielkie\0Czaniec\0Śmigiel\0Dzierzgoń\0Chocznia\0Międzyzdroje\0Kuźnia Raciborska\0Radymno\0"
  "Głogów Małopolski\0Choroszcz\0Czerwonak\0Kąty Wrocławskie\0Siewierz\0Lesznowola\0Złotniki\0Jeżowe\0Leszczyny\0Bolków\0Bychawa\0Ornontowice\0"
  "Gościcino\0Stryszawa\0Wyrzysk\0Szczebrzeszyn\0Słoneczne\0Debrzno\0Jaworzyna Śląska\0Szczytna\0Reszel\0Małkinia Górna\0Jordanów\0Oleszyce\0"
  "Otmuchów\0Markłowice\0Żołynia\0Komorniki\0Strzałkowo\0Komorów\0Zagórz\0Iłża\0Nowogród Bobrzański\0Janowiec Wielkopolski\0Mysłakowice\0Czempiń\0"
  "Strzyża\0Zbąszynek\0Bierutów\0Jedlina-Zdrój\0Zebrzydowice\0Ludwin\0Piotrków Kujawski\0Muszyna\0Wieprz\0Krzemieniewo\0Karpacz\0Jadowniki\0"
  "Nowe Skalmierzyce\0Odolanów\0Ciechanowiec\0Brzeziny Śląskie\0Górowo Iławeckie\0Pcim\0Istebna\0Łaskarzew\0Duszniki-Zdrój\0Sołtysowice\0Jasienica\0Budzyń\0"
  "Strachocin-Wojnów\0Zator\0Czarny Bór\0Jabłonka\0Rędziny\0Olszyna\0Jabłoń Dąbrowa\0Brusy\0Ruciane-Nida\0Kcynia\0Żurawica\0Kobiór\0"
  "Bulowice\0Ożarów\0Zabierzów\0Raciąż\0Pisarzowice\0Leśna\0Krośniewice\0Słopnice\0Bielsko Południe\0Śliwice\0Biecz\0Radziechowy\0"
  "Pilzno\0Supraśl\0Brześć Kujawski\0Korsze\0Gdów\0Kobylnica\0Dobrzeń Wielki\0Zduny\0Świeradów-Zdrój\0Wożniki\0Józefosław\0Mieroszów\0"
  "Krzepice\0Rejowiec Fabryczny\0Koszęcin\0Ogrodzieniec\0Ligota\0Łabiszyn\0Milówka\0Kalwaria Zebrzydowska\0Poraj\0Bestwina\0Bytom Odrzański\0Nowy Staw\0"
  "Jasień\0Golina\0Cięcina\0Suchy Las\0Bobolice\0Zawidów\0Żarki\0Lipowa\0Resko\0Borne Sulinowo\0Mrocza\0Słomniki\0"
  "Pietrzykowice\0Humniska\0Tułowice\0Kazimierz Biskupi\0Pilawa\0Siechnice\0Gilowice\0Szamocin\0Chęciny\0Żabno\0Siepraw\0Tarnowo Podgórne\0"
  "Węgierska Górka\0Aniołki\0Kleczew\0Kadzidło\0Wojska Polskiego\0Nałęczów\0Biały Dunajec\0Sułoszowa\0Kamieniec Ząbkowicki\0Czerwieńsk\0Suszec\0Babimost\0"
  "Lipa Piotrowska\0Szczucin\0Lipiany\0Mirsk\0Hel\0Skaryszew\0Raba Wyżna\0Kalisz Pomorski\0Buczkowice\0Rybie\0Markowa\0Jodłowa\0"
  "Lipnica Wielka\0Jeleśnia\0Giedlarowa\0Płoty\0Kopernika\0Żelechów\0Kowalewo Pomorskie\0Krobia\0Gąbin\0Pszczółki\0Goleszów\0Sława\0"
  "Nowogrodziec\0Biała Piska\0Serock\0Dobrodzień\0Celestynów\0Cmolas\0Baniocha\0Płaza\0Osiek nad Notecią\0Przeciszów\0Wielopole Skrzyńskie\0Sokołów Małopolski\0"
  "Skoki\0Witaszyce\0Żerniki\0Ropa\0Drzewica\0Wierzbica\0Przysietnica\0Strzebiń\0Wojcieszów\0Osielsko\0Chmielnik\0Jastarnia\0"
  "Świerklany Górne\0Grunwaldzkie\0Tarczyn\0Niedrzwica Duża\0Hyżne\0Kościelisko\0Spytkowice\0Jankowice Rybnickie\0Iłowa\0Małogoszcz\0Bystra\0Śródmieście Bielsko\0"
  "Pęczniew\0Ujście\0Borzęcin\0Targanice\0Nowe Miasto nad Pilicą\0Porąbka\0Mikołajki\0Podkowa Leśna\0Szczekociny\0Okonek\0Nakło\0Brańsk\0"
  "VII Dwór\0Tarnów Opolski\0Polanka Wielka\0Opatówek\0Wola Żarczycka\0Świerklaniec\0Lubomia\0Chybie\0Andrespol\0Przedbórz\0Kępice\0Barwice\0"
  "Jejkowice\0Gierałtowice\0Łeba\0Prochowice\0Ośno Lubuskie\0Roczyny\0Rytro\0Radgoszcz\0Krościenko Wyżne\0Czemierniki\0Besko\0Kiełczów\0"
  "Jugów\0Pruchnik\0Jedlnia-Letnisko\0Byczyna\0Jabłonowo Pomorskie\0Skrzyszów\0Kargowa\0Nowa Wieś\0Skała\0Toszek\0Michałowo\0Małomice\0"
  "Sompolno\0Krajenka\0Tworóg\0Czarny Dunajec\0Kosina\0Przeróbka\0Koniaków\0Rymanów\0Gołkowice\0Skórcz\0Mieszkowice\0Miłosław\0"
  "Mszana\0Górki Wielkie\0Szczuczyn\0Nowa Wola\0Halinów\0Mnich\0Skępe\0Osobnica\0Lubicz Górny\0Wojnicz\0Poronin\0Dolne Przedmieście\0"
  "Krasne\0Kłaj\0Blizne\0Jemielnica\0Krościenko nad Dunajcem\0Unisław\0Kowal\0Kazimierz Dolny\0Kock\0Maślice Wielkie\0Kobiernice\0Pogwizdów\0"
  "Rybarzowice\0Złoczew\0Rajcza\0Tenczynek\0Świerklany Dolne\0Strumień\0Kotlin\0Wierzawice\0Mazańcowice\0Radoszyce\0Łososina Dolna\0Brzóza Królewska\0"
  "Żernica\0Warta\0Balin\0Gozdnica\0Tarnogród\0Tyczyn\0Jeziorany\0Kolonowskie\0Gołańcz\0Wieliszew\0Tuliszków\0Haczów\0"
  "Rzgów\0Mrozy\0Przecław\0Alwernia\0Bełk\0Nekla\0Zakroczym\0Nędza\0Lubraniec\0Piasek\0Straconka\0Gromnik\0"
  "Rakoniewice\0Piecki\0Gorzkowice\0Wyry\0Moszczenica\0Szczerców\0Zwierzyniec\0Stryków\0Cisiec\0Garbatka-Letnisko\0Kończyce Małe\0Łasin\0"
  "Chociwel\0Zblewo\0Wyspa Sobieszewska\0Inwałd\0Dobrzyca\0Nieporęt\0Kaźmierz\0Biała Rawska\0Maszewo\0Czarna Woda\0Łużna\0Dębnica Kaszubska\0"
  "Bojszowy\0Bielany Wrocławskie\0Łobżenica\0Pyzdry\0Przyszowice\0Kraczkowa\0Sidzina\0Lubień\0Henryków\0Ćmielów\0Kańczuga\0Zagórzyce\0"
  "Ślesin\0Dobiegniew\0Miejska Górka\0Niemce\0Włoszakowice\0Piaski\0Międzybrodzie Bialskie\0Syrynia\0Aleksandrów\0Laskowa\0Kobylin\0Czyżowice\0"
  "Żabnica\0Glinojeck\0Szynwałd\0Baborów\0Niemcza\0Jaworzynka\0Czarnowąsy\0Rzyki\0Stara Wieś\0Domaradz\0Dobra\0Tokarnia\0"
  "Malczyce\0Zalesie Górne\0Zabrzeg\0Piszczac\0Turza Śląska\0Trzebownisko\0Kunów\0Krasnobród\0Kurzętnik\0Kaczyce\0Izabelin\0Werbkowice\0"
  "Lisia Góra\0Bobowa\0Olszynka\0Kolbudy\0Poświętne\0Węgorzyno\0Zaklików\0Wierzchosławice\0Wawrzeńczyce\0Świlcza\0Mysiadło\0Kozłowo\0"
  "Kołbiel\0Grębów\0Grabownica Starzeńska\0Smętowo Graniczne\0Słońsk\0Przygodzice\0Osielec\0Kunice Żarskie\0Chróścice\0Ryn\0Radomyśl Wielki\0Węgliniec\0"
  "Recz\0Sztutowo\0Zubrzyca Górna\0Myszyniec\0Margonin\0Kaniów\0Zagórów\0Osobowice-Rędzin\0Zagórze\0Straszyn\0Rogów\0Polanów\0"
  "Bojanowo\0Kałuszyn\0Osina\0Odrzykoń\0Wielbark\0Lwówek\0Drobin\0Zielonki\0Daleszyce\0Uniejów\0Bobrowniki\0Kamionka Wielka\0"
  "Albigowa\0Pilchowice\0Ryjewo\0Kaczory\0Dziwnów\0Konopiska\0Czudec\0Zembrzyce\0Stróża\0Łagiewniki\0Leśnica\0Trawniki\0"
  "Biała Wschód\0Łącko\0Lubasz\0Gaszowice\0Łęgowo\0Kamieńsk\0Poniec\0Dopiewo\0Cegłów\0Pieniężno\0Osięciny\0Jankowice\0"
  "Sonina\0Sulmierzyce\0Przechlewo\0Nowe Miasteczko\0Jawornik\0Wilamowice\0Pełczyce\0Chorzele\0Kamesznica\0Kurów\0Ryglice\0Kłomnice\0"
  "Pysznica\0Medyka\0Kasina Wielka\0Brzeźnica\0Tworków\0Radziszów\0Łambinowice\0Komprachcice\0Głogoczów\0Iłowo-Osada\0Łętownia\0Frydrychowice\0"
  "Smolec\0Radłów\0Boronów\0Wąsosz\0Wyszogród\0Izbica Kujawska\0Sławięcice\0Rudy\0Międzylesie\0Walim\0Bardo\0Polskich Skrzydeł\0"
  "Knyszyn\0Złoty Stok\0Rogoźnik\0Czernikowo\0Nowy Wiśnicz\0Wola Filipowska\0Dębe Wielkie\0Wąchock\0Kwilcz\0Książ Wielkopolski\0Wysoka\0Bełżec\0"
  "Stoczek Łukowski\0Wręczyca Wielka\0Psary\0Golczewo\0Pogórska Wola\0Tymbark\0Skarżysko Kościelne\0Nawojowa\0Krynki\0Kamień\0Horyniec-Zdrój\0Bukowina Tatrzańska\0"
  "Tolkmicko\0Lubicz Dolny\0Michałowice\0Iwkowa\0Rzeszotary\0Rydzyna\0Miłakowo\0Prószków\0Chwaszczyno\0Milejów\0Mierzęcice\0Piekoszów\0"
  "Majdan Królewski\0Czyżew\0Białowieża\0Krzemienica\0Mikuszowice Krakowskie\0Chełmiec\0Janów Podlaski\0Cybinka\0Annopol\0Kowale\0Kłecko\0Sławatycze\0"
  "Niechobrz\0Rudnik\0Czeremcha\0Święciechowa\0Gościno\0Letnica\0Długołęka\0Różan\0Mirosławiec\0Czerniejewo\0Ryczów\0Mogilany\0"
  "Biała\0Łukowa\0Siennica\0Długie\0Skawica\0Bielsk\0Białośliwie\0Brzostek\0Krupski Młyn\0Wolbórz\0Banino\0Mszana Górna\0"
  "Koszyce Wielkie\0Brody\0Pawłowice-Kłokoczyce\0Łęknica\0Przytkowice\0Rybno\0Dziergowice\0Zarzecze\0Biała Północ\0Białka\0Prostki\0Ludwikowice Kłodzkie\0"
  "Pasym\0Koszarawa\0Lipnica Mała\0Koprzywnica\0Miedzno\0Frombork\0Borek Wielkopolski\0Wola Batorska\0Osie\0Juszczyn\0Tychowo\0Kotuń\0"
  "Grzechynia\0Teresin\0Rzezawa\0Rokietnica\0Poręba Spytkowska\0Nienadowa\0Niebieszczany\0Duczki\0Trzebież\0Mieścisko\0Miękinia\0Karsin\0"
  "Gardeja\0Dobre\0Damasławek\0Bralin\0Bolesław\0Połomia\0Wilkołaz\0Zaborze\0Koziegłowy\0Czarna\0Komorowice Śląskie\0Świerzawa\0"
  "Niedźwiada\0Trzcińsko Zdrój\0Torzym\0Lipsk\0Bisztynek\0Książenice\0Mogielnica\0Niegowonice\0Zabłudów\0Wydminy\0Ołpiny\0Pruchna\0"
  "Radwanice\0Kobylanka\0Drawno\0Herby\0Stawiski\0Radków\0Pielgrzymowice\0Trzcinica\0Lubenia\0Złotniki Kujawskie\0Przytoczna\0Popielów\0"
  "Ludźmierz\0Doruchów\0Budzów\0Podwilk\0Ciężkowice\0Ujsoły\0Maniowy\0Dobroszyce\0Wzgórze Mickiewicza\0Rychwał\0Człopa\0Dobrzany\0"
  "Międzybórz\0Siedliska\0Łyse\0Zbrosławice\0Gnojnik\0Żarki-Letnisko\0Kamień Krajeński\0Łaszczów\0Waksmund\0Żelistrzewo\0Wiązów\0Miłomłyn\0"
  "Szepietowo\0Trzciel\0Raczki\0Żurowa\0Miedziana Góra\0Piekielnik\0Mrzezino\0Trzciana\0Padew Narodowa\0Dywity\0Wola Radziszowska\0Pruszcz\0"
  "Niechanowo\0Gorzów Śląski\0Branice\0Bieńkówka\0Paniówki\0Przystajń\0Młyniska\0Lubichowo\0Kaliska\0Dobrzyń nad Wisłą\0Międzyrzecze Górne\0Czchów\0"
  "Stanowice\0Lubiana\0Kowale-Popiele\0Godziszów\0Zalas\0Pietrowice Wielkie\0Połajewo\0Szerzyny\0Filipów\0Kisielice\0Bachowice\0Jerzmanowice\0"
  "Bodzentyn\0Obrzycko\0Godziszka\0Grodzisko Górne\0Łukowica\0Wysoka Głogowska\0Suchowola\0Kowale Oleckie\0Biały Bór\0Końskowola\0Nowa Wieś Wielka\0Ostrów Lubelski\0"
  "Somonino\0Jedwabne\0Prusice\0Trzemeśnia\0Szaflary\0Stanisławów\0Sobolew\0Raniżów\0Golcowa\0Białka Tatrzańska\0Zaniemyśl\0Stężyca\0"
  "Lipka\0Bystrzyca\0Wysoka Strzyżowska\0Nowa Wieś Lęborska\0Klecza Dolna\0Tomice\0Mielno\0Sieniawa\0Sawin\0Bujaków\0Hażlach\0Grabiszyn\0"
  "Łękawica\0Lipinki\0Gromadka\0Krzanowice\0Szczerbice\0Trąbki\0Tyszowce\0Witkowice\0Stanisław Dolny\0Osieczna\0Błaszki\0Piątek\0"
  "Błażowa\0Staroźreby\0Żerków\0Rogowo\0Lelów\0Biała Śródmieście\0Dukla\0Świątniki Górne\0Lachowice\0Zagórnik\0Rejowiec\0Zalewo\0"
  "Pierściec\0Koczała\0Stryszów\0Ochotnica Górna\0Ochotnica Dolna\0Mirzec\0Jasienica Rosielna\0Adamów\0Żórawina\0Wola Krzysztoporska\0Walce\0Stare Kurowo\0"
  "Naprawa\0Lanckorona\0Janowice Wielkie\0Duszniki\0Czernica\0Brzezinka\0Bojano\0Narol\0Kobierzyce\0Przeginia\0Drogomyśl\0Kosów Lacki\0"
  "Filipowice\0Gorzyczki\0Nowogród\0Rząska\0Ustronie Morskie\0Myślachowice\0Raszków\0Straszydle\0Gorzyce Wielkie\0Drohiczyn\0Lipusz\0Stepnica\0"
  "Wilcza\0Garbów\0Trzebunia\0Izdebnik\0Truskolasy\0Sępopol\0Warlubie\0Granowo\0Dolice\0Długosiodło\0Ochaby\0Pogorzela\0"
  "Sulików\0Szadek\0Sławoborze\0Rozbórz\0Krzyżanowice\0Nieszawa\0Ińsko\0Wohyń\0Tylicz\0Świętajno\0Strzegowo\0Przybyszówka\0"
  "Otrębusy\0Odrzywół\0Nurzec-Stacja\0Nowe Miasto\0Miętne\0Miejsce Piastowe\0Maciejowice\0Klimontów\0Husów\0Dębowiec\0Bliżyn\0Wilków\0"
  "Wierzchlas\0Święta Katarzyna\0Studzionka\0Sanniki\0Sadki\0Ryczywół\0Miłkowice\0Lubowidz\0Koleczkowo\0Kobyla Góra\0Kleszczów\0Gołuchów\0"
  "Gniechowice\0Wilczyce\0Pilica\0Radocza\0Partynice\0Sadlinki\0Ostroróg\0Podłęże\0Stegna\0Ślemień\0Kamieniec Wrocławski\0Grabów nad Prosną\0"
  "Banie\0Sokolniki\0Żołędowo\0Kaszów\0Meszna\0Goniądz\0Libertów\0Główczyce\0Sochocin\0Kochanowice\0Orzech\0Miechów Charsznica\0"
  "Subkowy\0Korfantów\0Gniewino\0Huta Stara B\0Cieszanów\0Ostrowy nad Okszą\0Radzyń Chełmiński\0Izbica\0Bieżuń\0Niedomice\0Obora\0Lubniewice\0"
  "Czarków\0Godów\0Tuczno\0Łapczyca\0Serby\0Grzęska\0Jutrosin\0Garcz\0Tykocin\0Modliborzyce\0Podegrodzie\0Chodecz\0"
  "Biszcza\0Wiśniowa\0Okocim\0Kodeń\0Brzyska\0Bieliny\0Krzyszkowice\0Krzczonów\0Gomunice\0Górno\0Gorliczyna\0Brok\0"
  "Kiszkowo\0Świnna\0Dobieszowice\0Siemiechów\0Pleśna\0Wleń\0Regulice\0Mniów\0Lyski\0Wrząsowice\0Iwonicz-Zdrój\0Wieszowa\0"
  "Gardawice\0Poręba Wielka\0Lisków\0Kwaczała\0Szpetal Górny\0Zawichost\0Pogórze\0Kończyce Wielkie\0Mordy\0Zbuczyn\0Stare Pole\0Toporzysko\0"
  "Mikstat\0Lubomierz\0Mosty\0Laszki\0Pszczew\0Pecna\0Przędzel\0Jodłówka\0Rytwiany\0Aleksandrowice\0Kluszkowce\0Piastowskie\0"
  "Bolęcin\0Młynary\0Wielowieś\0Łobodno\0Wólka Niedźwiedzka\0Urzejowice\0Stare Juchy\0Sietesz\0Rzekuń\0Piątnica\0Pawłosiów\0Ostrów\0"
  "Lubycza Królewska\0Kamionka\0Jednorożec\0Górki\0Baboszewo\0Wińsko\0Siekierczyn\0Siedlisko\0Rozdrażew\0Reńska Wieś\0Luszowice\0Lipinki Łużyckie\0"
  "Krośnice\0Koźminek\0Jeżów Sudecki\0Gostycyn\0Cieszków\0Ostrówek\0Przyborów\0Sarnów\0Skalmierzyce\0Strzyżowice\0Rotmanka\0Przedecz\0"
  "Pępowo\0Zacisze\0Widawa\0Koszyce\0Binarowa\0Dziemiany\0Nowe Brzesko\0Jeżewo\0Michów\0Kuźnica\0Wielichowo\0Rączna\0"
  "Chróścina\0Panki\0Rajgród\0Zagnańsk\0Rudniki\0Dwikozy\0Szczurowa\0Ciasna\0Rudawa\0Liszki\0Witów\0Cekcyn\0"
  "Janowice\0Janków Przygodzki\0Czernichów\0Kościelec\0Stary Wiśnicz\0Cisownica\0Sieraków Śląski\0Mstów\0Zabierzów Bocheński\0Wiązownica\0Owczarnia\0Łomazy\0"
  "Łęki Górne\0Korzenna\0Jedlińsk\0Grodzisko Dolne\0Bukowsko\0Wapno\0Ujazd\0Szczepanów\0Strzeleczki\0Przybiernów\0Podgórzyn\0Lisewo\0"
  "Kramsk\0Jaroszowiec\0Jaroszowice\0Chocz\0Olza\0Kroczyce\0Chałupki\0Juszczyna\0Bojanowo Stare\0Sośnicowice\0Boguty-Pianki\0Zubrzyca Dolna\0"
  "Łaziska\0Cewice\0Ułęż\0Kuryłówka\0Przywidz\0Baranów\0Mrzeżyno\0Targowisko\0Łabunie\0Kalej\0Sopotnia Wielka\0Łagów\0"
  "Krakowiec-Górki Zachodnie\0Skomlin\0Trzebieszów\0Solec Nad Wisłą\0Grzegorzew\0Chruszczobród\0Rozprza\0Drawsko\0Wola Uhruska\0Szemud\0Nowa Góra\0Moryń\0"
  "Rudziniec\0Krzywiń\0Zagrodno\0Władysławów\0Skrwilno\0Frydman\0Tyniec Mały\0Cedynia\0Łopuszka Wielka\0Zakrzewo\0Brudzew\0Rudna\0"
  "Krzeszów\0Łubniany\0Malanów\0Wola Dębińska\0Rycerka Górna\0Wojsławice\0Rząśnik\0Osieczany\0Nowosielce\0Niedzica\0Mokobody\0Markuszów\0"
  "Maków\0Dydnia\0Skawinki\0Secemin\0Rzozów\0Racławice Śląskie\0Raciążek\0Przemęt\0Łosiów\0Kraszewice\0Gruta\0Gronowo Elbląskie\0"
  "Długomiłowice\0Darłówko\0Bozkow\0Brody-Parcele\0Pokrówka\0Rzeczyca\0Łączany\0Miedźna\0Łęki Dukielskie\0Babice\0Chmielno\0Brzozie\0"
  "Murów\0Morawica\0Kostomłoty Pierwsze\0Rzeczenica\0Stawiszyn\0Rogalinek\0Niwiska\0Wisznice\0Radostowice\0Jastrzębia\0Czermin\0Pewel Ślemieńska\0"
  "Orzechówka\0Gać\0Dygowo\0Pewel Wielka\0Stopnica\0Ochla\0Nowe Miasto nad Wartą\0Zgłobień\0Wierzchowo\0Bestwinka\0Racławice\0Gidle\0"
  "Paprotnia\0Górzyca\0Wierzchucino\0Zakliczyn\0Ożarowice\0Masłów\0Marciszów\0Dolsk\0Lutoryż\0Łęczyce\0Kostomłoty Drugie\0Ulanów\0"
  "Harbutowice\0Bąków\0Bolechowice\0Węgrzce Wielkie\0Rekowo Dolne\0Łopuszna\0Puńców\0Czarna Góra\0Żegocina\0Zamch\0Wólka Podleśna\0Wólka Pełkińska\0"
  "Śniadowo\0Słupno\0Policzna\0Łęki Dolne\0Kramarzówka\0Konieczkowa\0Jonkowo\0Jabłonna Lacka\0Handzlówka\0Grudusk\0Głuchów\0Chodel\0"
  "Boćki\0Białaczów\0Banie Mazurskie\0Zębowice\0Tuplice\0Tarnawa Dolna\0Świnice Warckie\0Sulęczyno\0Rusiec\0Mokrsko\0Lutomiersk\0Krzywaczka\0"
  "Kikół\0Grębocice\0Gaworzyce\0Dmosin\0Ciechów\0Chmielowice\0Babiak\0Izabelin C\0Pawonków\0Marszowice\0Ochojno\0Dołhobyczów\0"
  "Włosienica\0Rokiciny\0Tarnowiec\0Murzasichle\0Michałów\0Cisek\0Mircze\0Gwoźnica Górna\0Stara Kiszewa\0Niebocko\0Ciecierzyn\0Sękowa\0"
  "Rycerka Dolna\0Szczaniec\0Klikuszowa\0Baligród\0Dziekanów Leśny\0Suchań\0Stawiguda\0Fajsławice\0Kamienica Polska\0Skołyszyn\0Gałków Mały\0Krzeczów\0"
  "Wólka Tanewska\0Borowa\0Sokoły\0Stare Bogaczowice\0Trablice\0Truskaw\0Rajsko\0Konstantynów\0Słupia pod Kępnem\0Olszówka\0Czaszyn\0Lututów\0"
  "Polska Cerekiew\0Paszowice\0Żerniki Wrocławskie\0Baranów Sandomierski\0Wielka Wieś\0Nowa Słupia\0Daszewice\0Wiskitki\0Rozogi\0Mieszka I\0Potęgowo\0Mikołajki Pomorskie\0"
  "Frampol\0Kleszczele\0Obrowo\0Małdyty\0Sośnica\0Mętków\0Leńcze\0Trąbki Wielkie\0Nowy Żmigród\0Sączów\0Mirocin\0Sułów\0"
  "Linia\0Łapsze Niżne\0Gozdowo\0Maszkienice\0Latowicz\0Żyrzyn\0Żyraków\0Zakrzówek\0Wola Rębkowska\0Uherce Mineralne\0Stubno\0Srokowo\0"
  "Rzepedź\0Rudka\0Radziłów\0Poraż\0Odrzechowa\0Niedźwiedź\0Narew\0Krzywda\0Krośnica\0Gowarczów\0Dzikowiec\0Dąbrówno\0"
  "Trzebiel\0Skulsk\0Skoroszyce\0Skomielna Czarna\0Pokój\0Pogorzyce\0Pątnów\0Krzyżowa\0Krzeszyce\0Krzęcin\0Kotla\0Konotop\0"
  "Klenica\0Jeżów\0Grodziec\0Gąsawa\0Dąbrowa Chełmińska\0Adamowizna\0Zapolice\0Jaraczewo\0Kiełpin\0Dźwierzuty\0Lubsza\0Orle\0"
  "Szlichtyngowa\0Bierawa\0Złota\0Kokotów\0Tuchomie\0Borowno\0Mała Wieś\0Kryspinów\0Barwałd Średni\0Sąspów\0Jarnołtów-Jerzmanowo\0Górzno\0"
  "Łąck\0Gorenice\0Kryry\0Grzmiąca\0Grzybowo\0Potok Górny\0Nidek\0Krynica Morska\0Szarów\0Kępie Żaleszańskie\0Wołowice\0Sól\0"
  "Maszewo Duże\0Dzięgielów\0Baranowo\0Tryńcza\0Rzepiennik Strzyżewski\0Pozezdrze\0Dzików Stary\0Starokrzepice\0Kuków\0Rudna Wielka\0Michałów-Reginów\0Kołaczyce\0"
  "Zabłocie\0Boleszkowice\0Skierbieszów\0Choczewo\0Smęgorzów\0Ostroszowice\0Legnickie Pole\0Zalesie i Stadion\0Wola Jachowa\0Wizna\0Susiec\0Stanisławice\0"
  "Nozdrzec\0Nowe Sioło\0Mędrzechów\0Lipnica\0Łajski\0Krasnosielc\0Krasnopol\0Komarówka Podlaska\0Jasionów\0Iwaniska\0Bodzanów\0Zwierzyń\0"
  "Wymiarki\0Widuchowa\0Waganiec\0Tarnówka\0Sypniewo\0Starowa Góra\0Sośnie\0Rychtal\0Pawłowiczki\0Ostrowite\0Łubowo\0Grabów\0"
  "Dąbrowice\0Czarnożyły\0Czarnocin\0Bledzew\0Rutki-Kossaki\0Rokiciny-Kolonia\0Jastrząb\0Dalachów\0Lubień Kujawski\0Skalbmierz\0Młodzieszyn\0Przodkowo\0"
  "Pilchowo\0Lisewo Malborskie\0Łopuszno\0Zamarski\0Głuszyca Górna\0Ostrowsko\0Bobowo\0Łąka Prudnicka\0Gronowo Górne\0Borzęta\0Stare Babice\0Zahutyń\0"
  "Modlnica\0Ulhówek\0Cerkwica\0Przeworno\0Żabia Wola\0Czapury\0Porąbka Uszewska\0Stara Kamienica\0Jabłoń\0Żelazków\0Włodowice\0Brojce\0"
  "Żurawiczki\0Domecko\0Borucin\0Czarnochowice\0Kamyk\0Dębów\0Pantalowice\0Damnica\0Malec\0Gąsocin\0Ponikiew\0Zbytków\0"
  "Kołczygłowy\0Starcza\0Brzączowice\0Przyrów\0Osjaków\0Choroń\0Pogrzebień\0Swojczyce\0Mników\0Puńsk\0Orchowo\0Dobroń\0"
  "Bukowiec\0Adamówka\0Elizówka\0Wierzbna\0Szreńsk\0Sadowne\0Pawlikowice\0Orońsko\0Nowosielce-Gniewosz\0Nowe Lipiny\0Kolonia Opacz\0Jadów\0"
  "Dys\0Dobrzyniewo Duże\0Czerwińsk Nad Wisłą\0Cyców\0Brzóza Stadnicka\0Bojanów\0Babica\0Wilczyn\0Wijewo\0Wawrów\0Szlachta\0Stronie\0"
  "Sosnówka\0Skorogoszcz\0Siedlec\0Radowo Małe\0Pławno\0Piekary\0Pamiątkowo\0Otyń\0Ostrowy\0Nowe Warpno\0Lniano\0Lipce Reymontowskie\0"
  "Lewin Kłodzki\0Kup\0Gródek\0Cielmice\0Galewice\0Drzycim\0Ciepłowody\0Chrząstowice\0Bytnica\0Brenno\0Bojadła\0Barwałd Górny\0"
  "Balice\0Mirków\0Wilczogóra\0Cynków\0Sarnaki\0Lubomino\0Bojszowy Nowe\0Korbielów\0Gruszów Wielki\0Radzanowo\0Pracze Odrzańskie-Janówek\0Wola Zabierzowska\0"
  "Stanisławów Pierwszy\0Raków\0Dziadowa Kłoda\0Uście Gorlickie\0Zalesie\0Sucha\0Rusocice\0Miasteczko Krajeńskie\0Witanowice\0Stary Targ\0Dziećmorowice\0Bażanowice\0"
  "Tłuchowo\0Sanka\0Grabowo Kościerskie\0Tereszpol\0Przecieszyn\0Księżomierz\0Siedleczka\0Rudziczka\0Bierzwnik\0Dubiecko\0Brzeźnio\0Manasterz\0"
  "Modlniczka\0Księżpol\0Śmiłowo\0Sieradza\0Purda\0Pacanów\0Gniazdów\0Łąg\0Witonia\0Bieniewice\0Żabieniec\0Jedwabno\0"
  "Krasocin\0Jawornik Polski\0Jodłówka-Wałki\0Horodło\0Czułów\0Wola Sernicka\0Słupiec\0Olszanica\0Piskorowice\0Moszczanka\0Jagiełła\0Miłoradz\0"
  "Gnieżdżewo\0Czarna Dąbrówka\0Granica\0Rymań\0Jasieniec\0Brańszczyk\0Guzów\0Godziszów Pierwszy\0Olszana\0Nowe Grocholice\0Milanów\0Lipie\0"
  "Broniszewice\0Zarszyn\0Potok Złoty\0Dąbrowa\0Zmiennica\0Zbójna\0Wojcieszków\0Wodzisław\0Węglówka\0Wadowice Górne\0Szumowo\0Strachocina\0"
  "Skrzydlna\0Przytoczno\0Przedmieście Dubieckie\0Pawłów\0Parysów\0Orla\0Milejczyce\0Łabowa\0Kruklanki\0Gielniów\0Fałków\0Chwałowice\0"
  "Barciany\0Winów\0Walichnowy\0Strzelce Wielkie\0Stoszowice\0Siemkowice\0Rozwadza\0Ratowice\0Rąbino\0Palcza\0Mrozów\0Łyszkowice\0"
  "Łysomice\0Łubnice\0Lublewo Gdańskie\0Licheń Stary\0Kunice\0Konary\0Jenin\0Izbicko\0Domaszowice\0Deszczno\0Czajków\0Burzenin\0"
  "Brąszewice\0Bogdaniec\0Błędów\0Kamieniec\0Szydłów\0Bełsznica\0Rokitno Szlacheckie\0Bębło\0Biskupice Radłowskie\0Januszkowice\0Zdziechowice Drugie\0Czerwonka\0"
  "Sieniawa Żarska\0Chlewiska\0Łęki\0Stara Kornica\0Słotowa\0Sosnowice\0Lasek\0Pobierowo\0Kielanówka\0Wielgie\0Lelkowo\0Świekatowo\0"
  "Jabłonica Polska\0Ruda-Huta\0Górażdże\0Bierdzany\0Kortowo\0Gietrzwałd\0Chyżne\0Chłapowo\0Raszczyce\0Jastrzębia Góra\0Pakosław\0Serokomla\0"
  "Międzyrzecze Dolne\0Większyce\0Hornówek\0Ostrężnica\0Grzybowa Góra\0Liniewo\0Mały Płock\0Brdów\0Goraj\0Wierzbno\0Komarów-Osada\0Dziewin\0"
  "Dubienka\0Wąwolnica\0Raszowa\0Turze Pole\0Działoszyce\0Laliki\0Turobin\0Krzyżowice\0Nowy Korczyn\0Giebułtów\0Józefów nad Wisłą\0Twardawa\0"
  "Czerniewice\0Podebłocie\0Czastary\0Rudna Mała\0Krzeczowice\0Kowala\0Kozłów\0Parchowo\0Frydek\0Hańsk\0Uciechów\0Stanisław Górny\0"
  "Ostaszewo\0Pierzchnica\0Sieroszewice\0Sulbiny Górne\0Lecka\0Bęczarka\0Radomin\0Lubiewo\0Bronów\0Augustówka\0Węgry\0Cedry Wielkie\0"
  "Brodła\0Jadowniki Mokre\0Urszulin\0Mykanów\0Złotoria\0Zaleszany\0Wilga\0Tarnawatka\0Strawczyn\0Rzeczyca Ziemiańska\0Siennica Różana\0Reguły\0"
  "Przychojec\0Orły\0Miastkowo\0Łukta\0Łapanów\0Krzywa\0Kanie\0Janowo\0Janowiec\0Firlej\0Drohobyczka\0Cielądz\0"
  "Bircza\0Wilkowo\0Unieście\0Stare Bielice\0Powidz\0Ostrożnica\0Osiecznica\0Międzywodzie\0Lutynia\0Kolsko\0Kołaczkowo\0Jordanów Śląski\0"
  "Jachówka\0Elgiszewo\0Dzietrzkowice\0Dłutów\0Dąbrowa Biskupia\0Przybędza\0Biesiekierz\0Miedzyświec\0Pińczyce\0Lubrza\0Suraż\0Kobyła\0"
  "Cychry\0Świerże\0Rachanie\0Przytyk\0Potworów\0Płośnica\0Pielnia\0Mełgiew\0Lubanowo\0Borek Szlachecki\0Gogołowa\0Swarzewo\0"
  "Simoradz\0Smołdzino\0Szastarka\0Kiczyce\0Batorz\0Udanin\0Wiązowna\0Mielnik\0Sośno\0Rusocin\0Choceń\0Buczek\0"
  "Sieciechowice\0Orawka\0Czarnogłowy\0Wiżajny\0Lichnowy\0Wojciechów\0Jodłownik\0Zatory\0Grobla\0Kmiecin\0Brzeżno\0Skórzec\0"
  "Przeginia Duchowna\0Pokrzywnica\0Karniewo\0Kruszyna\0Janów\0Drzonowo\0Dubeninki\0Płoki\0Kąty Opolskie\0Dębogórze\0Gościeradów\0Marcyporęba\0"
  "Rzepin Drugi\0Gwoździec\0Gołków\0Zawady\0Rewal\0Świedziebnia\0Zwardoń\0Okleśna\0Zawidz\0Osieck\0Łubianka\0Nowa Wieś Szlachecka\0"
  "Łoniowa\0Oblęgórek\0Nagłowice\0Frysztak\0Zabór\0Tymień\0Przybysławice\0Klonowa\0Juszkowo\0Rębków\0Węglew\0Borkowice\0"
  "Chłopice\0Węgierka\0Iwierzyce\0Jantar\0Cholerzyn\0Wiślinka\0Brudzeń Duży\0Karwodrza\0Słupia\0Rokitno\0Odrowąż\0Pomiechówek\0"
  "Dzwola\0Karwia\0Radzanów\0Ostrowy Tuszowskie\0Obryte\0Bolimów\0Bogoria\0Lgota\0Kiernozia\0Malinówka\0Niechorze\0Olszyny\0"
  "Skwierzynka\0Rokitnica\0Grabowiec\0Lisowice\0Stara Słupia\0Godzianów\0Mieleszyn\0Górki Śląskie\0Zabawa\0Tuszów Narodowy\0Sztabin\0Radecznica\0"
  "Nielisz\0Klembów\0Goszczyn\0Zawonia\0Trzebiechów\0Chrzypsko Wielkie\0Jasienica Dolna\0Bogumiłowice\0Glinka\0Pakoszówka\0Gałków Duży\0Odporyszów\0"
  "Zakrzew\0Jaktorów\0Żukowice\0Pielgrzymka\0Marianowo\0Stromiec\0Gózd\0Adamowice\0Jasiorówka\0Domaniewice\0Rewa\0Objazda\0"
  "Koziegłówki\0Kopytkowo\0Borzytuchom\0Śledziejowice\0Pyzówka\0Tyrawa Wołoska\0Solec-Zdrój\0Nieborów\0Leśna Podlaska\0Gródek Nad Dunajcem\0Drelów\0Andrzejewo\0"
  "Turawa\0Brzoskwinia\0Borów\0Biertowice\0Baczyna\0Urzędów\0Tarnogóra\0Niegosławice\0Sitno\0Dobrcz\0Stoczek\0Oksa\0"
  "Lipnica Murowana\0Biskupice\0Bakałarzewo\0Grodziczno\0Zagorzyn\0Kłoczew\0Uraz\0Cholewiana Góra\0Bobrowice\0Białopole\0Sońsk\0Dąbrowa Zielona\0"
  "Wielkie Oczy\0Komańcza\0Minkowice Oławskie\0Budziszewice\0Bejsce\0Jarczów\0Mostkowo\0Tarnawa Górna\0Nowy Duninów\0Uście Solne\0Kozłów Biskupi\0Słupia Kapitulna\0"
  "Żarnów\0Wiśniew\0Sobków\0Raciechowice\0Lipowiec Kościelny\0Świecie nad Osą\0Strzelce\0Nochowo\0Lusina\0Chojno\0Pieniążkowice\0Paszkówka\0"
  "Bądkowo\0Harasiuki\0Rudnik Wielki\0Zielonki-Wieś\0Obsza\0Ogrodzona\0Siedliszcze\0Lubaszowa\0Korytnica\0Kornatka\0Jasionówka\0Ostrowiec\0"
  "Niechlów\0Dorohusk-Osada\0Morzyczyn\0Glisno\0Wyśmierzyce\0Chylice\0Duchnice\0Ujezna\0Pałecznica\0Siedlec Duży\0Kije\0Jeziorzany\0"
  "Świątki\0Czermno\0Zbiczno\0Wielgomłyny\0Przewóz\0Miłoszyce\0Wylewa\0Budziska\0Lgota Górna\0Zbójno\0Karniowice\0Rybczewice\0"
  "Tanowo\0Sędziejowice\0Łupowo\0Konopnica\0Drewnica\0Baczyn\0Sterkowiec\0Miłocice\0Objezierze\0Suchy Dąb\0Lutocin\0Polańczyk\0"
  "Mucharz\0Krzykawka\0Kostomłoty\0Chodów\0Repki\0Przerośl\0Maćkówka\0Rudnik Pierwszy\0Kujawy\0Goszczanów\0Biała Dolna\0Wólka Grodziska\0"
  "Nowe Żerniki-Kolonie Żernickie\0Idzikowice\0Stanin\0Olszewo Borki\0Książ Wielki\0Kozłówka\0Goworowo\0Kondratowice\0Gralewo\0Brzezie\0Kocmyrzów\0Puchaczów\0"
  "Studzienice\0Ściejowice\0Sterdyń\0Małkowice\0Cieszacin Wielki\0Ceranów\0Lubanie\0Radomyśl\0Krzykosy\0Kluczewsko\0Czarlin\0Rychliki\0"
  "Rakowiec-Opatowice\0Skibno\0Wąpielsk\0Podsarnie\0Pisarowce\0Magnuszew\0Karczmiska\0Grunwald\0Grabowo\0Bargłów Kościelny\0Sicienko\0Lubiszyn\0"
  "Kosorowice\0Kobiele Wielkie\0Kluki\0Dobromierz\0Dobrocin\0Mroczków Gościnny\0Platerów\0Golina Wielka\0Inowłódz\0Soborzyce\0Słotwina\0Kalna\0"
  "Nowa Karczma\0Wielgolas\0Turze\0Żółkiewka\0Tarłów\0Miedniewice\0Lądek\0Kęsowo\0Brzyskorzystewko\0Goleniowy\0Łomna\0Łapalice\0"
  "Poczesna\0Dobrzykowice\0Chorkówka\0Stupsk\0Krokowa\0Krosinko\0Wąsewo\0Przybyszew\0Narewka\0Łączna\0Głowaczów\0Santok\0"
  "Lubieszewo\0Kobylany\0Budzistowo\0Rozkochów\0Wierzchowisko\0Siemianice\0Polanka\0Przyłęk\0Ciechocin\0Niegowa\0Perzów\0Bogunice\0"
  "Karnice\0Sorkwity\0Ciepielów\0Warta Bolesławiecka\0Przelewice\0Kórnica\0Kołczewo\0Górki Małe\0Lubięcin\0Kopanka\0Maszewo Lęborskie\0Lasowice Wielkie\0"
  "Hanna\0Nur\0Korczew\0Damienice\0Manowo\0Masłowice\0Domaniów\0Mirów Stary\0Pilszcz\0Rogalin\0Międzyrzecze\0Baczków\0"
  "Zdziechowice\0Jaworznik\0Wola Wiśniowa\0Swarzów\0Rusinów\0Sienno\0Ojrzeń\0Lutowiska\0Kozubszczyzna\0Kalinowo\0Jaworowa\0Brzezowa\0"
  "Szydłowo\0Skidziń\0Nowa Brzeźnica\0Kosakowo\0Dębowa Łąka\0Cigacice\0Bielawy\0Baranówka\0Miączyn\0Kornowac\0Zdziechowice Pierwsze\0Świniary\0"
  "Wola Idzikowska\0Ubieszyn\0Męcinka\0Dobieszczyzna\0Rudno\0Trzebielino\0Prusinowice\0Graboszyce\0Bałtów\0Żarnowiec\0Domasław\0Książnice\0"
  "Zaborów\0Wiórek\0Nielepice\0Naszacowice\0Hadle Szklarskie\0Borki\0Barwałd Dolny\0Wieliczki\0Sidra\0Suchacz\0Rząśnia\0Łupawa\0"
  "Nieciecza\0Dojazdów\0Gołotczyzna\0Łęka Opatowska\0Gwoździany\0Przybynów\0Kampinos\0Gnojno\0Tresna\0Kazimierz\0Zasań\0Rzepiennik Marciszewski\0"
  "Rożwienica\0Kostarowce\0Głębokie\0Brzóstowa\0Trzyciąż\0Pręgowo\0Kodrąb\0Godziesze Wielkie\0Dziekanów Bajkowy\0Wola Załężna\0Pierwoszyno\0Klecza Górna\0"
  "Abramów\0Szczodre\0Stare Polichno\0Kąty Rybackie\0Podlesie Duże\0Papowo Biskupie\0Mikoszewo\0Cieplewo\0Nowa Iwiczna\0Ochodza\0Królewo\0Bładnice\0"
  "Rudy-Rysie\0Karsibór\0Wysoka Lelowska\0Konin Żagański\0Kamiennik\0Wolanów\0Wojaszówka\0Turośń Kościelna\0Sobienie Jeziory\0Śliwnica\0Ludwinów\0Jastków\0"
  "Gołymin-Ośrodek\0Gawłuszowice\0Czerwin\0Stary Las\0Rybnica\0Marzęcino\0Garki\0Dębe\0Boniewo\0Boża Wola\0Dźwirzyno\0Spiczyn\0"
  "Warnice\0Jazgarzew\0Szczytniki\0Strachowice-Osiniec\0Wartkowice\0Wróblowice\0Iłów\0Wicko\0Ręczno\0Troszyn\0Mierczyce\0Wieniawa\0"
  "Soblówka\0Krauszów\0Trojanów\0Gniewoszów\0Lubochnia\0Wiślica\0Morzeszczyn\0Jaworsko\0Trześń\0Zławieś Wielka\0Tomaszowice\0Rożniatów\0"
  "Rychwałd\0Osiek Jasielski\0Królewiec\0Kosin\0Kąkolewnica Wschodnia\0Jesionka\0Jabłonica\0Sosnowica\0Żytno\0Załuczne\0Sieniawka\0Wysokie\0"
  "Świnna Poręba\0Boczów\0Rzeczniów\0Chyliczki\0Parzęczew\0Świercze\0Łowyń\0Przesmyki\0Świerzno\0Bukowiec Opoczyński\0Rościszewo\0Tarnowa\0"
  "Kałków\0Żmudź\0Hucisko\0Krasna\0Wróblew\0Szymanowo\0Słupia Wiełka\0Zaręby Kościelne\0Korczowe\0Dzierzgowo\0Fabianki\0Buchcice\0"
  "Wietrzychowice\0Lelis\0Trzeszczany\0Dychów\0Ostrowy Baranowskie\0Uchanie\0Szudziałowo\0Zielina\0Przedmość\0Pozowice\0Wioska\0Łukowe\0"
  "Iskrzyczyn\0Moskorzew\0Swarzynice\0Jędrzychowice\0Krasne-Lasocice\0Grodzisk\0Trzebiszewo\0Kępie\0Bedlno\0Gierzwałd\0Russocice\0Stary Zamość\0"
  "Lgota Wielka\0Łanięta\0Giby\0Wodynie\0Opinogóra Górna\0Miastków Kościelny\0Szczawin\0Przejazdowo\0Osiek Mały\0Lemierzyce\0Smyków\0Rzgów Pierwszy\0"
  "Grabowo Królewskie\0Kuczbork-Wieś\0Kwiatonowice\0Postomino\0Poborszów\0Buków\0Uścimów Nowy\0Tczów\0Lipnica Dolna\0Wądroże Wielkie\0Szczutowo\0Dębno Polskie\0"
  "Stara Dąbrowa\0Solec\0Ciągowice\0Wielki Buczek\0Jeleniewo\0Harmęże\0Ruda Maleniecka\0Klukowo\0Stolno\0Dragasz\0Potok Wielki\0Marcówka\0"
  "Trzcianne\0Świętoszówka\0Franciszków\0Ostrowo\0Telatyn\0Facimiech\0Strzegocice\0Świniary Stare\0Sadowie\0Rzepin Pierwszy\0Krzywcza\0Janików\0"
  "Fredropol\0Drwinia\0Czarnów\0Radziechowice Pierwsze\0Kaczeniec\0Frelichów\0Drochlin\0Daszyna\0Jerzmanowa\0Tomaszkowice\0Niedźwiedza\0Mechowiec\0"
  "Dargomyśl\0Oseredek\0Jastrzębie\0Niebylec\0Bliżyce\0Swierkle\0Karczów\0Więckowice\0Zabrodzie\0Luborzyca\0Krościenko\0Czyże\0"
  "Żółtnica\0Zelków\0Wola Rakowa\0Szczyglice\0Brzozowa Gać\0Malechowo\0Rojewo\0Suchożebry\0Bystre\0Pasiecznik\0Godziszów Trzeci\0Gizałki\0"
  "Zręczyce\0Siemień\0Sędziszowa\0Niesułowice\0Stary Barcik\0Miłki\0Jaświły\0Skrzatusz\0Platerówka\0Markusy\0Kleszczewo\0Wólka Łętowska\0"
  "Komorno\0Pogorzel\0Wojciechowice\0Barcino\0Bieńkowice\0Tuczępy\0Szlembark\0Wymysłów\0Piła Kościelecka\0Szczyrzyc\0Olszanka\0Sadkowice\0"
  "Koneck\0Kamiennik Wielki\0Krotoszyce\0Królikowo\0Krynice\0Irządze\0Wróblowa\0Mazowszany\0Kawęczyn\0Cichawa\0Łopiennik Górny\0Rzeczków\0"
  "Kiełczygłów\0Winnica\0Pierzchów\0Draganowa\0Łękińsko\0Jeziora Wielkie\0Bielice\0Trute\0Świebodna\0Sarbinowo\0Kuślin\0Wróblówka\0"
  "Skąpe\0Góra Włodowska\0Ruszelczyce\0Żarki Wielkie\0Marcinowice\0Brzozie Lubawskie\0Hucisko Nienadowskie\0Wielkie Walichnowy\0Lasowice Małe\0Jakubów\0Sabaudia\0Wrzoski\0"
  "Cielętniki\0Będków\0Bartniczka\0Godziszów Drugi\0Dominowo\0Radziejowice\0Świerczów\0Przeginia Narodowa\0Zarzyce Wielkie\0Pieszcz\0Będzino\0Przecza\0"
  "Płużnica\0Brzeźnica Bychawska\0Baćkowice\0Poręba Górna\0Iwanowice\0Nowodwór\0Gajków\0Kostry\0Gierczyce\0Harkabuz\0Prędocin\0Zdów\0"
  "Dąbrówka\0Czyżówek\0Spręcowo\0Sieniczno\0Paradyż\0Ludmiłówka\0Korycin\0Huszlew\0Chotylub\0Zachełmna\0Drużbice\0Gądki\0"
  "Klwów\0Kłobuczyn\0Nieboczowy\0Lędyczek\0Mniszków\0Lutom\0Ołtarzew\0Regimin\0Leżachów\0Trzcinna\0Konarzyny\0Bogusławice\0"
  "Jamno\0Krzynowłoga Mała\0Jarosławiec\0Stare Czarnowo\0Przykona\0Miechowice Wielkie\0Oborzany\0Obrazów\0Miechowice Małe\0Wisełka\0Bielin\0Kostkowice\0"
  "Borysławice\0Dorohusk\0Bierkowice\0Nowe Zduny\0Wokowice\0Stare Grabie\0Somianka\0Myczkowce\0Masłomiąca\0Solniki Wielkie\0Siemyśl\0Wólka\0"
  "Sąsieczno\0Bliszczyce\0Borkowo Łostowickie\0Ściborzyce Wielkie\0Krążkowo\0Wilków Wielki\0Wisznia Mała\0Nowe Brusno\0Lubieszów\0Bęczyn\0Czerwonka-Parcel\0Hrebenne\0"
  "Jaczków\0Puszcza Mariańska\0Krempna\0Zadzim\0Pakosławice\0Podedwórze\0Nowe Ostrowy\0Blizanów\0Jaśliska\0Czernice Borowe\0Samborzec\0Żelechlinek\0"
  "Dębowa Kłoda\0Wiśniewo\0Miedzichowo\0Waśniów\0Kazanów\0Cisna\0Wielka Nieszawka\0Czarnia\0Łoniów\0Nowogródek Pomorski\0Łęki Szlacheckie\0Topólka\0"
  "Brzuze\0Kraśniczyn\0Dzierzążnia\0Bobrowo\0Krasiczyn\0Bytoń\0Baruchowo\0Siemiątkowo\0Gręboszów\0Opatowiec\0Kołbaskowo\0Dalików\0"
  "Prażmów\0Załuski\0Chynów\0Brochów\0Borowie\0Kocierzew Południowy\0Trzydnik Duży\0Strachówka\0Borzechów\0Grabica\0Kończyce\0Serniki\0"
  "Wierzbinek\0Sabnie\0Płoniawy-Bramura\0Góra Świętej Małgorzaty\0Uścimów Stary\0Grębków\0Regnów\0Wieczfnia Kościelna\0Promna\0Chrostkowo\0Kuczbork-Osada\0Mochowo\0"
  "Domanice\0Imielno\0Krzyżanów\0Rzewnie\0Chąśno\0Szelków\0Oporów\0Stara Błotnica\0Joniec\0Chotcza\0Bulkowo\0Gorzków\0"
  "Jakubowice Murowane\0Wodzierady\0Gzy\0Młynarze\0Naruszewo\0Pacyna\0Kowiesy\0Kawęczyn Nowy\0Wyszki\0Tuczna\0Rutki\0Rossosz\0"
  "Perlejewo\0Mirów\0Liw\0Dzierzkowice\0Dziadkowice\0Bodzechów\0Belsk Duży\0Popów\0Książki\0Krzymów\0Kozielice\0Jemielno\0"
  "Lipkowo\0Biała Róża\0Malta\0"
  ;
const int16_t kCityPos[][2] = {
  {5223,2101}, {5006,1994}, {5110,1703}, {5177,1947}, {5241,1693}, {5435,1865}, {5343,1455}, {5125,2257}, {5312,1801}, {5313,2316}, {5026,1902}, {5452,1853}, {5080,1912}, {5029,1910},
  {5140,2115}, {5030,1868}, {5004,2200}, {5301,1860}, {5087,2063}, {5032,1879}, {5035,1893}, {4982,1905}, {5378,2049}, {5026,1886}, {5010,1854}, {5014,1897}, {5232,2097}, {5067,1793},
  {5415,1941}, {5255,1971}, {5077,1628}, {5265,1907}, {5194,1551}, {5001,2099}, {5033,1920}, {5273,1523}, {5031,1897}, {5176,1809}, {5419,1617}, {5121,1616}, {5446,1703}, {5021,1927},
  {4996,1857}, {5348,1875}, {4962,2070}, {5222,1825}, {5141,1970}, {5280,1826}, {5140,1620}, {5090,1573}, {5217,2229}, {5315,1674}, {5093,2139}, {5033,1903}, {5166,1781}, {5021,1917},
  {5334,1505}, {5166,1935}, {5253,1758}, {5411,2293}, {5153,2001}, {4978,2277}, {5058,2205}, {5072,2325}, {5035,1823}, {5166,1608}, {5438,1861}, {5184,1657}, {5005,1870}, {5137,1936},
  {5318,2206}, {5045,1886}, {5084,1649}, {5114,2347}, {5409,1878}, {5038,1893}, {5029,2142}, {5009,1822}, {5033,1913}, {5186,1941}, {5203,2312}, {5383,2236}, {5030,1892}, {5217,2081},
  {5309,2158}, {5104,2107}, {5049,1942}, {5227,2099}, {5240,2093}, {5057,2168}, {5142,2197}, {5000,1847}, {5111,2087}, {5195,2016}, {5223,1936}, {4969,2177}, {5005,2141}, {5047,1733},
  {5396,1853}, {5461,1824}, {5288,2062}, {5457,1839}, {5107,1944}, {5160,1894}, {5160,1873}, {5418,1558}, {5211,2126}, {5009,2003}, {5205,2045}, {5391,1425}, {5126,1557}, {5180,1572},
  {5122,2270}, {5014,1940}, {5022,1865}, {4956,2221}, {5017,1890}, {5370,1756}, {5164,1514}, {5371,1670}, {5223,2024}, {5086,1747}, {4975,2147}, {5028,1957}, {5372,1893}, {5218,2157},
  {5121,1739}, {5404,1903}, {5234,2124}, {5208,2102}, {5218,2095}, {5092,2223}, {4975,1863}, {5002,2268}, {5454,1775}, {5444,1856}, {4991,1900}, {5355,1457}, {5032,1908}, {5003,1921},
  {5073,1665}, {4948,2003}, {5370,1996}, {5058,1932}, {5115,1501}, {5095,1729}, {5360,1957}, {4969,1919}, {5114,1704}, {5112,1705}, {5193,2238}, {5209,1702}, {5213,2108}, {5404,2176},
  {5432,1860}, {5211,1995}, {5384,2298}, {5202,1850}, {5311,2038}, {5069,1662}, {5170,1744}, {4997,2043}, {5241,1709}, {5006,1997}, {5015,1868}, {5233,1757}, {4966,2116}, {5408,2150},
  {5243,2072}, {5408,2138}, {5326,1940}, {4930,1995}, {5436,1858}, {5054,2272}, {5210,2063}, {5259,2146}, {5277,2319}, {5235,1689}, {5356,2099}, {5097,1822}, {5328,1647}, {5341,1845},
  {5162,1531}, {5043,1666}, {5281,1720}, {5197,1750}, {4998,1895}, {5068,2175}, {5058,1650}, {5113,1697}, {5401,1599}, {5209,1665}, {5105,1619}, {5067,1868}, {4998,1983}, {5426,1864},
  {5220,1864}, {5425,2081}, {5229,2111}, {5435,1866}, {5032,1757}, {5412,1798}, {5218,2084}, {5086,1632}, {5232,2110}, {5299,2224}, {5146,2261}, {5365,2246}, {5345,1458}, {5280,2190},
  {5138,2028}, {5356,1483}, {5112,1529}, {5262,2038}, {5274,2358}, {5015,1884}, {5386,2131}, {4985,1934}, {5226,2116}, {5006,1842}, {5110,1700}, {5225,1553}, {5223,1728}, {5078,1603},
  {5130,2288}, {5438,1861}, {5122,1857}, {5150,1607}, {5161,1686}, {5325,1449}, {5106,1700}, {5324,2017}, {5438,1860}, {5188,1701}, {5119,2041}, {5196,1929}, {5335,1843}, {5110,1705},
  {5182,1930}, {5045,2342}, {5051,1830}, {5225,2122}, {5252,1341}, {5151,-13}, {4885,235}, {4189,1251}, {4042,-370}, {3873,-915}, {5009,1442}, {4821,1637}, {4815,1711}, {4750,1904},
  {5469,2528}, {5695,2411}, {5944,2475}, {6017,2494}, {5933,1807}, {5991,1075}, {5568,1257}, {5237,489}, {5085,435}, {4961,613}, {5333,-625}, {5595,-320}, {5348,-224}, {3798,2373},
  {4270,2332}, {4443,2611}, {4480,2047}, {4581,1598}, {4605,1451}, {5045,3052}, {4984,2402}, {5490,2391}, {4814,1158}, {5355,999}, {5012,868}, {4558,994}, {5105,1374}, {5134,1237},
  {5151,747}, {5237,973}, {5308,881}, {4139,216}, {1016,-6800}, {3672,-442}, {3738,-597}, {4546,919}, {4544,1233}, {4378,1125}, {4085,1427}, {4507,769}, {4449,1134}, {4330,538},
  {4575,485}, {4370,727}, {4620,615}, {4737,855}, {4695,745}, {4920,1661}, {4983,1828}, {4871,2126}, {4101,2895}, {3691,3070}, {4351,1644}, {4264,1811}, {4649,3074}, {2508,5531},
  {3569,13969}, {3991,11640}, {4185,-8765}, {4371,-7940}, {-3387,15121}, {4071,-7401}, {5148,2145}, {5432,1862}, {5300,1692}, {5009,1909}, {5314,1760}, {5098,2317}, {4988,1922}, {4988,1949},
  {5363,2181}, {5341,2350}, {5270,2108}, {5040,1863}, {5243,1946}, {5286,1967}, {5016,1947}, {4999,2006}, {5244,1558}, {5081,2389}, {5261,1658}, {5159,1913}, {5112,1701}, {5016,1878},
  {5225,2127}, {5336,1704}, {5438,1982}, {5175,1933}, {5048,1797}, {5007,2223}, {5241,2225}, {5461,1835}, {5208,1563}, {5265,1681}, {5214,2124}, {5010,1932}, {5259,1465}, {5156,2185},
  {5176,2025}, {4983,1994}, {5234,2120}, {5190,1779}, {5235,1456}, {5230,2116}, {5005,1848}, {5040,1890}, {5199,2278}, {5047,2072}, {5158,2155}, {5304,1646}, {4997,2061}, {5064,2030},
  {5076,1620}, {5417,1749}, {5392,1520}, {5302,2088}, {5367,1512}, {5195,1473}, {5307,1941}, {5209,2112}, {5413,2058}, {5091,1496}, {5299,2288}, {5108,1772}, {5014,1913}, {5458,1686},
  {5056,2117}, {5096,1635}, {5178,2262}, {5343,1451}, {5443,1847}, {5403,2251}, {5190,2161}, {5006,2249}, {5212,2067}, {5114,1702}, {5317,1542}, {5377,1578}, {4972,1880}, {5052,2214},
  {5113,1592}, {5206,1920}, {5243,2286}, {5318,1860}, {5102,1732}, {5233,2089}, {5102,1732}, {5005,2161}, {5232,1613}, {5308,1823}, {5032,1738}, {5196,1972}, {5059,1681}, {5433,1820},
  {5087,1568}, {5178,1497}, {5479,1840}, {5186,2087}, {5111,1696}, {5284,1918}, {5128,1799}, {4980,1879}, {5034,1814}, {5392,1993}, {4971,2042}, {5336,2043}, {5441,1855}, {5229,1787},
  {5181,1632}, {5143,1793}, {5299,1522}, {5127,1594}, {5115,1690}, {5004,1839}, {5285,1772}, {5240,2296}, {5026,2242}, {5328,1895}, {5110,1703}, {5223,1637}, {5274,1470}, {5431,2230},
  {5020,1783}, {5212,1612}, {5359,1786}, {5436,1668}, {5042,1812}, {5367,1736}, {5174,1982}, {5353,1601}, {5442,1641}, {5340,1468}, {5109,1698}, {5155,2355}, {5110,1694}, {4961,1997},
  {5311,1905}, {5090,1894}, {5315,1489}, {4981,1907}, {5116,1693}, {5157,1554}, {5167,1653}, {5016,2312}, {5240,2202}, {5127,1671}, {5266,1796}, {5384,1461}, {5078,1706}, {5225,1685},
  {5214,2072}, {5288,1869}, {5180,1975}, {5134,1664}, {4942,2096}, {5406,1966}, {5131,1706}, {5220,2062}, {5205,1510}, {5123,2086}, {5292,1487}, {5114,1713}, {4985,1915}, {5422,2174},
  {5071,2241}, {5052,2053}, {5036,2003}, {5290,1656}, {5043,2175}, {5271,1638}, {5472,1841}, {4966,1886}, {5153,1727}, {5110,1710}, {5017,2099}, {5353,1581}, {5109,1699}, {5178,2119},
  {5342,1960}, {5260,1590}, {5331,1794}, {5400,1698}, {5440,1863}, {4998,1915}, {5026,1946}, {5079,1584}, {5275,1699}, {5007,1850}, {5288,1880}, {5131,1772}, {5198,2122}, {5117,1714},
  {5085,1997}, {5341,2193}, {5364,1562}, {5340,2280}, {5284,1583}, {5399,2040}, {4982,1898}, {5024,2178}, {5030,1664}, {5386,2096}, {5406,1526}, {5208,2125}, {5164,2290}, {5436,1849},
  {5088,1842}, {5044,1624}, {5244,1512}, {5118,2213}, {5260,1551}, {5447,1849}, {5257,1701}, {5286,2110}, {5288,1553}, {5014,1963}, {5068,1821}, {4996,1872}, {5078,1896}, {5209,2081},
  {5421,1912}, {4974,1959}, {5392,1903}, {5175,1559}, {5111,1559}, {5163,2193}, {4943,2259}, {5331,2328}, {5435,1860}, {5268,1833}, {5320,2321}, {5411,2013}, {5071,1658}, {5380,1798},
  {5004,2022}, {5105,1706}, {5060,1704}, {5350,1975}, {5345,1753}, {5301,1774}, {5292,2252}, {5105,2083}, {5275,1811}, {5038,1976}, {5229,1685}, {5108,1706}, {5010,1925}, {5397,1477},
  {5307,1991}, {5224,1963}, {5231,1641}, {5240,1723}, {4956,2063}, {5037,1904}, {5116,1660}, {4985,1910}, {5242,2118}, {5115,2197}, {4987,2179}, {5049,1934}, {5129,1816}, {5376,1610},
  {5248,1729}, {5056,1889}, {5070,1738}, {5336,1460}, {5343,1447}, {5376,1921}, {5342,1682}, {5130,1691}, {5061,1848}, {5393,1870}, {4980,1903}, {5221,2080}, {4987,1905}, {5142,1590},
  {5326,1983}, {5043,2128}, {5105,1845}, {5046,1701}, {5015,1919}, {5136,2159}, {5067,2184}, {5146,1922}, {4995,1926}, {5007,1918}, {5256,1782}, {5189,1896}, {4970,2202}, {5244,1777},
  {5251,1626}, {5111,1710}, {5287,1795}, {5358,2028}, {5111,1697}, {4967,2008}, {5243,2144}, {5437,1857}, {5259,2081}, {5113,1703}, {5296,1443}, {5165,2095}, {5383,2069}, {5106,1705},
  {5289,1841}, {5221,2272}, {5225,1709}, {5225,1593}, {5043,1939}, {5161,1953}, {5216,2092}, {5007,2170}, {4978,1905}, {5435,1789}, {5462,1818}, {5457,1811}, {5050,1894}, {5112,1699},
  {4980,1902}, {5083,1552}, {5040,1651}, {5117,2228}, {5106,1703}, {5407,1844}, {5356,1623}, {4973,1914}, {5090,1674}, {5030,1939}, {5069,1637}, {4983,1901}, {5016,2224}, {5103,1542},
  {5136,1747}, {5267,1490}, {5080,2143}, {5057,2006}, {5044,2225}, {5384,1882}, {5068,1674}, {5114,1900}, {4979,1895}, {5094,1649}, {5225,1891}, {4989,2105}, {5183,1745}, {5423,1629},
  {5115,1694}, {5238,2092}, {5147,1691}, {4976,1909}, {5085,1560}, {5434,1836}, {5235,1483}, {5153,1579}, {5253,2168}, {5070,1600}, {5108,1709}, {4984,1980}, {5135,1989}, {4994,1897},
  {5077,1969}, {5064,1762}, {5008,1800}, {5288,1601}, {4982,1907}, {4981,1902}, {5168,1940}, {5197,2052}, {5032,2234}, {5112,1887}, {5102,1805}, {4964,1954}, {5030,1687}, {5136,2063},
  {4988,2009}, {5019,2029}, {5034,1688}, {5365,1873}, {5236,1652}, {4972,2181}, {5265,1608}, {5049,1802}, {5289,1617}, {4982,2223}, {5439,1847}, {5365,2335}, {5368,1694}, {4942,2048},
  {5208,2362}, {5075,1762}, {5381,2195}, {4962,2095}, {5310,1792}, {5335,1749}, {5263,1817}, {5114,2057}, {5034,1956}, {5411,2335}, {5142,1643}, {5237,1681}, {4972,1903}, {4973,1890},
  {5404,1588}, {4998,2195}, {5309,2367}, {4982,1905}, {5125,1505}, {5020,1904}, {4944,2071}, {4982,1903}, {5280,1809}, {5262,1853}, {5035,1786}, {4973,1968}, {5116,2165}, {4947,2233},
  {5027,2049}, {5011,1920}, {4972,2165}, {5228,1670}, {5372,1934}, {5080,1626}, {5114,1696}, {5112,1695}, {5107,1709}, {4985,1925}, {5201,1653}, {5392,1935}, {4987,1945}, {5393,1445},
  {5020,1831}, {4995,2282}, {5015,2196}, {5314,2299}, {5246,1698}, {5103,1677}, {5047,1923}, {5209,2093}, {5114,1689}, {5037,2213}, {4980,1906}, {5092,1610}, {5102,2253}, {5019,1875},
  {5460,1815}, {4971,1952}, {5315,1727}, {5069,2298}, {4982,1903}, {5354,1724}, {5091,1643}, {5041,1645}, {5405,2115}, {5269,2203}, {4965,1983}, {5017,2303}, {5047,1717}, {5002,1852},
  {5016,2231}, {5234,1681}, {5231,1782}, {5215,2082}, {4951,2227}, {5116,2124}, {5180,1524}, {5276,1749}, {5084,1578}, {5214,1676}, {5439,1859}, {5224,1582}, {5112,1755}, {5072,1635},
  {4988,1861}, {5135,2291}, {5255,1850}, {4936,2090}, {4989,1936}, {5186,1683}, {5078,1576}, {4996,2064}, {5171,1799}, {5157,1767}, {5268,2250}, {5035,1898}, {5429,2049}, {4975,1997},
  {4956,1891}, {5179,2159}, {5040,1639}, {5115,1707}, {4981,1892}, {5289,1699}, {5110,1715}, {5000,1944}, {5077,1613}, {4948,1969}, {5086,1922}, {5107,1537}, {5291,2270}, {5388,1772},
  {5364,2154}, {5299,1749}, {4982,2279}, {5006,1893}, {4988,1929}, {5089,2167}, {5011,1980}, {5278,2012}, {4988,1915}, {5102,1526}, {5226,1917}, {4968,2034}, {4981,1904}, {5371,1817},
  {4974,2126}, {4965,1913}, {4998,2129}, {5321,2334}, {5261,1890}, {5417,2114}, {4991,2020}, {5444,1700}, {5077,1785}, {5165,1738}, {5091,1534}, {5059,1906}, {5210,2105}, {5067,1619},
  {5097,1873}, {5111,2325}, {5063,1884}, {5045,1952}, {4990,1895}, {5295,1792}, {4956,1909}, {4987,1968}, {5068,1922}, {4990,1906}, {5173,1582}, {5414,1901}, {5175,1501}, {5224,1809},
  {4960,1914}, {5247,1688}, {5396,1659}, {5103,1506}, {5063,1936}, {4968,1909}, {5377,1541}, {5358,1653}, {5324,1760}, {5024,2008}, {4970,1916}, {4968,2205}, {5060,1765}, {5231,1817},
  {5196,2153}, {5103,1715}, {4971,1931}, {5303,1713}, {5080,2046}, {5013,2089}, {4991,1996}, {5247,1666}, {4961,1912}, {5436,1863}, {5237,1818}, {5323,2146}, {4981,1901}, {5129,2222},
  {4937,2001}, {5027,1973}, {5053,1688}, {5201,1542}, {5003,1879}, {5216,1583}, {5117,1699}, {5031,2107}, {5300,1497}, {5097,1539}, {5460,1880}, {5131,2125}, {4957,1988}, {5330,1591},
  {4973,1907}, {5215,2094}, {5003,2233}, {4987,2128}, {4947,1964}, {4964,1933}, {5023,2241}, {5380,1527}, {4982,1901}, {5181,2190}, {5315,1890}, {5177,1698}, {5240,1974}, {5417,1870},
  {4974,1874}, {5188,1607}, {5120,1540}, {5361,2206}, {5251,2107}, {5073,1845}, {5206,2139}, {5030,2174}, {5202,2114}, {5010,1946}, {5312,1729}, {5001,1938}, {4995,2161}, {5023,2212},
  {5267,1716}, {5194,1756}, {5112,1692}, {4959,2104}, {5145,2048}, {5125,2108}, {4973,2205}, {5062,1890}, {5095,1592}, {5319,1808}, {5061,2075}, {5470,1868}, {5003,1859}, {4982,1906},
  {5198,2083}, {5111,2239}, {4992,2218}, {4929,1989}, {5000,1951}, {5004,1855}, {5150,1520}, {5081,2026}, {4976,1906}, {4982,1904}, {5180,1872}, {5305,1673}, {5007,2071}, {4981,1932},
  {5162,2058}, {4982,1922}, {5380,2157}, {5212,2073}, {5063,1982}, {5354,1685}, {5044,1891}, {5274,2284}, {5439,1857}, {5058,1808}, {4999,1933}, {5174,1822}, {5029,2225}, {5044,1894},
  {5004,1831}, {4990,1883}, {5173,1964}, {5109,1987}, {5424,1689}, {5374,1636}, {5011,1847}, {5022,1873}, {5476,1756}, {5127,1637}, {5245,1488}, {4985,1932}, {4949,2067}, {5021,2111},
  {4968,2183}, {5167,2264}, {4959,2195}, {5114,1718}, {5063,1652}, {4991,2252}, {5143,2134}, {5111,1821}, {5339,1916}, {4999,2106}, {5207,1586}, {4991,1922}, {5023,1985}, {5045,1852},
  {5303,2361}, {5156,1545}, {5239,1850}, {5330,1699}, {5053,1872}, {4944,1985}, {5007,2233}, {5437,1868}, {4955,1895}, {4958,2187}, {4991,1851}, {5379,1853}, {5279,1449}, {5220,1749},
  {4997,1853}, {4978,1883}, {5356,2229}, {5209,2097}, {5223,2136}, {4989,1881}, {5287,1936}, {4971,2140}, {5303,1877}, {4996,2084}, {4934,2000}, {4983,1904}, {5006,2209}, {4999,2030},
  {4975,2197}, {5055,1838}, {4944,2043}, {5321,1839}, {5253,1915}, {5132,2196}, {5164,2244}, {5116,1693}, {4985,1922}, {4980,1860}, {4973,1910}, {5142,1860}, {4951,1911}, {5012,1961},
  {5002,1858}, {4992,1877}, {5192,1765}, {5024,2245}, {4986,1898}, {5107,2026}, {4975,2063}, {5024,2233}, {5025,1862}, {5171,1862}, {5017,1938}, {5144,1510}, {5036,2274}, {4996,2203},
  {5398,2075}, {5065,1838}, {5294,1730}, {5245,2097}, {5208,1830}, {4966,2190}, {5166,1949}, {5217,2180}, {5337,1447}, {5006,1954}, {5013,1872}, {5236,1741}, {5243,2061}, {5016,1831},
  {5254,1883}, {5001,1895}, {4980,1909}, {4984,2096}, {5214,1627}, {5376,2134}, {5122,1960}, {5013,1890}, {4974,2109}, {5133,1911}, {5061,2298}, {5190,1961}, {4959,1911}, {5148,2161},
  {4986,1863}, {5352,1909}, {5347,1533}, {5393,1832}, {5433,1889}, {4986,1939}, {5187,1760}, {5243,2103}, {5251,1658}, {5181,2047}, {5350,1506}, {5384,1810}, {4971,2105}, {5438,1716},
  {5006,1910}, {5104,1697}, {5326,1726}, {5217,1769}, {5025,1875}, {5004,2217}, {4959,1971}, {4972,1998}, {5065,1701}, {5089,2151}, {4998,2241}, {5002,2168}, {5237,1831}, {5297,1575},
  {5166,1696}, {5136,2264}, {5193,1636}, {5188,1707}, {4979,1920}, {5002,1835}, {5047,2289}, {4976,2045}, {5172,1723}, {4998,1840}, {4958,1916}, {5282,2029}, {4997,2112}, {5016,1799},
  {5072,1684}, {4954,1887}, {5073,1790}, {4981,1940}, {4972,2200}, {4979,2195}, {4972,2025}, {4973,1987}, {5122,1649}, {5203,2104}, {4992,1894}, {5198,2338}, {4997,1844}, {5008,2204},
  {5096,2128}, {5055,2321}, {5340,1958}, {4983,1859}, {5230,2082}, {5075,2376}, {5008,2104}, {4971,2095}, {5434,1867}, {5427,1847}, {5116,1703}, {5354,1556}, {5076,2210}, {5002,2086},
  {5011,2032}, {5007,2190}, {5210,2102}, {5331,2029}, {5206,2148}, {5057,2187}, {4966,2208}, {5375,1869}, {5256,1481}, {5159,1782}, {4968,1978}, {5160,1516}, {5078,1781}, {5394,2155},
  {5020,2128}, {5129,1523}, {5326,1555}, {5433,1918}, {4956,1965}, {5338,2135}, {5297,1709}, {4994,1905}, {5217,1790}, {5117,1698}, {5009,1940}, {5427,1858}, {4999,1835}, {5412,1669},
  {5171,1675}, {5221,2181}, {5360,1501}, {4974,2174}, {5340,2095}, {5245,1618}, {5274,1999}, {5012,1992}, {5080,2081}, {5197,1879}, {5038,1899}, {4957,2082}, {5001,2222}, {5022,1856},
  {5384,1896}, {5310,1688}, {5403,1477}, {5073,1901}, {4994,2184}, {4978,1960}, {4980,1992}, {5079,1684}, {5043,1819}, {5114,2300}, {4983,1906}, {4956,2044}, {5285,1652}, {5011,1843},
  {5423,1864}, {5120,1950}, {5176,1681}, {5236,1668}, {5215,2174}, {5424,2013}, {5263,1872}, {5000,1899}, {5006,2227}, {5161,1753}, {5380,1725}, {5169,1573}, {4986,1989}, {4992,1915},
  {5304,1530}, {5326,2090}, {4956,1902}, {5139,2219}, {4988,2114}, {5092,1936}, {5057,2213}, {4981,2292}, {4973,2014}, {5010,2148}, {5001,1824}, {4994,1982}, {5054,1756}, {5064,1783},
  {4989,1987}, {5317,2029}, {4970,1987}, {4990,1942}, {5107,1688}, {5008,2085}, {5067,1891}, {5156,1669}, {5239,2019}, {5242,1876}, {5037,1832}, {5019,1845}, {5015,1667}, {5070,1644},
  {5051,1674}, {4981,1900}, {5331,2292}, {5044,1688}, {5039,1904}, {5295,1894}, {4991,2046}, {5013,1958}, {5220,2144}, {5107,2101}, {5256,1609}, {5206,1724}, {5318,1708}, {5038,2344},
  {5196,2197}, {5085,1892}, {5038,1912}, {5382,1498}, {5002,2116}, {4973,2033}, {5114,2091}, {4957,2074}, {5326,2377}, {5034,2214}, {5019,2336}, {4934,2011}, {5432,1953}, {5303,1875},
  {5217,2088}, {4982,2059}, {4995,1997}, {5179,1667}, {5401,2007}, {5058,1787}, {5444,1842}, {5123,2292}, {5045,1913}, {5088,2046}, {5038,2175}, {5280,2231}, {5270,2387}, {5006,2218},
  {4979,1908}, {4963,2066}, {5219,2321}, {5219,1480}, {5089,2186}, {5113,1710}, {5263,1743}, {5176,2355}, {4999,2188}, {4985,1985}, {5252,2335}, {5186,1650}, {5405,1565}, {5439,1865},
  {5118,1719}, {5289,2139}, {5334,1609}, {5243,1749}, {4998,1955}, {4994,1989}, {5039,1766}, {5037,2294}, {5209,2162}, {4958,2204}, {4968,1962}, {5267,1980}, {5310,1713}, {4988,2141},
  {5057,1862}, {5150,1983}, {5439,1841}, {4966,2010}, {4998,2095}, {4987,1970}, {5116,1710}, {5154,1474}, {4992,1969}, {5338,1993}, {5024,1829}, {5053,2220}, {4984,1906}, {4969,1967},
  {5370,2243}, {5062,1646}, {5365,2079}, {4964,1940}, {4952,1963}, {5059,2158}, {5097,1898}, {5436,1968}, {5192,1724}, {5005,2027}, {5360,1834}, {4969,1969}, {5393,1626}, {5218,2207},
  {4971,1965}, {5220,2042}, {4999,2052}, {4990,2264}, {4994,2055}, {4983,2243}, {4950,2216}, {5236,2129}, {5366,1452}, {5274,1733}, {5119,1674}, {5391,1792}, {5361,1895}, {5268,1858},
  {5284,1750}, {5129,1790}, {5030,1948}, {4999,1855}, {5101,2235}, {5002,1924}, {5060,1916}, {5007,2126}, {4985,1903}, {5101,1590}, {4999,2152}, {5296,1461}, {5231,1508}, {5373,2340},
  {5409,2090}, {5016,1860}, {5169,2072}, {5039,1942}, {5301,2334}, {5398,2203}, {4981,2120}, {4987,1868}, {5105,1711}, {4967,2122}, {5322,1576}, {5075,1889}, {5338,2215}, {5050,1640},
  {4991,1865}, {4974,2142}, {4993,2193}, {5290,1815}, {5258,1568}, {5083,1774}, {4947,1998}, {5142,1808}, {4978,1967}, {4955,1974}, {4979,2097}, {4948,1914}, {4946,2026}, {5127,1734},
  {5434,1861}, {5207,1817}, {5309,1612}, {5336,1543}, {5140,1767}, {4987,2100}, {5336,2156}, {5042,1875}, {4989,2061}, {5062,1928}, {5353,1752}, {5053,2373}, {4948,2008}, {5468,1842},
  {5081,1720}, {5376,1984}, {5287,2254}, {5237,1587}, {5399,2278}, {4983,2117}, {5094,2055}, {4948,1977}, {5465,1843}, {5007,2184}, {5044,2150}, {5384,2048}, {4991,1979}, {5333,1820},
  {5247,1768}, {5103,1842}, {5005,1779}, {4978,1977}, {5023,1878}, {5088,1869}, {5438,1864}, {5385,1840}, {5391,1822}, {5264,1932}, {4984,1894}, {4984,2068}, {5013,1867}, {5411,1787},
  {5113,1710}, {5075,2250}, {5008,1962}, {5008,1809}, {5280,1673}, {4981,2125}, {5418,2262}, {5361,1926}, {4996,1949}, {5021,1975}, {5094,2096}, {5270,1653}, {4971,1908}, {5019,2244},
  {4961,2048}, {5016,2202}, {5358,2311}, {5416,2242}, {5390,1684}, {5141,2205}, {5297,1809}, {5149,2285}, {5428,1820}, {5329,2230}, {5137,1696}, {4983,2002}, {4943,2003}, {5229,2155},
  {5174,2166}, {5026,2197}, {4977,2203}, {4939,2011}, {5216,1716}, {5421,1796}, {5350,1725}, {5096,1740}, {4983,2174}, {5456,1773}, {4988,1954}, {4990,1948}, {5426,1606}, {5018,2261},
  {5127,2343}, {4985,1919}, {4981,1865}, {5109,1698}, {4972,1926}, {4967,2129}, {5136,1576}, {5002,1812}, {5009,1845}, {5195,2160}, {5062,2370}, {4991,1928}, {4990,1965}, {5190,1668},
  {5165,1843}, {5207,1948}, {4989,2210}, {5263,1999}, {5207,1756}, {5272,1765}, {5068,1963}, {4982,1905}, {4956,2168}, {4993,1995}, {4972,1947}, {4984,1938}, {5109,2328}, {5385,1961},
  {4983,1881}, {5390,1707}, {4983,1962}, {4951,2024}, {4953,2034}, {5113,2106}, {4975,2194}, {5174,2226}, {5098,1704}, {5134,1958}, {5037,1800}, {5286,1568}, {4965,1988}, {4984,1972},
  {5088,1592}, {5245,1641}, {5008,1840}, {5004,1919}, {5447,1838}, {5035,2333}, {5097,1694}, {5024,1969}, {4987,1876}, {5260,2215}, {5016,1957}, {4995,1840}, {5323,2188}, {5010,1985},
  {5422,1576}, {5019,1948}, {5172,1773}, {4990,2198}, {5164,1773}, {5240,2266}, {5410,1778}, {5365,1463}, {5019,1860}, {5136,2233}, {4979,1985}, {4987,1977}, {5087,1883}, {5427,2101},
  {5359,1863}, {5222,1653}, {5319,1520}, {5276,2159}, {4984,1877}, {5182,1723}, {5108,1507}, {5169,1898}, {5389,1571}, {5006,2255}, {4998,1827}, {5283,1890}, {5344,1555}, {5176,2279},
  {4940,2102}, {5357,2122}, {5289,2029}, {5005,2193}, {5213,2076}, {5152,2056}, {5246,2309}, {5266,2063}, {5192,2157}, {4963,2179}, {5169,2155}, {5066,2146}, {4998,2229}, {4968,2146},
  {5111,2076}, {5109,1593}, {5120,1867}, {5103,1711}, {4996,1877}, {5233,1987}, {5316,1745}, {5281,1683}, {5126,1607}, {5312,1985}, {5449,1834}, {5138,1784}, {5122,1930}, {5185,1793},
  {5099,1683}, {5113,1715}, {5047,1966}, {4992,1947}, {5107,1701}, {5367,1887}, {5263,1645}, {5001,2017}, {5433,1911}, {4972,1937}, {5107,1718}, {5151,1812}, {5310,1466}, {5064,2181},
  {5322,1806}, {5004,1972}, {4975,1906}, {5349,2274}, {4997,1989}, {5462,1737}, {5269,2047}, {5071,1875}, {5043,1892}, {5040,1995}, {5400,1877}, {5049,1760}, {5472,1802}, {5074,1913},
  {5025,2313}, {5098,1905}, {5339,1894}, {5089,2315}, {5296,1989}, {5011,2090}, {5142,1614}, {5252,1525}, {5002,1891}, {4992,1848}, {5319,1615}, {4996,2038}, {5169,1611}, {5008,2245},
  {5165,1717}, {5435,1810}, {5321,2277}, {5075,2233}, {4958,2059}, {5241,1903}, {5040,2265}, {4979,2012}, {4995,2060}, {5191,2360}, {4982,2139}, {5085,2094}, {4988,1992}, {4974,1992},
  {5117,1949}, {5028,2214}, {5009,2249}, {5270,2186}, {5259,1727}, {4966,1925}, {5040,1901}, {4985,2091}, {4993,2095}, {5102,1567}, {5008,1953}, {5101,2048}, {5012,1839}, {4996,1995},
  {4956,2179}, {5038,1876}, {5012,1880}, {5001,1928}, {5183,1840}, {5006,1949}, {5268,1910}, {5081,2185}, {4980,1884}, {4984,1864}, {5221,2252}, {5209,2244}, {5406,1921}, {4962,1980},
  {5153,1797}, {4961,2020}, {5461,1850}, {5002,2290}, {5248,1578}, {5218,1680}, {5049,2222}, {4989,2247}, {5053,2121}, {4981,1901}, {4945,2030}, {4982,1902}, {5012,1948}, {5419,1972},
  {5051,1862}, {5093,1899}, {5024,2219}, {5001,2246}, {5392,2217}, {4999,2235}, {5305,2162}, {5320,2210}, {5000,2265}, {4997,2279}, {5034,2352}, {5147,2246}, {5314,2105}, {4964,2204},
  {5268,2026}, {5147,1661}, {5112,1519}, {5177,1581}, {5178,1750}, {5032,1813}, {5017,1940}, {5164,1500}, {5148,1736}, {5180,1834}, {5094,1574}, {5349,1781}, {5163,1736}, {5239,2137},
  {4962,1939}, {5037,1915}, {5170,1796}, {5039,1908}, {5427,1860}, {5233,1890}, {5177,1713}, {5112,1707}, {5117,1702}, {4997,2094}, {4976,2123}, {5401,1777}, {5013,2038}, {5351,1849},
  {5153,2231}, {5351,2365}, {5212,1635}, {5001,1977}, {5062,1737}, {5088,1875}, {5373,2271}, {5098,2066}, {5088,1925}, {5074,2179}, {5012,2064}, {5075,1861}, {5012,1971}, {5004,1977},
  {4932,1983}, {5357,1801}, {4988,1909}, {5160,1779}, {4999,1968}, {5090,1922}, {4993,2049}, {4972,1876}, {5080,1858}, {5083,1929}, {5007,2032}, {5008,2271}, {5211,2070}, {5190,2318},
  {4997,2117}, {4969,2084}, {5151,2112}, {5016,2246}, {4948,2206}, {5291,1748}, {5160,1992}, {5120,1661}, {5046,1786}, {5376,1479}, {5083,1568}, {5330,1869}, {5226,1842}, {5034,1960},
  {4986,1952}, {5198,1787}, {4995,1834}, {5056,1957}, {4993,1832}, {4963,1922}, {5199,1658}, {5027,1853}, {5272,2242}, {4953,1967}, {4994,1845}, {5444,1773}, {5159,2211}, {5030,2247},
  {5420,1832}, {5156,2214}, {5414,1529}, {4998,2029}, {5066,2337}, {5084,1898}, {4957,1928}, {5233,1530}, {5436,1875}, {5117,1839}, {5199,2256}, {5114,2177}, {5220,1873}, {5041,1933},
  {5130,1965}, {5285,1603}, {5132,2363}, {5449,1822}, {5017,1959}, {5286,1439}, {5035,1841}, {5196,1682}, {5119,1587}, {5210,1848}, {5302,1962}, {4945,2023}, {5102,1692}, {5288,1420},
  {4993,2239}, {5341,1715}, {5210,1860}, {5151,1626}, {4976,1949}, {5079,1800}, {5195,1839}, {4998,2069}, {4944,1902}, {5092,2355}, {5271,2137}, {4984,1998}, {5006,2241}, {4941,2030},
  {5227,2211}, {5137,2226}, {5195,2005}, {4969,2217}, {4982,1971}, {5077,1984}, {4995,1980}, {5031,1778}, {5286,1881}, {5201,1630}, {5079,1757}, {5152,1822}, {5345,1896}, {5409,1931},
  {5028,1815}, {5444,1638}, {5051,1658}, {5248,2075}, {5109,2346}, {5160,2029}, {4998,1958}, {4998,1905}, {4960,2168}, {5006,1920}, {5433,1810}, {5333,1960}, {5086,1795}, {5075,2062},
  {5092,2059}, {5376,1711}, {5192,1811}, {5225,1690}, {5022,2163}, {5179,2321}, {5000,1888}, {4980,2088}, {5034,2133}, {4969,1933}, {4973,2195}, {5003,2236}, {5413,1572}, {4967,1937},
  {5044,2094}, {5188,1547}, {5209,1741}, {5001,2185}, {5346,1610}, {4993,1907}, {5019,1968}, {5096,1947}, {5221,2042}, {5249,1466}, {5479,1800}, {4986,2081}, {5046,1904}, {5090,2072},
  {5084,1602}, {5198,1706}, {4997,2191}, {5459,1786}, {5093,2057}, {5049,2226}, {4981,1978}, {4989,1871}, {5015,1979}, {5001,2011}, {5463,1836}, {4947,2013}, {4972,1866}, {4938,2013},
  {4981,2042}, {5032,2303}, {5012,2211}, {5010,2262}, {5304,2199}, {5238,2116}, {5146,2163}, {4997,2125}, {4986,2250}, {4984,2193}, {5383,2031}, {5248,2244}, {5000,2222}, {5306,2062},
  {5008,2227}, {5111,2213}, {5265,2304}, {5130,2030}, {5425,2204}, {5076,1834}, {5168,1483}, {4978,1957}, {5204,1892}, {5423,1777}, {5132,1899}, {5118,1849}, {5175,1921}, {4989,1983},
  {5291,1912}, {5160,1617}, {5163,1588}, {5192,1976}, {5113,1657}, {5065,1787}, {5235,1867}, {5230,2080}, {5069,1858}, {5117,1688}, {4995,1997}, {5059,2404}, {5002,1932}, {4957,1992},
  {4998,2099}, {4930,2004}, {5055,2360}, {5028,1820}, {5065,2390}, {4983,2200}, {5399,1817}, {4968,2210}, {5132,2261}, {4962,2120}, {4948,1906}, {5227,1568}, {4952,1998}, {4933,2229},
  {5235,2085}, {5328,1533}, {5366,2040}, {5110,2296}, {5067,1912}, {4975,2134}, {5173,1971}, {4999,2049}, {5050,2226}, {5039,2135}, {5299,2270}, {5085,1619}, {5135,2113}, {5230,2078},
  {5001,1919}, {5221,2309}, {5124,1804}, {4961,2003}, {4945,2222}, {5137,1843}, {5023,1813}, {5101,1615}, {5103,1706}, {5050,2154}, {5107,2097}, {5086,2109}, {5230,1696}, {5209,2039},
  {5349,2136}, {4983,1903}, {5448,1749}, {5385,1917}, {5067,2267}, {5257,2333}, {5297,1888}, {5392,1974}, {4990,2287}, {5005,1938}, {4990,1974}, {5417,1854}, {4960,2152}, {5044,1903},
  {5004,2256}, {5150,1717}, {5445,1793}, {4940,2024}, {5272,1969}, {4999,2069}, {5203,2181}, {5150,2209}, {5009,2140}, {5095,2238}, {5190,2156}, {4946,2240}, {4990,2296}, {5421,2152},
  {4937,2211}, {5272,2273}, {5341,2241}, {4949,2222}, {4954,2198}, {4962,2008}, {5291,2352}, {5180,2220}, {4945,2034}, {5128,2044}, {5027,2184}, {5343,2004}, {5163,1482}, {5248,1833},
  {5060,1738}, {4973,1984}, {5090,1784}, {5010,1942}, {5114,1862}, {4959,1934}, {5258,1501}, {4994,1974}, {5175,1604}, {5193,1590}, {5199,1578}, {5181,1997}, {5204,1806}, {5277,1776},
  {5318,1831}, {5208,2062}, {5154,1888}, {5197,1730}, {5236,2086}, {5370,2096}, {5092,1752}, {5464,1817}, {5171,1624}, {5028,1824}, {4988,2069}, {5001,2008}, {5412,1734}, {5093,1927},
  {5246,2010}, {5004,1980}, {4987,1959}, {5023,1977}, {5112,1687}, {5320,1964}, {5247,1961}, {5021,1962}, {5002,1881}, {5384,1644}, {5416,1549}, {5038,2256}, {4990,1932}, {5438,1944},
  {5000,2027}, {5064,2188}, {4999,1973}, {4949,1904}, {5258,1963}, {4972,1870}, {5244,1679}, {5016,2255}, {4981,2104}, {5414,2186}, {5025,2293}, {5095,1865}, {4973,1948}, {5009,2195},
  {5242,2097}, {4981,2143}, {4990,1878}, {5272,1457}, {5085,2336}, {5474,1789}, {5023,2100}, {5065,1664}, {5114,1624}, {5112,1709}, {5085,2086}, {5320,2238}, {5042,2320}, {4999,2035},
  {4977,2220}, {5023,2316}, {5028,2095}, {5029,2189}, {5243,2095}, {5303,2116}, {5412,2320}, {5180,2294}, {4966,2198}, {5073,2128}, {5250,2003}, {5283,1557}, {5151,1508}, {5313,1439},
  {5280,1888}, {5334,1685}, {5347,1661}, {5169,1948}, {5147,1763}, {5115,1785}, {5025,1805}, {5307,1929}, {5359,1639}, {5213,1900}, {5231,1908}, {5129,1856}, {5159,1968}, {5252,1541},
  {5309,2244}, {5166,1978}, {5067,1918}, {5108,1858}, {5241,1916}, {5032,2040}, {5230,2020}, {5438,1829}, {5350,1448}, {5410,1883}, {5095,2025}, {4978,1867}, {5067,1638}, {4948,2010},
  {5388,1856}, {5031,1753}, {5414,1946}, {4986,1998}, {5226,2083}, {4953,2223}, {5013,1986}, {5045,2380}, {5401,1511}, {5069,1717}, {5203,2069}, {5232,1691}, {4994,2069}, {5092,1557},
  {5173,2309}, {5185,1817}, {5056,1945}, {5396,1536}, {5001,2250}, {5062,1786}, {5001,1816}, {5000,2007}, {5090,1903}, {5004,2244}, {4995,2244}, {5450,1727}, {4992,1925}, {5274,2071},
  {4983,1947}, {4992,1873}, {5424,1723}, {5066,1904}, {4987,2004}, {5080,1953}, {5129,1879}, {5068,1926}, {5007,1830}, {5112,1713}, {5006,1973}, {5425,2318}, {5251,1802}, {5164,1925},
  {5343,1824}, {5026,2270}, {5130,2258}, {5003,2260}, {5301,2012}, {5264,2185}, {4995,2005}, {5131,2099}, {4957,2207}, {5236,2127}, {5218,2090}, {5248,2163}, {5132,2259}, {5320,2301},
  {5240,2031}, {5130,2314}, {5020,2228}, {5043,2195}, {4993,2187}, {5249,1816}, {5192,1619}, {5275,1530}, {5377,1811}, {4983,1967}, {5082,1572}, {5076,1768}, {5214,1600}, {5367,1545},
  {5098,1946}, {5002,1980}, {5255,1668}, {5185,1571}, {5230,1917}, {5372,1429}, {5353,1821}, {5190,1994}, {5041,1629}, {5081,1788}, {5350,1836}, {5009,1902}, {5134,1826}, {5351,1831},
  {5067,1691}, {5067,1807}, {5215,1517}, {5192,1621}, {5195,1581}, {4986,1962}, {5009,1979}, {5116,1717}, {5247,1817}, {5056,1912}, {5232,2289}, {5407,2024}, {5005,1905}, {4957,1935},
  {5019,2103}, {5257,1989}, {5119,1691}, {5007,2033}, {5237,2105}, {5067,2105}, {5124,1771}, {4952,2114}, {5001,2253}, {5162,2095}, {5000,1961}, {5310,1700}, {4992,1953}, {5392,1917},
  {5077,1635}, {4974,1870}, {5275,1947}, {5007,1965}, {5417,1815}, {5058,2288}, {4998,1917}, {5091,2199}, {4996,2238}, {5004,1876}, {5304,1566}, {4983,2239}, {5149,1862}, {4994,2235},
  {5012,1986}, {5042,2274}, {5314,1692}, {5013,2093}, {5371,2071}, {5040,2104}, {5060,1911}, {5383,1807}, {5215,1930}, {5218,2056}, {5206,2105}, {5353,2073}, {5089,2012}, {4989,2229},
  {5005,2113}, {5089,2404}, {5006,1970}, {5145,2268}, {5033,2119}, {5121,1580}, {5024,2253}, {5030,1749}, {5009,2257}, {5401,1892}, {5475,1838}, {5436,1756}, {5213,2080}, {5394,1553},
  {5182,2094}, {5263,2159}, {5212,2034}, {5076,2248}, {4957,2052}, {5216,2091}, {5170,2289}, {5101,1880}, {5197,1782}, {4958,2201}, {5071,1943}, {5275,1794}, {4968,2197}, {5324,2179},
  {5177,2232}, {5052,2019}, {4973,2009}, {5026,2130}, {5292,2208}, {4961,2209}, {4975,2019}, {5162,2227}, {4984,2237}, {5096,2112}, {5198,2168}, {5271,2333}, {5252,2313}, {4953,2085},
  {5409,2192}, {5140,2048}, {5114,2011}, {5077,2189}, {5422,2135}, {5064,1791}, {5130,1838}, {5114,1915}, {5060,1674}, {5120,1890}, {5043,1810}, {5103,1727}, {5387,1594}, {4980,1974},
  {5119,1679}, {5199,1991}, {5309,1862}, {5116,1829}, {5428,1850}, {5231,1836}, {5122,1625}, {5166,1704}, {5270,1510}, {5057,1816}, {5104,1789}, {5267,1532}, {5149,1833}, {5146,1883},
  {5150,1845}, {5269,1507}, {5178,2070}, {5217,1646}, {5059,2101}, {4998,1836}, {5043,1943}, {5018,1979}, {5012,2086}, {5039,1814}, {5078,2211}, {5392,2090}, {5164,1506}, {5124,2077},
  {4981,2166}, {5218,2294}, {4995,2129}, {4994,1972}, {4951,1998}, {5406,1493}, {5003,2193}, {5274,1926}, {5432,2022}, {5342,1810}, {4970,2190}, {5124,2359}, {5053,1801}, {5082,1816},
  {5376,2046}, {5375,2024}, {4943,1967}, {5480,1837}, {5012,1830}, {5483,1831}, {5161,1706}, {5170,2233}, {4985,1895}, {5034,1810}, {5229,2081}, {5019,1957}, {5113,2096}, {5408,1823},
  {5330,2203}, {5235,1873}, {5072,2267}, {5094,1718}, {5063,2348}, {5008,2045}, {5105,2389}, {5129,2215}, {5040,1818}, {4966,2200}, {5037,2035}, {4953,1901}, {5082,2274}, {4999,1867},
  {5030,2081}, {5015,1988}, {5104,2183}, {5034,1799}, {5251,1909}, {5164,2174}, {5126,1832}, {5010,2196}, {4999,2246}, {5133,2107}, {5048,2002}, {5421,1767}, {5000,1907}, {5141,2340},
  {5075,1668}, {4991,1963}, {5421,1895}, {5070,2075}, {5163,1797}, {5187,2163}, {4988,2201}, {4988,1987}, {5309,1919}, {5347,1803}, {4988,1892}, {5199,2150}, {5074,1802}, {5425,1885},
  {5004,1959}, {5017,2073}, {5139,2319}, {5092,1920}, {5318,2293}, {5065,2189}, {5185,2138}, {5053,2340}, {5094,2042}, {5084,2218}, {5100,2332}, {5218,2086}, {5030,2240}, {4987,2280},
  {5315,2182}, {5381,2008}, {4987,2029}, {5010,2173}, {5214,2077}, {5332,2067}, {5132,2189}, {5156,2251}, {4986,2236}, {5172,2034}, {4969,2248}, {5225,1547}, {5427,1610}, {5418,1612},
  {5241,1792}, {5024,1808}, {5133,1542}, {5400,1470}, {5114,1678}, {5196,1596}, {5303,1778}, {5086,1687}, {4976,1969}, {5306,1892}, {5116,1833}, {5156,1939}, {5278,1854}, {4963,1913},
  {5413,1604}, {4978,1876}, {5054,1923}, {5230,1544}, {5295,2296}, {5009,1830}, {5269,1470}, {5122,2374}, {5054,2355}, {5147,2091}, {5151,2072}, {5327,2001}, {4954,2205}, {5123,2278},
  {5313,1461}, {4996,1978}, {4999,1859}, {5476,1840}, {4981,1876}, {5466,1721}, {5086,2232}, {4982,1880}, {5085,2249}, {5104,1645}, {5217,2129}, {5233,2304}, {5339,1769}, {5423,1863},
  {5249,1901}, {5150,1916}, {5024,1997}, {4951,1972}, {5377,1491}, {5437,2287}, {5412,1891}, {5090,1839}, {4978,2024}, {5260,2118}, {5013,2043}, {5419,1915}, {5370,1579}, {5211,2213},
  {5002,1965}, {5033,1806}, {5284,2099}, {5097,1928}, {5072,1943}, {5410,1544}, {5429,2256}, {5021,1951}, {5056,1797}, {5459,1846}, {5087,2201}, {4994,1961}, {5098,2112}, {4989,2076},
  {5204,2097}, {5102,1892}, {5408,1501}, {5315,1955}, {4950,1898}, {5003,1953}, {5283,1987}, {5197,2142}, {5314,1848}, {5003,1970}, {4992,2069}, {5095,2048}, {5068,2011}, {4984,2161},
  {5195,1572}, {5420,1585}, {5171,1771}, {5142,1842}, {5426,1860}, {5188,2155}, {5223,1816}, {5094,1816}, {4995,2267}, {4989,2256}, {5003,2175}, {5434,1903}, {5006,1976}, {5434,1880},
  {5267,1950}, {4993,2107}, {5060,1997}, {5058,1978}, {4950,1985}, {5247,2073}, {5070,2257}, {5483,1821}, {5294,2009}, {5032,2165}, {5272,2125}, {5208,2016}, {5065,2126}, {5021,1956},
  {5227,1987}, {4970,2193}, {5410,1508}, {4989,2082}, {5423,1621}, {5427,1868}, {5082,2355}, {5129,1635}, {5088,2112}, {5190,2004}, {5267,1750}, {5014,1839}, {5012,2082}, {5037,2146},
  {5368,2310}, {5075,2283}, {5080,2304}, {5241,2133}, {5173,2085}, {5132,1720}, {5202,1574}, {5263,1623}, {5052,1750}, {5001,2087}, {4946,1916}, {4962,2211}, {5174,1972}, {5015,2091},
  {5192,1754}, {5208,2055}, {5167,1598}, {5112,1581}, {5338,1527}, {5165,2109}, {5138,2138}, {5013,1833}, {5255,2170}, {5201,1980}, {5463,1851}, {5461,1704}, {5059,1918}, {5374,1865},
  {5420,1737}, {5000,2008}, {4951,1994}, {4958,2237}, {5037,2089}, {5208,2007}, {5213,2303}, {4975,2073}, {5191,2287}, {5283,2220}, {5074,1808}, {5009,1971}, {5088,1699}, {4987,1979},
  {5276,1512}, {5099,2214}, {5037,2232}, {5159,1571}, {5366,1667}, {5327,1815}, {5254,2190}, {5073,2010}, {4986,2053}, {4996,2012}, {5409,2265}, {5341,1976}, {4958,2041}, {5172,2196},
  {5125,1685}, {5035,2208}, {5195,1509}, {5099,2373}, {5278,2070}, {5084,1956}, {5002,2316}, {4934,2206}, {5102,1746}, {5167,1994}, {5024,2060}, {5042,2359}, {5299,1506}, {4946,2226},
  {5258,1948}, {5012,2051}, {5219,2019}, {5161,1696}, {5125,2017}, {5207,2229}, {5070,2045}, {4984,2014}, {5310,2018}, {5344,1910}, {5107,1786}, {5207,1698}, {4997,1993}, {5163,1701},
  {4950,1988}, {4994,1968}, {5270,1879}, {5048,2247}, {5066,1909}, {5225,2081}, {5032,2296}, {4977,1873}, {5128,2364}, {4986,2104}, {5066,2051}, {4985,2008}, {5340,2304}, {5428,1667},
  {5169,1637}, {5117,2379}, {5335,1492}, {5248,1524}, {5162,2081}, {5208,2106}, {5220,2080}, {5007,2259}, {5148,2267}, {5063,1913}, {5210,1554}, {4999,1978}, {5393,2024}, {5111,2003},
  {5333,1937}, {5101,1976}, {5148,1495}, {5105,1731}, {5019,2262}, {5020,1828}, {5060,1924}, {5301,1916}, {5015,1978}, {5103,2285}, {5354,1447}, {5151,1903}, {5270,1512}, {5135,1882},
  {5429,1896}, {4979,1972}, {4999,2068}, {5023,2004}, {5260,1676}, {5421,1877}, {5298,1977}, {4937,2242}, {4981,1955}, {5031,1942}, {5105,1661}, {5225,1901}, {5239,2239}, {5425,2266},
  {5003,2252}, {5096,2244}, {5044,1781}, {5179,1851}, {5086,1906}, {5019,2240}, {5114,1692}, {5115,1769}, {5187,2220}, {5307,2154}, {5044,2014}, {5145,2250}, {5290,2156}, {5077,1693},
  {5275,1538}, {5012,1982}, {5013,2013}, {5131,2297}, {5409,1758}, {5000,1978}, {5258,2229}, {4986,2283}, {4999,2259}, {5263,2223}, {5275,1892}, {5068,2194}, {5211,1737}, {5093,1992},
  {5405,1876}, {5399,1953}, {5109,1710}, {5424,1629}, {5314,1928}, {4955,1979}, {4956,2210}, {5176,2138}, {5123,2198}, {5348,2009}, {5347,2215}, {5377,2282}, {5320,1780}, {5278,1495},
  {5057,1805}, {5104,1962}, {5134,1924}, {5091,1624}, {5073,1671}, {5138,2039}, {5230,2282}, {5170,1678}, {5153,2022}, {5086,1962}, {4970,1907}, {4971,1910}, {5413,1820}, {5203,2173},
  {5019,1826}, {5091,2283}, {5100,2171}, {5196,2020}, {5221,1793}, {5356,1772}, {5289,1769}, {5063,1988}, {5238,2078}, {5435,1813}, {5071,1913}, {5109,1719}, {4965,2167}, {5302,2044},
  {5478,1816}, {5223,1681}, {5287,2167}, {5166,2085}, {5283,2376}, {5100,2080}, {5162,2132}, {5274,1541}, {5419,1904}, {5015,1976}, {5416,1558}, {5004,1949}, {5038,1982}, {5118,1814},
  {4986,1994}, {5052,1678}, {5306,1893}, {5064,1948}, {5128,1781}, {5014,1837}, {5403,1505}, {5385,2114}, {5125,2157}, {5123,1567}, {5310,1508}, {5040,1791}, {5397,1462}, {4977,1886},
  {5189,1588}, {4998,1979}, {5447,1774}, {5087,1823}, {5172,2350}, {5267,2232}, {5235,2261}, {4999,2040}, {5413,1630}, {5126,1864}, {5089,1713}, {5119,2104}, {5000,1792}, {5224,1694},
  {5002,1907}, {5003,2044}, {5110,1839}, {5061,1941}, {5082,2000}, {5020,2096}, {5144,2059}, {5109,2148}, {5277,2054}, {4925,2269}, {5122,2243}, {5387,2267}, {5214,2096}, {4986,2006},
  {5316,1661}, {4998,1920}, {5108,1918}, {5459,1848}, {5326,1910}, {5204,1561}, {5177,1594}, {5014,2010}, {5074,2350}, {5007,1833}, {5079,2211}, {5120,1698}, {5110,2298}, {5016,2258},
  {5107,1610}, {5203,1767}, {5010,1958}, {5420,1709}, {5054,1741}, {4995,1945}, {5102,2154}, {5048,1986}, {5101,1696}, {4995,2030}, {5226,2068}, {5230,1691}, {5011,1970}, {4956,2056},
  {4991,2230}, {5172,2252}, {4987,1957}, {5398,2256}, {5355,2345}, {5429,1945}, {5122,1904}, {5442,1741}, {5015,2085}, {5012,2011}, {5279,2069}, {5121,1811}, {5072,1853}, {5065,1932},
  {5227,2046}, {5060,2085}, {4974,1921}, {5177,1921}, {4982,2005}, {4983,2100}, {4995,2259}, {4959,2211}, {4955,2191}, {5089,2148}, {5031,1977}, {5425,1848}, {5110,1963}, {5164,1817},
  {5236,2085}, {5139,2032}, {5460,1850}, {4986,1956}, {5146,2232}, {5119,1718}, {5272,1543}, {5434,1923}, {5163,2115}, {5325,1857}, {5433,1897}, {5423,1865}, {5209,2100}, {4997,1974},
  {5452,1666}, {4978,1878}, {5006,2064}, {5385,1432}, {5064,1934}, {5155,1520}, {5057,1715}, {5138,2098}, {4978,2167}, {5301,2306}, {5193,2130}, {4986,2241}, {5135,2110}, {5130,2244},
  {5281,2087}, {5041,2138}, {5295,2176}, {5038,1741}, {5092,1562}, {5424,1923}, {5154,1764}, {5180,1819}, {5247,1889}, {5219,2052}, {5416,1541}, {5134,2275}, {5325,1499}, {5204,2100},
  {5169,1833}, {5111,1689}, {5198,1900}, {4988,2085}, {5234,2003}, {5467,1762}, {5119,1985}, {5303,2173}, {5109,1631}, {5136,2079}, {4944,1914}, {4947,1996}, {5169,2181}, {5147,2181},
  {5161,2005}, {4982,1878}, {5384,1869}, {4991,2075}, {5022,2167}, {5310,1833}, {5014,1985}, {4998,2252}, {4991,2094}, {4964,2149}, {5220,2156}, {5082,2191}, {5190,2271}, {5202,2035},
  {4979,2133}, {5152,2309}, {5093,1963}, {4949,1982}, {5090,1484}, {4965,2054}, {4984,1952}, {5232,1495}, {5113,2144}, {5209,2107}, {5195,1921}, {5267,2076}, {5250,1591}, {5227,2258},
  {5396,1497}, {5142,2027}, {5290,1977}, {5210,1837}, {5041,1719}, {5102,2368}, {5028,2230}, {4978,2185}, {5115,1841}, {5161,1689}, {5222,1722}, {5276,2212}, {4996,2308}, {5315,2066},
  {5272,1911}, {4989,2099}, {5019,2077}, {5318,2156}, {5082,2374}, {5199,1506}, {5034,2166}, {5091,2365}, {5330,2365}, {5044,1779}, {5109,1844}, {4997,1970}, {5220,1625}, {4943,2224},
  {4980,1874}, {5065,1994}, {5200,1575}, {5118,1502}, {4981,2023}, {5258,2274}, {5263,1540}, {5046,1994}, {5221,1958}, {5354,2009}, {5211,1848}, {5082,2317}, {5115,1933}, {5236,1928},
  {5404,2336}, {5204,2196}, {5291,2072}, {5188,2183}, {5190,1949}, {5433,1874}, {5228,1860}, {5257,1491}, {5014,2113}, {5215,1805}, {5224,1762}, {5308,2004}, {4972,2116}, {5449,1671},
  {5038,1808}, {4995,1985}, {5146,2292}, {5133,2145}, {4978,2138}, {5112,1633}, {5294,1957}, {5159,1688}, {5342,1514}, {5211,1733}, {5045,1936}, {5113,1797}, {5421,2291}, {5002,1916},
  {5115,2022}, {5278,2251}, {5332,1850}, {5351,1874}, {5060,2023}, {4979,1962}, {5335,2268}, {4980,1890}, {5202,2033}, {5483,1824}, {5053,2384}, {4997,1972}, {4995,2132}, {5054,2153},
  {5085,2137}, {5098,2108}, {4980,2255}, {5157,2158}, {4970,2275}, {5010,2044}, {5206,2110}, {5107,1933}, {5183,1534}, {4991,1881}, {5073,1964}, {5216,1918}, {5160,1605}, {4998,2010},
  {4990,2072}, {5029,2181}, {5271,1465}, {5043,2316}, {4959,2048}, {4986,2190}, {5063,1956}, {5076,1793}, {5070,1778}, {5014,1976}, {5251,2142}, {5014,2011}, {4947,2266}, {5277,2342},
  {5367,1681}, {5016,1980}, {5167,1961}, {5009,1983}, {5140,2218}, {5431,1652}, {5290,1828}, {5226,2225}, {5038,2240}, {5096,1557}, {5074,2251}, {5204,1777}, {4989,2022}, {5163,2277},
  {5103,1588}, {5022,1956}, {5238,1983}, {5394,2188}, {5348,2295}, {5320,1658}, {5106,1517}, {5405,1940}, {5233,1717}, {5032,2221}, {5036,1807}, {5211,2159}, {5045,1671}, {5428,1696},
  {5105,1709}, {5052,2099}, {4948,2021}, {5041,1899}, {5013,1946}, {4978,2019}, {4956,2054}, {5173,2051}, {5278,1872}, {5418,1955}, {5115,1605}, {5296,1762}, {5059,2338}, {5063,1968},
  {4979,2140}, {5134,2114}, {5067,2295}, {4995,2027}, {5104,2302}, {5127,2106}, {5124,1898}, {5264,2094}, {4993,2028}, {4959,2162}, {5122,1935}, {5253,1827}, {5320,1473}, {4949,1997},
  {4990,2244}, {5425,1596}, {5236,1632}, {4945,1989}, {5322,1862}, {5058,1945}, {4981,2252}, {5159,1476}, {5088,1658}, {5334,1956}, {4988,2242}, {5392,1885}, {5090,1826}, {5222,2168},
  {5047,2344}, {5068,1782}, {5130,1721}, {5159,1975}, {5325,1960}, {5074,2251}, {5229,1736}, {5201,2055}, {5112,2063}, {5001,1966}, {4988,1973}, {5446,1678}, {5421,1599}, {5073,1766},
  {5330,1878}, {5153,2275}, {5079,2123}, {5035,1979}, {5023,1996}, {5164,2210}, {5106,1719}, {5170,2292}, {4995,2034}, {4954,1984}, {5115,2133}, {5060,1953}, {5248,2130}, {5151,1516},
  {5388,2044}, {5027,1961}, {5131,2011}, {5093,2203}, {5345,2309}, {5214,2283}, {5024,2323}, {4980,1969}, {5146,1939}, {5231,1705}, {5153,2064}, {5162,1593}, {5004,1826}, {5354,1696},
  {5137,2004}, {5263,1614}, {5221,2076}, {5294,2055}, {5015,2262}, {5288,1501}, {5382,1738}, {5096,1926}, {5425,1617}, {5316,2079}, {5091,2370}, {5328,1478}, {5198,1861}, {5019,2074},
  {5274,1467}, {5069,2165}, {5017,2077}, {5397,1457}, {5283,1445}, {4979,1870}, {5165,1843}, {5115,2380}, {5047,1660}, {5214,1981}, {5001,2070}, {5237,2132}, {5256,2129}, {4944,2241},
  {5016,2000}, {5116,1747}, {5403,1553}, {5126,2264}, {5294,1886}, {5008,1776}, {5430,1860}, {5002,1803}, {5180,1607}, {5075,1685}, {5125,1704}, {5025,2332}, {5026,1827}, {4994,1966},
  {5222,2026}, {5087,2401}, {5081,1609}, {5198,2035}, {4951,2150}, {5178,1885}, {5054,1737}, {5169,2320}, {5230,1919}, {5190,1801}, {4944,2181}, {5303,2072}, {5065,2165}, {5171,2003},
  {5159,2301}, {5306,2035}, {5238,1596}, {5090,2122}, {5128,2147}, {4921,2233}, {5300,1851}, {5336,2120}, {5056,2153}, {5291,1503}, {5119,1980}, {5250,1871}, {5305,1926}, {5093,2335},
  {5263,2023}, {5329,1927}, {4978,2265}, {5256,1860}, {5249,1926}, {5288,2003}, {5025,2078}, {5024,2072}, {5334,1444}, {5188,1912}, {5194,2095}, {5251,2053}, {5190,2108}, {5232,2026},
  {5195,2177}, {5222,2002}, {5085,2213}, {5243,2164}, {5109,2228}, {5148,1953}, {5043,2215}, {5144,2266}, {5244,1851}, {5250,2231}, {5298,2107}, {5206,1932}, {5147,2296}, {5227,2191},
  {5175,2039}, {5320,2048}, {5168,2096}, {5294,1925}, {5309,2005}, {5277,1956}, {5204,2218}, {5059,2045}, {5218,1946}, {5284,2134}, {5220,1994}, {5283,2122}, {5226,1956}, {5155,2097},
  {5260,2058}, {5124,2178}, {5254,2012}, {5095,2301}, {5127,2263}, {5172,1915}, {5274,2094}, {5295,2141}, {5253,2035}, {5230,1971}, {5189,2042}, {5189,2025}, {5284,2298}, {5188,2343},
  {5309,2244}, {5186,2314}, {5257,2256}, {5120,2103}, {5238,2197}, {5096,2207}, {5256,2292}, {5091,2144}, {5183,2081}, {5104,1893}, {5333,1907}, {5219,1843}, {5311,1482}, {5152,1654},
  {5400,2256}, {5126,1955}, {5260,1503},
};

# Urban Explorer • edytor świata na Windows

Gra domyślnie otwiera Powiśle. W menu wybierz **Go to Manhattan** lub **Go to Powisle**. Gra uruchomi się ponownie w wybranym mieście. Mapy mają niezależne postępy i albumy. Świat Warszawy jest autorską interpretacją obu brzegów Wisły.

## Powiśle i Praga

Przy oznaczonych drzwiach Elektrowni od strony Zajęczej naciśnij **E** i trzymaj **W**. Na dachu obróć się ku przeciwnej stronie ulicy i włącz lornetkę klawiszem **B**. Do zejścia służy **E** przy wyjściu z klatki i **S**. Drabinki techniczne łączą dach z nadbudówkami.

To pomniejszony model do gry. Lokalne osie podążają wzdłuż Wisły i mostu. Układ ulic, proporcje obiektów i ich detale są przybliżone. W pliku world.json parametr escarpment opisuje położenie górnej i dolnej krawędzi skarpy oraz jej wysokość w metrach. Pole stadium zawiera środek stadionu. Modele regionalne znajdują się w worlds/powisle/architecture.inc i worlds/district.inc.

## Powiśle 1:1

Pozycja **GO TO POWISLE 1:1** w menu otwiera mapę zbudowaną z danych OpenStreetMap i wysokości terenu GUGiK. Mapa sięga od Nowego Światu do Alei Zielenieckiej i od mostu Świętokrzyskiego do Trasy Łazienkowskiej. Edytor F2 jest na niej wyłączony. Natężenie ruchu i liczbę pieszych (od 0 do 1) ustawia worlds/powisle-osm/population.json. Plik worlds/powisle-osm/geo.json tworzy skrypt tools/import_osm.py. Opcja --refresh pobiera aktualne dane OSM. Dane mapy: © autorzy OpenStreetMap, licencja ODbL.

## Pierwsza zmiana

1. Wybierz **Open Case** lub **Continue**. Stań na chodniku i zamknij notes.
2. Naciśnij **F2**. Poruszaj kamerą myszą albo WASD. Rolka zmienia wysokość.
3. Ustaw środek widoku na wolnym miejscu przy bulwarze. Naciśnij **1** i **Enter**, aby posadzić drzewo. Po przebudowie mapy pojawi się komunikat o zapisie.
4. Kliknij obiekt lub naciśnij spację, przesuń celownik i zatwierdź nowe położenie Enterem. **Delete** usuwa zaznaczony element. **F2** albo **Esc** zamyka edytor.
5. Przyciski **2** i **3** dodają latarnię i ławkę. Na Powiślu **4** dodaje kamienicę. Edytor chroni przed usunięciem budynku używanego w śledztwie.

Każde zatwierdzenie zapisuje zmieniony plik z kopią poprzedniej wersji pod rozszerzeniem .bak. Aby cofnąć ostatnią zmianę, skopiuj zawartość kopii do odpowiedniego pliku JSON i naciśnij **F5**. Przeładowanie zaczyna bieżącą sprawę od początku. Zakończone sprawy zachowują status. Przebudowa Manhattanu może chwilę potrwać.

## Dane

Edytuj katalog **worlds** obok pliku EXE. W repozytorium po kompilacji będzie to **build/powisle/worlds**. Skrypt kompilacji kopiuje tylko brakujące pliki JSON. Aby przenieść zmiany do repozytorium, skopiuj wybrane pliki z katalogu gry do odpowiadającego katalogu źródłowego.

| Plik | Zakres |
| --- | --- |
| world.json | Nazwa, start, identyfikator budynku obserwacji i przesunięcie dachu. Na Powiślu także brzegi i oś mostu. |
| buildings.json | Położenie środka, rozmiary, kolor RGB jako liczba i widoczność. Powiśle ma też liczbę pięter i kierunek frontu. |
| streets.json | Na Powiślu prostokąty ulic i ich nazwy. Na Manhattanie połowy szerokości jezdni w kolejności alei i ulic 33–60. |
| objects.json | Dodane drzewa, latarnie i ławki. |
| population.json | Udziały od 0 do 1. Na Powiślu dotyczą spacerowiczów i zaparkowanych pojazdów. Zmiany liczby aut uwzględnia ponowny start. |
| missions.json | Pięć spraw. Ostatni wpis to początkowa obserwacja. Następne cztery są rozgrywane od pierwszego wpisu. Każda sprawa ma dwa tropy i trzy odpowiedzi. Pole correct liczymy od zera. |

Współrzędne są w metrach. X rośnie na wschód, Z na południe. W tropie zawierającym pole building wartości x i z oznaczają przesunięcie od środka budynku. Przesunięcie budynku przesuwa te tropy. Dla pozostałych tropów współrzędne są bezwzględne. Po zmianie rozmiarów sprawdź pozycję wejścia, dostępność tropów i widoczność podejrzanego. Edytor nie sprawdza każdej możliwej kolizji.

## Zakres pierwszej wersji

Manhattan zawiera katalog 5468 budynków zwykłych kwartałów. Zmiany nakładają się na plan proceduralny. Obiekty specjalne, siatka dróg, mosty i część dekoracji pozostają w silniku. Nowe obiekty na Manhattanie należy stawiać w obrębie kwartałów. W edytorze można przesuwać budynki Manhattanu lokalnie, w granicach 15 metrów na zmianę. Zmiany ulic i scenariuszy wykonuje się w JSON. Narzędzie export-manhattan.cpp odtwarza bazowy katalog i pierwotne sprawy w build/export.

Powiśle ma własną uproszczoną mapę, most i osobne śledztwa. Zabudowa mieszkalna ma powtarzalne fasady wzorowane na warszawskich blokach. Elektrownia i Kopernik mają własne bryły. Ruch na bulwarach obejmuje pieszych i dostępne pojazdy. Automatyczny ruch drogowy po warszawskiej sieci ulic nie jest jeszcze obsługiwany. Gra obsługuje dwa przygotowane miasta. Dodanie trzeciego profilu, dodatkowych etapów misji lub nowego rodzaju obiektu wymaga zmiany silnika.

## Wspinaczka i pojazdy

Parapety, glify, nadproża, gzymsy, balkony i balustrady są fizyczne. **W** i **Spacja** przy ścianie to skok z chwytem najbliższej krawędzi. Na ścianie **W** podciąga, **A/D** przesuwa wzdłuż krawędzi, **S** opuszcza, **Spacja** z kierunkiem przeskakuje na kolejny chwyt, a **Shift** puszcza. Z balkonu wystarczy spojrzeć na sąsiedni balkon i nacisnąć **Spację**.

Wszystkie pojazdy prowadzi się jak pieszego: WASD względem kamery, mysz obraca widok, **Ctrl** przyspiesza. Rowery miejskie stoją przy stojakach, a hulajnogi przy ławkach; **F** wsiada i zsiada.

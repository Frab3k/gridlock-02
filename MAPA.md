# Urban Explorer • Powiśle 1:1

Gra ma jeden świat: Powiśle zbudowane z danych OpenStreetMap i wysokości terenu GUGiK. Mapa sięga od Nowego Światu do Alei Zielenieckiej i od mostu Świętokrzyskiego do Trasy Łazienkowskiej. Dane mapy: © autorzy OpenStreetMap, licencja ODbL.

## Dane

Pliki leżą w katalogu **worlds/powisle-osm**. Gra czyta kopię obok pliku EXE, czyli **build/powisle/worlds/powisle-osm**. Skrypt kompilacji zawsze odświeża tam geo.json i looks.json, a pozostałe pliki kopiuje tylko wtedy, gdy ich brakuje.

| Plik | Zakres |
| --- | --- |
| looks.json | Wygląd pojedynczych domów według prawdziwych: kolor i materiał, okna, balkony, parter, szklane piętro na dachu. |
| geo.json | Cała mapa. Tworzy go `py tools/import_osm.py`; opcja `--refresh` pobiera aktualne dane OSM. |
| population.json | Natężenie ruchu i liczba pieszych, od 0 do 1. |
| missions.json | Pięć spraw. Ostatni wpis to początkowa obserwacja z dachu. Pole correct liczymy od zera. |
| world.json | Nazwa świata. |

Współrzędne są w metrach: X rośnie na wschód, Z na południe. Po odświeżeniu danych OSM sprawdź położenie tropów w missions.json. Dawny edytor F2 obsługiwał tylko stare światy i został usunięty razem z nimi.

## Pociągi i tunel

Ulice i tory wyrównuje moduł tools/grade.py. Czerwone pociągi podmiejskie stają na 24 sekundy na stacjach **Warszawa Powiśle** i **Warszawa Stadion**; wejdź przez otwarte drzwi i jedź. Niebieskie dalekobieżne przejeżdżają bez zatrzymania. Pociąg potrąca osoby na torach. Tunel Wisłostrady jest otwarty dla aut i pieszych. W połowie, w obu kierunkach, są przystanki autobusowe ze schodami na ulicę.

## Wspinaczka i pojazdy

Parapety, glify, nadproża, gzymsy, balkony i balustrady są fizyczne. **W** i **Spacja** przy ścianie to skok z chwytem najbliższej krawędzi. Na ścianie **W** podciąga, **A/D** przesuwa wzdłuż krawędzi, **S** opuszcza, **Spacja** z kierunkiem przeskakuje na kolejny chwyt, a **Shift** puszcza. Z balkonu wystarczy spojrzeć na sąsiedni balkon i nacisnąć **Spację**.

Wszystkie pojazdy prowadzi się jak pieszego: WASD względem kamery, mysz obraca widok, **Ctrl** przyspiesza. Rowery miejskie stoją przy stojakach, a hulajnogi przy ławkach; **F** wsiada i zsiada.

## Most Poniatowskiego i Elektrownia

Z mostu i wiaduktu schodzi się prostymi schodami w czterech wieżyczkach: przy Kruczkowskiego i przy Solcu. Pod wiaduktem, w łukach, są przeszklone lokale CH Arkada. Na torach nie ma tramwajów. Elektrownia Powiśle ma cztery wejścia; food hall jest w dawnej maszynowni od strony Wisły. Plan dalszych przeróbek miasta jest w pliku SEKTORY.md.

## Koniec mapy

Każda ulica, która wychodzi poza mapę, kończy się skrzyżowaniem z ulicą **Objazd**. W Warszawie jej nie ma: łączy końce prawdziwych ulic, żeby samochody miały dokąd skręcić. Za skrzyżowaniem stoją biało-czerwone zapory z tablicą „W budowie”, a dookoła mapy ogrodzenia budowy. Ulicę i skrzyżowania dodaje `tools/edge.py`, ogrodzenia rysuje `worlds/rim.inc`, a `URBAN_RIM=1` w programie testowym sprawdza przejazd i to, czy nikt nie wyjdzie poza mapę. Nad Wisłą, przy kolei i na najbardziej stromym odcinku skarpy Objazd jest przerwany.

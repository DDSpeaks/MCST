# MCST-Watchdog 1.22.30 / Tracker Bridge V195

## Mitä tämä versio lisää

Position History on nyt ohjatun testin neljäs sivu. Kun kaikki neljä sivua on luettu, verrattu MC:hen ja vahvistettu, ohjelma tallentaa uuden historiaprofiilin. Normaali seuranta voi tämän jälkeen kerätä historiatiedot kuukausinäkymää varten. Aiempi kolmen sivun profiili ja oma TradingData-tietokanta säilyvät.

Trading Performance -näkymä näyttää:

- Valitun aikavälin Position History -riveistä lasketun raportoidun P/L:n kuukausittain, erikseen broker/profiili-, tili- ja valuuttakohtaisesti.
- Tilin ensimmäisen ja viimeisimmän tallennetun saldo/equity-tilannekuvan kullekin kuukaudelle sekä niiden tallennusajat.
- Historiarivien yksityiskohdat, ohitetut summat ja puuttuvien tietojen syyt.
- Päivämäärä-, tili- ja broker/profiilisuodattimet sekä Save report... -viennin UTF-8-tekstitiedostoksi.

P/L-summat ovat MC:n raportoimien Position History -arvojen summia, eivät vahvistettua nettotuottoa. Kuluja, käteisvirtoja ja tapahtumarivien taloudellista merkitystä ei ole kokonaisuutena varmennettu. Valuuttoja ei muunneta eikä yhdistetä toisiinsa. Tarkista MC:n oma historian aikarajaus; Watchdog voi kerätä vain MC:n tarjoamat rivit eikä väitä koko kuukauden historian olevan varmasti mukana.

## Asennus ja profiilin laajentaminen

1. Käännä MCST.sln Visual Studio 2022:ssa: Release / x64.
2. Sulje Watchdog ja MC-instanssit ennen käytössä olevan DLL:n vaihtoa. Päivitä sekä EXE että Tracker Bridge DLL. Säilytä omat INI-tiedostot ja TradingData-kansio.
3. Käynnistä uudelleen ja varmista Watchdog 1.22.30 / Bridge V195.
4. Avaa MC:ssä Order and Position Tracker ja lataa Position Historyyn haluttu historiallinen aikaväli. Valitse Test Trackerissa kyseisen MC-instanssin PID ja aloita esitarkistus.
5. Testaa samassa sessiossa Accounts, Open Positions, Recent Logs ja uutena Position History. Lue kultakin yksi solu, yksi rivi ja koko taulukko. Vertaa kaikki palautetut tiedot MC:hen, syötä todellinen ei-tyhjien rivien määrä ja vahvista sivu. Tyhjä sivu vahvistetaan luvulla 0 ja vertailuruudulla; vähintään yhdellä neljästä sivusta pitää olla tietoja.
6. Kun kaikki neljä tilaa ovat CONFIRMED, paina Recheck and save profile. Ohjelma tekee neljä uusintalukua ennen profiilin hyväksymistä. Odota PROFILE SAVED -ilmoitusta.
7. Sulje testi-ikkuna ja anna normaalin seurannan päivittää tiedot. Avaa Trading Performance ja paina Refresh / Calculate. Valitse päivämäärät muodossa YYYY-MM-DD; tili ja broker/profiili voivat olla tyhjiä (kaikki).
8. Käynnistä Watchdog myöhemmin uudelleen ja varmista profiilin uudelleenkäyttö. Jos jokin vaihe epäonnistuu, käytä testi-ikkunan Copy results tai Save results... -toimintoa. Kuukausinäkymässä on erillinen Save report... -painike.

Aiempi profiili [Profile.Guided-Tracker-6B0349D7-3354624] jää koskematta. Uusi tallennetaan erilliseen osioon [Profile.Guided-Tracker-History-6B0349D7-3354624], vähimmäisversio V195. Se saa etusijan vain ollessaan käytössä ja kelvollinen. Jos neljän sivun testi ei vielä onnistu, aiempi kolmen sivun normaali seuranta voi edelleen käyttää aiempaa profiilia. Uuden Position History -ehdokkaan rakenne, vtable, lukufunktio ja koko funktion koodi tarkastetaan ennen koeluettua solua; sivun oikeellisuus pitää edelleen verrata oikeaan MC-näkymään.

## Lukemisen ja tallennuksen rajat

Normaali hyväksytty Position History -luku käy kaikki kapasiteetin rivipaikat läpi pienissä MC:n käyttöliittymäerissä. Se ei pysähdy kolmen tyhjän rivin jälkeen eikä 5000 tietoriviin, kuten vanha rajattu lukupolku. Kapasiteetin yläraja on 100000 ja sivun aikabudjetti 120 sekuntia. Snapshotiin tulevalle historialle on 2 MiB:n pakoprosessoidun tuloksen raja; ylittyvä tai kesken jäävä luku hylätään eikä sitä kerätä osittaisena kuukausitietona. Ohjatussa testissä säilyy 3 MiB:n sivuraja. Neljän sivun profiilin tallennus voi uusintalukujen vuoksi kestää pidempään; käyttöliittymän odotusraja on 560 sekuntia ja odotuksen voi peruuttaa.

Tilitilannekuvat alkavat ensimmäisestä onnistuneesta Accounts-luvusta. Nykyisestä Accounts-taulukosta ei voi palauttaa aiempien kuukausien saldoja. Kuukauden ensimmäinen havainto ei välttämättä ole kuukauden avaussaldo. Viimeisin tilannekuva tallentuu arvojen tai paikallisen päivän muuttuessa. Saldojen muutosta ei esitetä kaupankäyntivoittona.

Tietokanta on Watchdogin vieressä TradingData/TradingPerformance.db. Vanha monthly-taulu säilyy ja monthly_latest lisätään sen rinnalle. Aiemmin kerättyjen kuukausien viimeisin käytettävissä oleva havainto voi aluksi olla sama kuin ensimmäinen. Raakahistoria säilytetään ja saman tilannekuvan täsmälleen samat rivit eivät monistu; samassa snapshotissa esiintyvät identtiset rivit erotetaan esiintymänumerolla. MC:n myöhemmin korjaamien erilaisten rivien kohdistamista samaan kauppaan ei ole varmennettu, joten raportti pysyy alustavana.

Summat lasketaan kokonaislukuisina sadasosina. Summalla pitää olla yksiselitteinen valuuttatieto. Esimerkiksi EUR 1234,56 ja USD 1,234.56 käyvät; pelkkää $-merkkiä tai epäselvää 1,234-muotoa ei arvata. Ohitetut summat näkyvät rivimääränä ja kokonaisuudet merkitään osittaisiksi. Päivämääräjärjestystä ei arvata kuukausitietojen keruussa: jos automaattinen tunnistus ei onnistu, määritä INI-tiedostoon [Tracker] date_order=DMY (tai MDY/YMD todellisen MC-muodon mukaan) ja lataa asetukset uudelleen.

Puuttuva historia, todella tyhjä taulukko, puuttuvat kuukausitilannekuvat ja todellinen laskettu nolla erotellaan näkyvissä viesteissä. Päiväsuodatus koskee P/L-historiaa; tilannekuvat valitaan kuukausien mukaan ja niiden todelliset aikaleimat näytetään.

## Testaus

Lähdepaketin tarkistukset, neljän sivun Bridge- ja käyttöliittymätestit, kuukausikeruun/raportin komponenttitesti, valuutta- ja päivämäärätestit sekä oikealla SQLitellä ajetut SQL-migraatio-, päivitys-, peruutus- ja kaksoiskappaletestit läpäisivät. Komponenttitesteissä Windows- ja MC-kutsut on korvattu testitoteutuksilla. Myös ASan/UBSan-tarkistukset läpäisivät (vuototunnistus poistettu käytöstä).

Paketti sisältää lähdekoodin, ei Windows-binäärejä. MSVC-käännöstä ja oikean MC:n Position History -funktion toimintaa ei ole testattu tässä ympäristössä. Neljännen sivun käytännön testaus Windowsissa on siksi edelleen tarpeen. Testiotsakkeita Win32ValidationMocks ei saa lisätä tuotteen Windows-include-polkuun.

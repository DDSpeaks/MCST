# MCST-Watchdog 1.22.31 — kuukausikaavio ja porautuminen

## Käyttöönotto

1. Käännä MCST.sln Visual Studio 2022:ssa: Release / x64.
2. Sulje Watchdog ja päivitä sen EXE samaan kansioon kuin aiemmin. Säilytä TradingData-kansio ja INI-tiedostot.
3. Nykyinen Bridge V195 ja versiossa 1.22.30 tallennettu neljän sivun profiili kelpaavat sellaisinaan. Tätä kaaviopäivitystä varten ei tarvitse opettaa MC:tä uudelleen tai vaihtaa käynnissä olevan MC:n DLL:ää.
4. Avaa Watchdogista Trading Performance. Kaavio latautuu samasta paikallisesta tietokannasta kuin aiempi kuukausiraportti.

Jos Bridge on vanhempi kuin V195 tai Position Historya ei ole vielä hyväksytty, tee version 1.22.30 mukainen neljän sivun testi. Test Tracker löytyy pääikkunan AutoTrading-rivin oikean reunan ...-valikosta.

## Tilikohtainen pylväskaavio

- Yläosan From / To rajaa historiatiedot päivämäärillä (YYYY-MM-DD). Account ja Broker/profile voivat olla tyhjiä, jolloin kaikkien vastaavien tilien sarjat ovat valittavissa.
- Paina Refresh / Calculate suodatinten muuttamisen jälkeen.
- Valitse Chart series -luettelosta broker/profiili, tili ja valuutta. Yhdessä kaaviossa näytetään vain yksi tällainen sarja. Eri valuuttoja tai samannumeroisia eri brokerien tilejä ei yhdistetä.
- Pylväs näyttää kyseisen kuukauden tietokantaan kerättyjen, valitun aikavälin ja valuutan Position History -rivien raportoidun P/L:n.
- Voitto on vihreä, tappio punainen ja todellinen laskettu nolla sininen. Harmaa merkintä tarkoittaa puuttuvaa/tulkitsematonta tietoa, ei nollatulosta. * merkitsee kuukauden tulkitsemattomia summia; ! merkitsee summan ylivuotoa, jolloin summaa ei piirretä tuloksena.
- Kaavio näyttää enintään 12 kuukautta kerrallaan. Aluksi näkyvät valitun aikavälin viimeiset 12 kuukautta. Previous 12 ja Next 12 selaavat kuukausia. Y-akselin asteikko säilyy samalle sarjalle koko valitun aikavälin perusteella, joten sivujen pylväitä voi vertailla keskenään.
- Kaaviolle voi valita enintään 240 kuukautta. Pidemmästä aikavälistä näytetään ohje rajata kaaviota; tekstiraportti säilyy saatavilla eikä kaaviotietoja katkaista hiljaisesti.

Jos valittu aikaväli kattaa vain osan kuukaudesta, myös pylvään summa kattaa vain tämän osan. Päivämäärärajaus näkyy suodattimissa ja porautumisnäkymässä. Tietokantaan tallentamattomia menneitä kauppoja ei keksitä eikä puuttuvia kuukausia tulkita nolliksi.

## Kuukauden tapahtumiin porautuminen

Napsauta kuukauden pylvästä tai sen saraketta. Myös nollan ja puuttuvien tietojen kuukausisarakkeet ovat napsautettavissa.

Alapuolelle avautuu kyseisen brokerin/profiilin ja tilin kuukauden tapahtumalista:

- MC:n aikaleima, symboli, suunta, määrä, hinta ja alkuperäinen raportoitu P/L.
- INCLUDED-rivit ovat valitun valuutan tulkittuja summia, jotka muodostavat pylvään.
- Muun valuutan rivit näkyvät taustatietona mutta niitä ei lasketa pylvääseen.
- Tulkitsemattomat summat näkyvät EXCLUDED-merkinnällä.
- Otsikko kertoo pylvään summan, mukaan laskettujen ja ohitettujen rivien määrät sekä käytetyn päivämäärärajauksen. Puuttuva kuukausi kertoo, ettei tallennettuja tapahtumia löytynyt.

Valittu pylväs saa reunuksen. Full report palauttaa aiemman kaikkien suodattimiin sopivien tietojen tekstiraportin, mukaan lukien ensimmäiset/viimeisimmät saldo- ja equity-tilannekuvat. Chart series vaihtaa kaavion sarjaa; Account/Broker/profile-suodattimet rajaavat koko raporttia.

Save current view... tallentaa juuri alapuolella näkyvän näkymän UTF-8-tekstitiedostoksi. Porautumisnäkymässä tiedoston oletusnimeen tulee kuukausi ja sisältö on kuukauden tapahtumalista. Full report -näkymässä tallennetaan koko raportti. Vienti ei enää laske täyttä raporttia uudelleen ja hukkaa porautumisvalintaa.

Jos muokkaat suodattimia laskematta uudelleen, ohjelma ilmoittaa siitä. Näkyvä kaavio ja sen napsautuksesta avautuvat tiedot pysyvät samassa aiemmassa tilannekuvassa, kunnes Refresh / Calculate painetaan. Näin vanhan pylvään tapahtumat eivät sekoitu uusiin keskeneräisiin suodattimiin.

## Säilyvät rajaukset

Kaavio käyttää raportoitua Position History -P/L:ää, ei saldojen muutosta eikä varmennettua nettotuottoa. Valuutan on oltava yksiselitteinen; FX-muunnoksia ei tehdä. Kulujen ja tapahtumarivien taloudellisen merkityksen täydellinen varmennus ei kuulu tähän muutokseen. Mukana ovat vain MC:n tarjoamat ja Watchdogin keräämät rivit. Tarkista MC:n oma historian aikarajaus; koko kuukauden tietojen kattavuutta ei väitetä varmennetuksi.

Nykyinen tietokanta ja keruulogiikka säilyvät. Kaavion tietokantakysely sitoo päivämäärä-, tili- ja profiilirajaukset parametreina ja lukee vain valitun aikavälin/suodattimien tietoja. Kaavio on Win32/GDI-toteutus sovelluksen sisällä; selain- tai verkkopalvelua ei tarvita.

## Testaus

307 lähdepaketin tarkistusta sekä kaaviomallin, laskennan, geometrioiden, napsautusten, porautumisen ja kuukausinäkymän komponenttitestit läpäisivät. Testit kattavat valuuttojen/tilien erottelun, täsmälliset sadasosat, nollan ja puuttuvan tiedon eron, tappiot, osittaisen kuukauden, puuttuvat kuukaudet, osittaiset summat, ylivuodot, sivutuksen, koon muuttamisen, suodattimien keskeneräiset muutokset sekä juuri porautumisnäkymän tiedostoviennin. SQL-rajaukset testattiin myös oikealla SQLitellä. Kaaviomalli ja laajennettu kuukausikomponenttitesti läpäisivät ASan/UBSan-tarkistukset (vuototunnistus poistettu käytöstä).

Paketti sisältää lähdekoodin, ei Windows-binäärejä. Windows/MSVC-käännöstä, varsinaista GDI-piirtoa tai käyttöliittymän todellista ulkoasua Windowsissa ei ole testattu tässä ympäristössä. Komponenttitestin Windows/GDI-kutsut ovat testikorvikkeita; niitä ei saa lisätä tuotteen Windows-include-polkuun.

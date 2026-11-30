# MCST-Watchdog 1.22.28 / Tracker Bridge V193

Korjaus havaintoon: Accounts-taulukon kaksi kapasiteettikenttää näyttävät 10000, mutta aiempi ohjattu testi salli vain 4096.

## Muutokset

- Ohjattu testi hyväksyy enintään 100000 rivipaikan kapasiteetin, joka vastaa nykyisen tavallisen lukijan ylärajaa. Kapasiteettia ei tulkita tilien, positioiden tai lokirivien määräksi.
- Esitarkistus näyttää kaikkien kolmen sivun kapasiteetit ennen ensimmäistä yksityisen lukufunktion kutsua.
- Kokonainen taulukko luetaan enintään 128 rivipaikan erissä MC:n käyttöliittymäsäikeessä. Luku palauttaa ohjauksen erän jälkeen, myös noin 50 ms:n kuluttua rivin valmistuttua. Yksittäistä käynnissä olevaa funktiokutsua ei voida keskeyttää.
- Tyhjät välit eivät katkaise ohjattua kokonaislukua. Jokainen kapasiteetin rivipaikka tarkistetaan. Tuloksiin ja vahvistettavaksi tulevat vain ei-tyhjät rivit.
- Yhden erän tarkistettu aikabudjetti on 2 sekuntia, yhden kokonaisen sivun 120 sekuntia. Taustalla odottavan käyttöliittymän määräajat ovat 150 sekuntia ja tallennuksen kolmen uusintaluvun osalta 420 sekuntia. Odotus näyttää kuluneen ajan ja sen voi peruuttaa.
- Tulosten raja on 3 MiB pakoprosessoitua tekstiä rivierottimineen, alle nykyisen 4 MiB siirtorajan. Raja koskee erien yhteistulosta. Näyttö- ja Copy results -historian tilaa on kasvatettu. Turhia tutkimustiedostoja ei luoda.
- Solu → rivi → koko taulukko → käyttäjän vertailu → kolmen sivun uusintaluku → profiilin tallennus säilyy. Kesken jäänyttä, liian suurta tai muuttuneen kapasiteetin lukua ei hyväksytä.
- Tarkat muistiosoitteet, DLL-sormenjälki, lukufunktion 356 tavun tunnistus ja muut ominaisuudet säilyvät. Aiemmat hyväksytyt profiilit toimivat edelleen; vähimmäisversio pysyy V191:nä.

## Käyttö

1. Käännä MCST.sln Visual Studio 2022:ssa: Release / x64.
2. Sulje Watchdog ja MC-instanssit. Päivitä sekä Watchdog EXE että Tracker Bridge DLL. Säilytä omat INI-asetukset. Käynnistä MC-instanssit ja Watchdog uudelleen.
3. Varmista versioksi 1.22.28 ja Bridge V193. Avaa Trackerin sisältävässä MC-instanssissa Order and Position Tracker.
4. Avaa Test Tracker ja valitse oikea MC PID. Suorita Start / Preflight.
5. Lue kultakin sivulta yksi solu, yksi rivi ja koko taulukko. Vertaile kaikki palautetut ei-tyhjät rivit MC:hen. Jos kapasiteetti on 10000 ja tilejä kaksi, vahvistettava rivimäärä on kaksi, ei 10000. Kirjoita myös pyydetty ensimmäinen ei-tyhjä soluarvo, merkitse vertailu tehdyksi ja vahvista sivu.
6. Kun kaikki kolme sivua on vahvistettu, tallenna profiili. Ohjelma lukee kaikki kolme kokonaisuutta uudelleen ennen tallennusta.
7. Jos mikä tahansa vaihe epäonnistuu, paina Copy results ja liitä tulos keskusteluun. Tulos on leikepöydällä, erillistä tiedostoa ei tarvitse etsiä.

## Testauksen tila

Lähdepaketin tarkistukset, siirrettävät käytäntötestit ja Win32/MC-kutsut korvaava komponenttitesti läpäisivät. Komponenttitesti käy läpi koko tallennusketjun kolmella 10000 rivipaikan taulukolla, joissa tiedot ovat alussa ja viimeisellä rivipaikalla. Lisäksi testataan eriin jakaminen, kokorajan ylittyminen, kokonaisaikaraja ja yhteyden katkeaminen kesken luvun.

Paketti sisältää lähdekoodin, ei Windows-binäärejä. MSVC-käännöstä ja todellisia MultiChartsin sisäisiä funktiokutsuja ei ole testattu tässä ympäristössä. 10000-rivin esitarkistuksen esto on korjattu; varsinaisen Tracker-lukijan toiminta uudella MC-versiolla vahvistuu Windows-testissä.

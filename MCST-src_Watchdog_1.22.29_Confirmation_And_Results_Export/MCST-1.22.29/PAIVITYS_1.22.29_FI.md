# MCST-Watchdog 1.22.29 / Tracker Bridge V194

Tämä versio korjaa ohjatun Tracker-testin vahvistuksen, profiilin tallennuksen ohjauksen ja tulosten viennin. Varsinaisen lukijan osoitteita tai hyväksyntävaatimuksia ei muuteta. Version 1.22.28 toimiva 10000 rivipaikan luku ja muut ominaisuudet säilyvät.

## Mikä muuttui

- Jokaisen sivun rivimäärä ja vertailuruutu säilyvät sivua vaihdettaessa. Myöskään hylätty Confirm ei tyhjennä niitä.
- Vertailusolun teksti otetaan suoraan saman session kokonaisluvusta. Sitä ei enää kirjoiteta käsin. Kenttä on vain luku -muodossa; ohjausmerkit näytetään pakomuodossa, mutta Bridge saa alkuperäisen tekstin. Käyttäjän pitää edelleen verrata kaikki palautetut rivit ja sarakkeet MC:hen sekä vahvistaa todellinen rivimäärä.
- Näytössä näkyy kokonaisluvussa palautettujen ei-tyhjien rivien määrä. Taulukon CAPACITY ei ole vahvistettava rivimäärä.
- Sivujen tilat näkyvät sanoina, esimerkiksi read full table, compare and confirm ja CONFIRMED. Tallennuspainikkeen vieressä luetellaan täsmällisesti puuttuvat sivut ja vaiheet.
- Confirm näyttää selvästi onnistumisen tai hylkäyssyyn. Virheellinen rivimäärä kertoo odotetun ja annetun määrän. Vertailusolun ristiriita kerrotaan erikseen. Onnistunut vahvistus nimeää sivun.
- Tyhjä Open Positions vahvistetaan rivimäärällä 0 ja vertailuruudulla. Vähintään yhdellä kolmesta sivusta pitää edelleen olla tietoja; kokonaan tyhjä sessio ei voi hyväksyä profiilia.
- Testin aloittaminen uudelleen pyytää vahvistuksen, jos nykyinen sessio on avoinna, jotta jo tehty työ ei katoa vahingossa.
- Copy results yrittää varattua leikepöytää uudelleen ilman käyttöliittymän pysäyttämistä. Onnistuminen ja virhe ilmoitetaan erikseen. Muistin varaus- ja SetClipboardData-virheet eivät jää hiljaisiksi.
- Uusi Save results... tallentaa käyttäjän valitsemaan tiedostoon UTF-8-tekstiraportin. Raporttiin tulevat sivujen tilat, rivimäärät, viimeiset sivutulokset ja tapahtumahistoria. Tiedoston luonnin, kirjoituksen ja tyhjennyksen virheet ilmoitetaan. Keskeneräistä kirjoitusta ei ilmoiteta onnistuneeksi.
- Tulosten vienti toimii myös profiilin tallennuksen jälkeen. Raportin otsikko ja sivutilat ovat saatavilla, vaikka testihistoria olisi tyhjä. Historialle on muistiraja; vanhojen tapahtumien mahdollinen poistuminen kerrotaan raportissa ja sivukohtaiset tulokset säilyvät erikseen.

## Asennus

1. Käännä MCST.sln Visual Studio 2022:ssa: Release / x64.
2. Sulje Watchdog ja MC-instanssit ennen käytössä olevan Bridge DLL:n vaihtoa. Päivitä sekä EXE että DLL. Säilytä omat INI-asetukset ja aiemmat yhteensopivuusprofiilit.
3. Käynnistä MC ja Watchdog uudelleen. Varmista versio 1.22.29 ja Bridge V194.

## Vahvistus ja profiilin tallennus

1. Avaa Test Tracker, valitse Trackerin sisältävä MC-instanssi ja aloita Start / restart preflight. Älä aloita sessiota uudelleen sivujen välillä.
2. Valitse Accounts. Lue yksi solu, yksi rivi ja koko taulukko peräkkäin. Vertaa KAIKKI palautetut tiedot MC:hen.
3. Kirjoita MC:ssä havaittu ei-tyhjien tietorivien määrä. Esimerkiksi kahden rivin taulukossa syötetään 2, vaikka CAPACITY olisi 10000. Mahdolliset palautetut otsikko- ja yhteenvetorivit lasketaan mukaan, jos ne todella näkyvät tuloksessa.
4. Tarkista automaattisesti näytetty vertailusolu MC:stä. Rastita vertailuvahvistus ja paina Confirm this page. Odota, että sivun tilaksi tulee CONFIRMED.
5. Tee sama Open Positions- ja Recent Logs -sivuille. Todella tyhjälle sivulle kirjoitetaan 0, vertailusolu jää tyhjäksi ja vertailuruutu rastitetaan.
6. Kun kaikki kolme sivua ovat CONFIRMED ja vähintään yksi sisältää tietoja, Recheck and save profile aktivoituu. Painike on Confirmin oikealla puolella. Sen vieressä näkyy aina tallennuksen valmius tai estävä syy.
7. Paina Recheck and save profile. Ohjelma lukee sivut uudelleen ja tallentaa profiilin vasta hyväksyttyjen uusintatarkistusten jälkeen. Onnistumisesta tulee PROFILE SAVED -tila ja tallennuspolku.
8. Sulje testi-ikkuna ja tarkista normaali seuranta. Käynnistä Watchdog myöhemmin uudelleen varmistaaksesi profiilin uudelleenkäytön.

Copy results ja Save results... ovat alemmalla painikerivillä. Jos kopiointi ei onnistu, käytä Save results... ja liitä tiedosto keskusteluun. Tiedostoja ei synny automaattisesti.

## Testauksen rajat

Lähdetarkistukset, siirrettävät käytäntötestit, Bridge-komponenttitesti sekä varsinaisen käyttöliittymäkoodin testi korvatuilla Win32-kutsuilla läpäisivät. Mukana ovat kolmen sivun vahvistus, tyhjä Positions, virheellisen vahvistuksen korjaus, sivun vaihto, tallennuspainikkeen aktivointi, Confirm- ja Save-tapahtumien lähettämät pyynnöt, leikepöydän varattuna olo ja virheet sekä tiedoston kirjoituksen virhetilat. Molemmat komponenttiharnessit läpäisivät myös AddressSanitizer/UndefinedBehaviorSanitizer-tarkistukset (vuototunnistus poistettu käytöstä).

Windows/MSVC-käännöstä ja oikeita Windows-leikepöytä- tai tiedostovalintaikkunakutsuja ei ole suoritettu tässä ympäristössä. Paketti sisältää lähdekoodin, ei Windows-binäärejä. Mukana olevat Win32ValidationMocks-otsakkeet ovat vain Linux-komponenttitestiä varten; niitä ei saa lisätä tuotteen Windows-include-polkuun.

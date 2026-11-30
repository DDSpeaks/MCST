# MCST-Watchdog 1.22.27 / Bridge V192

Tämä versio täsmentää ohjatun Tracker-testin virheilmoitukset. Se ei vielä korjaa uuden MC-version Tracker-lukua eikä muuta tunnistusosoitteita, rivirajaa tai hyväksymisehtoja.

Aiempi yleinen Accounts-virhe korvataan ensimmäisen epäonnistuvan tarkistuksen nimellä (ANCHOR_FAILURE stage=...). Tuloksissa näkyvät PID, sivu, tutkitut muistiosoitteet, luetut ja odotetut arvot sekä rivimäärät desimaali- ja heksamuodossa. Näin 4096 rivin raja mainitaan rajanylityksenä vain silloin, kun luettu kapasiteetti todella ylittää sen.

1. Käännä MCST.sln: Release / x64 Visual Studio 2022:ssa.
2. Päivitä sekä Watchdog EXE että Tracker Bridge DLL. Sulje MultiCharts-instanssit ennen käytössä olevan DLL:n vaihtoa ja käynnistä ne uudelleen. Varmista raportista Watchdog 1.22.27 ja Bridge V192.
3. Avaa Test Tracker, valitse Trackerin sisältävä MC-instanssi ja käynnistä esitarkistus (Start / Preflight).
4. Jos testi pysähtyy, paina Copy results ja liitä tulos keskusteluun. Painike kopioi leikepöydälle; erillistä tallennettua tiedostoa ei tarvita.

AutoTrading-lukija, prosessiluokittelu, Learn MC version -painikkeen ehdot ja profiilien tallennussäännöt säilyvät 1.22.26:n mukaisina. Aiemmin hyväksytyn ohjatun profiilin vähimmäisversio säilyy Bridge V191:nä.

Paketti sisältää lähdekoodin, ei valmiita Windows-binäärejä. Linuxissa tehdyt lähde-, käytäntö- ja komponenttitestit eivät korvaa Windows-käännöstä ja todellisessa MultiChartsissa tehtävää testiä.

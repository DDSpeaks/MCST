# MCST-Watchdog 1.22.1 — päivitysohje

Tämä on lähdekoodipaketti Visual Studio 2022:lle. Valitse Release ja x64,
käännä ratkaisu ja suorita bin\Release\MCST-LogicTests.exe. Windows-käännöstä
ja uuden MC17-version toimivuutta ei ole voitu varmistaa tässä ympäristössä.

Säilytä nykyiset MCST-Watchdog.ini- ja MCST-Compatibility.ini-tiedostot.
Päivitä sekä Watchdog että Tracker Bridge V183. Bridge-DLL:n vaihtaminen
edellyttää kaikkien sitä käyttävien MultiCharts-instanssien uudelleenkäynnistystä.
Älä vaihda omia asetuksiasi esimerkkitiedostoihin.

AutoTrading-rivin kolmen pisteen valikossa on nyt Learn updated MultiCharts.
Se opettaa uuden kentän samasta testichartista tehdyillä vaihdoilla:
ON aluksi, sitten OFF, ON, OFF, ON. Käytä tähän sopivaa toimettomana olevaa
testicharttia: AutoTradingin vaihtamisella voi olla vaikutusta strategiaan.
Ohjelma ei tee vaihtoja puolestasi. Hyväksytty yksiselitteinen tulos
kirjoitetaan yhteensopivuustiedostoon ja otetaan käyttöön ilman koodimuutosta.

Trackerin automaattinen tunnistus tarvitsee aiemmin varmistetun lukumetodin
vertailutiedon tai varmistetun nykyisen version profiilin. Uusi Bridge kerää
vertailutiedon tuetusta MC-versiosta. Jos MC on jo päivitetty eikä tietoa ole,
Tracker voi edelleen ilmoittaa yhteensopivuusongelmasta. Siinä tapauksessa
Developer-version Tracker Capture tarvitaan uuden profiilin selvittämiseen.
Ohjelma ei arvaa tuntemattoman metodin toimintaa. Täysin muuttunutta
MultiChartsin sisäistä rakennetta ei voida luvata tuettavaksi automaattisesti.

Tavalliset diagnostiikkatapahtumat säilyvät rajatusti muistissa. Activity- ja
Email-historioissa on enintään 1 000 merkintää, lisäksi tekstimäärälle on
kokoraja. Jatkuva Bridge-levyloki ja kahteen paikkaan tehty käynnistyslokitus
on poistettu. Vakaville käynnistysvirheille jää yksi enintään 256 kt:n tiedosto.

Ajastetut raportit lähetetään edelleen asetusten mukaan. Paikallinen ajastettu
raporttikopio on oletuksena pois käytöstä. Sen saa takaisin asetuksella:

[StatusReport]
archive_locally=true

Save Report toimii edelleen erikseen pyydettäessä. Vanhoja lokitiedostoja ei
poisteta automaattisesti. Tarkempi tekninen ohje: Docs\UPGRADE_1.22.1.md.


Kopioi paketin MCST-1.22.1-kansion SISÄLTÖ nykyiseen lähdekoodin juurikansioon,
jossa MCST.sln jo sijaitsee. Älä jätä koko purettua projektia toisen projektin
sisälle: muuten Git näyttää samat tiedostot kahteen kertaan. Kun olet varmistanut,
että juuren tiedostot on päivitetty, siirrä ylimääräinen purettu projektikopio
pois Git-työkansiosta. Tee sitten Build > Rebuild Solution (Release / x64).

Versio 1.22.1 korjaa kuvassa näkyneet kaksi käännösvirhettä ja kolme varoitusta.
Tracker Bridge on nyt V183. Windows-käännös on edelleen varmistettava koneellasi.

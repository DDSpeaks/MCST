# MCST-Watchdog 1.22.4 — päivitysohje

Tämä versio korjaa 1.22.3:n kolme MSB3107-projektiviittausvirhettä.
Päivitä projektitiedostot, avaa MCST.sln ja suorita Rebuild Solution (Release/x64).
Jos Visual Studio kysyy projektien uudelleenlatauksesta, hyväksy se.
Kopioi MCST-1.22.4-kansion SISÄLTÖ nykyiseen MCST.sln:n sisältävään juureen.
Älä jätä purettua projektikopiota alikansioksi nykyisen lähdepuun sisälle.

Opetuksen objektitietojen muistiraja on nyt 256 MiB tilannekuvaa kohti
(aiemmin 8 MiB). Ehdokasraja on 65 536 (aiemmin 4 096). Rajat koskevat kaikkia
MC-instansseja yhteensä. Normaali viiden kuvan opetus voi säilyttää enintään
1,25 GiB raakadataa; yhdeksän kuvan enimmäismäärä 2,25 GiB. Muut tietorakenteet
ja väliaikaiset kopiot tarvitsevat lisäksi muistia. Muistia varataan löydösten mukaan.
Virheilmoitus kertoo nyt täyttyneen rajan ja löydösten määrät. Hyväksymisehdot ja
1.22.2:n Learn MC version… -painike säilyvät ennallaan.

Tämä on lähdekoodipaketti Visual Studio 2022:lle. Valitse Release ja x64,
käännä ratkaisu ja suorita bin\Release\MCST-LogicTests.exe. Windows-käännöstä
ja uuden MC17-version toimivuutta ei ole voitu varmistaa tässä ympäristössä.

Säilytä nykyiset MCST-Watchdog.ini- ja MCST-Compatibility.ini-tiedostot.
Päivitä sekä Watchdog että Tracker Bridge V183. Bridge-DLL:n vaihtaminen
edellyttää kaikkien sitä käyttävien MultiCharts-instanssien uudelleenkäynnistystä.
Älä vaihda omia asetuksiasi esimerkkitiedostoihin.

Uusi Learn MC version… -painike on yläreunan yhteensopivuuspalkin vasemmassa
reunassa. Se näkyy, kun yhteensopivuus on Update required TAI AutoTrading-valvonta
on käytössä ja sen tila on UNKNOWN. Developer-tilaa ei tarvita. Painike poistuu,
kun kumpikaan ehto ei enää täyty. Pelkkä valvonnan poiskytkeminen ei tuo sitä esiin.

Myös AutoTrading-rivin kolmen pisteen valikon Learn updated MultiCharts säilyy.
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
poisteta automaattisesti. Tarkempi tekninen ohje: Docs\UPGRADE_1.22.4.md.


Kopioi paketin MCST-1.22.4-kansion SISÄLTÖ nykyiseen lähdekoodin juurikansioon,
jossa MCST.sln jo sijaitsee. Älä jätä koko purettua projektia toisen projektin
sisälle: muuten Git näyttää samat tiedostot kahteen kertaan. Kun olet varmistanut,
että juuren tiedostot on päivitetty, siirrä ylimääräinen purettu projektikopio
pois Git-työkansiosta. Tee sitten Build > Rebuild Solution (Release / x64).

Versio 1.22.4 korjaa kuvassa näkyneet kaksi käännösvirhettä ja kolme varoitusta.
Tracker Bridge on nyt V183. Windows-käännös on edelleen varmistettava koneellasi.

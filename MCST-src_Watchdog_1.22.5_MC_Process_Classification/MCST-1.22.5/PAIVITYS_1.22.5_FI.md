# MCST-Watchdog 1.22.5 — päivitys

Kopioi MCST-1.22.5-kansion sisältö nykyiseen MCST.sln:n sisältävään juureen.
Avaa ratkaisu uudelleen ja suorita Release/x64 → Rebuild Solution.
Sulje Watchdog, päivitä C:\MCExtras\MCST-Watchdog.exe ja käynnistä uudelleen.
Varmista ikkunasta versio 1.22.5. Säilytä omat INI-tiedostot.

Kun neljällä MC-prosessilla on tunnistettu pääikkuna ja yhdellä ei ole, näkymässä
lukee "4 instances + 1 other MC process". Kaikkia viittä seurataan edelleen.
MultiCharts Health -rivin tarkemmissa tiedoissa PID:t on eroteltu ryhmittäin.
Jos teksti ei mahdu riville, avaa rivin tarkemmat tiedot.
Raporteissa on myös PID-kohtainen MAIN WINDOW CLASSIFICATION -osio.

Pääikkunattoman prosessin tilana on "No main window; UI response not tested".
Se ei kasvata vastaamattomien ikkunoiden määrää. Kolme peräkkäistä pääikkunan
puuttumista säilyttää aiemman WARNING-varoituksen; kolme oikeasti vastaamatonta
pääikkunahavaintoa säilyttää CRITICAL-tilan. Prosesseja ei lopeteta tai piiloteta.

AutoTradingin toimiva strategialaskenta ja opetus, 256 MiB/tilannekuva,
65 536 ehdokkaan raja sekä Tracker Bridge V183 säilyvät ennallaan.
Windows-käännöstä ja käyttöliittymää ei ole voitu testata tässä ympäristössä.

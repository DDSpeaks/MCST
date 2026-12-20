# MCST-Watchdog 1.22.6 — päivitys

Kopioi MCST-1.22.6-kansion sisältö nykyiseen MCST.sln:n sisältävään juureen.
Avaa ratkaisu uudelleen ja suorita Release/x64 → Rebuild Solution.
Sulje Watchdog, korvaa C:\MCExtras\MCST-Watchdog.exe ja käynnistä uudelleen.
Varmista ikkunasta versio 1.22.6. Säilytä omat INI-tiedostot.

Pääikkunaton ylimääräinen MC-prosessi on nyt pelkkä tiedoksi annettava havainto.
Se ei aiheuta WARNING-tilaa eikä siitä johtuvaa hälytyssähköpostia. Kaikki PID:t
säilyvät seurannassa ja raporteissa. Todelliset jono-, CPU-, resurssi- ja
muistiongelmat sekä prosessin katoaminen valvotaan edelleen. Oikeasti
vastaamaton pääikkuna muuttuu edelleen CRITICAL-tilaan kolmen havainnon jälkeen.

Learn MC version… näkyy vain, kun valmis yhteensopivuustarkistus palauttaa
Update required. Se pysyy piilossa käynnistyksen odotustilassa sekä tiloissa
Verified, Auto-adapted ja Limited. Pelkkä AutoTrading UNKNOWN ei tuo sitä esiin.

AutoTrading-laskenta, opitut profiilit, opetus ja muistirajat säilyvät ennallaan.
Windows-käännöstä ja käyttöliittymää ei ole testattu tässä ympäristössä.

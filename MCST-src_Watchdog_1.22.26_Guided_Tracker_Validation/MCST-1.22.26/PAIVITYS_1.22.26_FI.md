# MCST-Watchdog 1.22.26 — ohjattu Tracker-testaus

Tämä versio on tehty nykyiseen testiympäristöösi. Erillistä virtuaalikonetta,
verkon sulkemista, Pythonia tai ympäristömuuttujan asettamista ei tarvita.
Testi ei tee toimeksiantoja eikä muuta AutoTrading-tiloja.

## Asennus

1. Kopioi MCST-1.22.26-kansion SISÄLTÖ nykyiseen MCST.sln:n sisältävään juureen.
2. Visual Studio 2022: Release / x64 → Rebuild Solution. Aja MCST-LogicTests.exe.
3. Sulje Watchdog. Päivitä sekä MCST-Watchdog.exe että MCST-TrackerBridge.dll
   kansioon C:\MCExtras. DLL:n vaihtaminen edellyttää sitä käyttävien MC-
   instanssien sulkemista/uudelleenkäynnistystä. Säilytä omat INI-tiedostot.
4. Varmista versiot: Watchdog 1.22.26, Tracker Bridge V191. Kaikkien samaa
   yhteensopivuustiedostoa käyttävien MC-instanssien pitää käyttää V191:tä.

## Testi

- Avaa MC:n Order and Position Tracker ja paina Test Tracker. Toiminto löytyy myös
  AutoTrading-rivin kolmen pisteen valikosta, vaikka yhteensopivuus olisi jo kunnossa.
- Tarkista MC-prosessin PID ja paina Start / restart preflight. Esitarkistus ei vielä
  kutsu testattavaa lukufunktiota. PID 0 valitsee ensimmäisen tavoitetun Bridgen.
- Valitse Accounts. Lue ensin yksi solu, sitten yksi rivi ja lopuksi koko taulukko.
  Tee sama Open Positions- ja Recent Logs -sivuilla.
- Vertaa kunkin koko taulukon tulosta MC:n näyttöön. ROWS on palautettujen ei-tyhjien
  rivien määrä (mukaan lukien mahdolliset palautuneet otsikko-/yhteenvetorivit).
  SAMPLE on ensimmäinen ei-tyhjä soluteksti. Syötä vastaava määrä ja teksti MC:n
  näkymästä itse, rastita kaikkien palautettujen rivien/sarakkeiden vertailu ja
  paina Confirm this page. Tyhjässä taulukossa määrä on 0 ja soluteksti tyhjä.
- Kun kaikki kolme sivua on vahvistettu, paina Recheck and save profile.
  Ohjelma tekee vielä uusintaluvut ja tallentaa profiilin vasta hyväksytyn tuloksen
  jälkeen. Ainakin yhdessä taulukossa täytyy olla sisältöä.
- Sulje testi-ikkuna. Watchdog päivittää tilan. Käynnistä se myöhemmin uudelleen ja
  varmista, että profiili löytyy edelleen ja taulukoiden tiedot ovat oikein.

Testi on rajattu nyt tutkittuun DLL-versioon: 0x6B0349D7 / 3354624 tavua.
Muille koonneille se ilmoittaa puuttuvasta tuesta eikä arvaa kutsuttavaa funktiota.
Täydellinen lukukoe kattaa enintään 4096 rivipaikkaa taulukkoa kohti. Kesken jäänyttä,
katkennutta tai virheellistä tulosta ei hyväksytä profiilin pohjaksi.

Tulokset pysyvät muistissa. Copy results kopioi ne vain erillisestä painalluksesta;
uusia tutkimustiedostopaketteja ei luoda automaattisesti. Vertailu näyttöön on tässä
versiossa käyttäjän tekemä ja vahvistama — sitä ei esitetä automaattisena vertailuna.

Windows-käännös ja oikean MC:n käytännön testi on vielä tehtävä. Uusi yksityisen
funktion kutsu voi epäonnistua tai kaataa MC:n testiprosessin poikkeussuojauksesta
huolimatta. Keskeytys pysäyttää odotuksen ja uusia kutsuja, mutta jo alkanutta
funktiokutsua tai valmiiksi tehtyä profiilitallennusta ei voida peruuttaa väkisin.

AutoTrading-laskenta, opitut AutoTrading-profiilit ja aiemmat muistirajat säilyvät.
Tarkempi englanninkielinen ohje: Docs/UPGRADE_1.22.26.md.

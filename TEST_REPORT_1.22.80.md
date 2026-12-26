# MCST-Watchdog 1.22.80 / Bridge V201 – testausraportti
26.12.2026

**Tila: tutkimusversio, ei vahvistettu tuotantoyhteensopivuus.**

Lähtökohtana käyttäjän tallennettu 1.22.79-lähdekoodipaketti, toimitettu
1.22.79b-validointiraportti ja ATOnPTracker.dll. Raportti vahvisti neljän
Tracker-sivun ja gridin RTTI-linkityksen; vanhat rivikentät antoivat nollat.

Toimitetusta DLL:stä löytyi 0xD20 tavun FlexGrid-allokaatio. Vanhoja
+0xD20/+0xD24-kenttiä ei enää lueta passiivisessa tutkimuksessa eikä uuden
tarkan fingerprintin dynaamisessa legacy-reitissä. Uudesta DLL:stä löydettyjen
slot 51:n ja slot 58:n kautta tutkitaan nyt kahta lukumääräehdokasta
passiivisesti: puurakenteen painosummaa ja vektorin elementtimäärää.
Natiivifunktioita ei kutsuta eikä tuotantoprofiilia tallenneta.

## Läpäistyt tarkastukset

- Offline PE-tarkastus: toimitetun DLL:n viisi täsmällistä kooditarkistetta,
  kaksi vtable-slotia, allokaatio, konstruktori ja vapautus. Toistettavissa
  Tools/Verify-30625CountEvidence.py-työkalulla.
- Tutkimusharness: täsmällinen synteettinen koodi hyväksyttiin, muuttunut
  koodi ja väärä fingerprint hylättiin. Vakaa, muuttunut, tyhjä ja syklinen
  puu, väärä parent-linkki sekä väärä vektoriraja testattu.
- Kaikki Tools/Run-PerformanceValidation.py -portable-regressiot läpäisty.
  Sisältää C++17 mockatut Tracker/Win32/COM, SQL/JS ja nykyiset talousraporttien
  regressiot. Lokitiedosto VALIDATION_1.22.80_PORTABLE.log.
- Tools/Validate-Source.py: 399 tarkastusta läpäisty.
- GitHubin workflow, julkaisu-PS1, .gitattributes ja .gitignore säilytetty;
  versiot päivitetty. Ei .git-hakemistoa eikä käyttäjän omia Git remote -tietoja.
  Yhdistä olemassa olevaan Git-työkopioosi säilyttäen sen .git.
- Strategia-, stop-loss-, FX-, ja raportointilogiikkaan ei tehty muutoksia.

## Jäljellä

VS2022 Release x64 -käännöstä tai live-MC-testiä ei ollut mahdollista tehdä täällä.
Käynnistä eristetty MC-testiprosessi, Watchdog 1.22.80 ja Bridge V201.
Avaa Tracker, valitse sen PID Test Trackerissa, paina Start / restart preflight
ja tallenna tutkimusraportti. Odotettu RESEARCH ONLY / ACTIVE=0.
Vertaamme ehdokasmääriä oikeisiin ruudulla näkyviin riveihin ennen lukutavan
hyväksymistä. Uuden Charting.dll:n AutoTrading-oppiminen on yhä erillinen vaihe.
Tarkat ohjeet Docs/MC17.3-Count-Research.md.

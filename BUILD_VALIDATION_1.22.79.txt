# MCST-Watchdog 1.22.79 – testaus ja yhteensopivuustutkimus
26.12.2026 | Bridge V200 / protocol V2

## Lähtötilanne

Käyttäjän toimittama ZIP 1.22.78, molemmat MC DLL:t ja 1.22.78:n validointiraportti tutkittu. Raportin ainoa preflight-hylkäys:
vanha Tracker-resepti edellytti fingerprintiä 0x6B0349D7 / 3354624.
Lähdekoodissa vertailun koko tarkoittaa PE:n SizeOfImage-arvoa, ei DLL-tiedoston kokoa levyllä.

| DLL | PE timestamp | SizeOfImage | Tiedoston koko |
|---|---|---:|---:|
| ATOnPTracker.dll, vanha resepti | 0x6B0349D7 | 3354624 | ei toimitettu |
| ATOnPTracker.dll, MC 17.0.30625.400 | 0x6B2D7A2C | 3371008 | 3356520 |
| Charting.dll, MC 17.0.30625.400 | 0x6B2D686D | 19120128 | 19084136 |

Offline-PE-tutkimus vahvistaa, että CATPTTabView:n primary RTTI-vtable on 0x1EB290 ja sekundäärinen 0x1EB278 (subobject offset 72). Accounts, Open Positions, Logs sekä Positions History -luokkien RTTI-tietueet löytyivät. FlexGridin vtable-ehdokas 0x2126C8, historiallisessa slotissa 60 funktioehdokas 0x13CFD0, täsmällinen unwind-funktion pituus 356 tavua. Vanhan reseptin 356 tavun getteristä 312 tavua on samoilla kohdilla identtistä. 44 tavua muuttunut. Objdump-vertailussa muuttuvat mm. suhteelliset kutsu-/dataosoitteet, objektin jäsenviittaus 0x290 -> 0x2A0 ja välitön arvo 0x3C1 -> 0x3C2. Näin ollen vanhan osoitteen pelkkä siirtäminen tai samankaltaisuuden hyväksyminen ei ole riittävä peruste kutsulle. Vanhaa DLL:ää ei toimitettu, joten koko kutsuketjun vastaavuutta ei ole tutkittu.

Chartingissa CStrategyObject:n primary vtable-ehdokas 0xC1D7E0 sekä ATL CComObject<CStrategyObject>-luokan vastaava 0xAC9020 löytyvät. Ne ovat RTTI-identiteettejä eivätkä osoita AutoTrading-booleanin oikeaa paikkaa. Aiemman 0x13A-kentän uudelleenkäyttöä ei ole hyväksytty. Existing controlled learning remains required.

Täydempi koneellisesti toistettava havaintoraportti: Docs/MC17.3-Offline-Evidence.json. Työkalu Tools/Inspect-CompatibilityImages.py ei lataa DLL:iä tai kirjoita profiilia; se vaatii käyttäjän tiedostot argumentteina.

## Toteutus

- Uusi tuntemattoman version passiivinen tutkimuspolku Test Trackerissa: RESEARCH ONLY, ACTIVE=0. Raportin hyväksytty kuljetus ei tarkoita kaupankäyntidatan hyväksyntää. No guessed calls.
- Kuusi RTTI-tyyppiä, getterin kandidaatin kooditunniste ja koko koodi, mahdollinen live-objektin rakenne/pointer-ehdokkaat neljältä sivulta, historialliset rivimääräoffsetit vain ehdokkaina. Ei uusia UI-thread-natiivikutsuja. Vanhat tarkasti validoidut reseptit ja automaattisen tarkan witness-vertailun ehdot säilyvät.
- Watchdogin ja Bridge:n versionumerot, GitHub-julkaisu, resurssit, workflow-artifact sekä validointiskriptien vanhentuneet numerot yhtenäistetty. Ei muutoksia strategiarobottiin, valuuttalaskentaan tai tuotannon stop-tutkimuksen logiikkaan.
- V200 on uusi tutkimusta sisältävä Bridge, ei uusi protokolla. Metadata-Hostin PL-kutsuissa ei muutoksia.

## Läpäistyt testit

- Toimitettujen PE-tiedostojen offline-analyysi ja toistettava JSON; fingerprint-, RTTI- ja byte-match-tarkistukset läpäisty.
- Objdump: molempien getter-ehdokkaiden 356-tavuinen koodi verrattu. Ei suoritettu DLL-koodia.
- GuidedTrackerSessionHarness: tunnetun version vanha preflight, vaiheittainen neljän sivun hyväksyminen, poikkeamat, identiteetti, katkaisu, täydellinen historia; uuden 0x6B2D7A2C-fingerprintin passiivinen reitti ei tee getter-kutsuja eikä kirjoituksia; luku- ja commit-pyynnöt hylätään.
- TrackerValidationUiHarness: ACTIVE=0 research-only näyttää raportin; Read/Confirm/Save profile eivät aktivoidu. Sivunvaihto ei kadota raporttia. Aiemmat käyttöliittymä-, vienti- ja vahvistustestit läpäisty.
- RunCompatibilityResearchHarness: varsinaisen uuden tutkimusfunktion koonti ja testaus mockattuilla RTTI-, ikkuna- ja muistifunktioilla; tunnistettu fingerprint, Position History, epäselvä primary, puuttuva moduuli ja linkitys.
- Tools/Run-PerformanceValidation.py: koko portable regressiosarja läpäisi (C++17, mock Win32/COM, SQL/JS). Sisältää P/L-jatkuvuuden, stale-arvot, Closed/Open/History, valuutat, Windowsin desimaalierottimen, ECB FX, print/PDF, stop-tutkimuksen policy-testit, Trackerin UI:n ja session. Ensimmäinen yritys paljasti 1.22.78:ssa valmiiksi olleen puuttuvan GetPrivateProfileIntW-mockin ja -Werror-sisennysvaroituksen; korjattu vain testimock ja tuotantokoodin rivinvaihto, jonka jälkeen sarja läpäisi.
- Tools/Validate-Source.py: 394 tarkistusta; projektit, resurssit, versiot, workflow, lähdekoodin turvallisuus- ja regressiokytkennät.
- ZIP: kaikki alkuperäiset lähdetiedostot ja GitHub-määrittelyt säilytetty. Ei .git-hakemistoa alkuperäispaketissa; käyttäjän omat remote-tiedot säilyvät yhdistämällä olemassa olevaan Git-työkopioon. Ei julkaistu GitHubiin.

## Vielä tekemättä

- Windows VS2022 Release x64 -käännös, Tools/Validate-Release.ps1 ja MCST-LogicTests.exe aidossa Windowsissa. Tässä ympäristössä ei MSVC:tä, PowerShelliä tai MultiChartsia.
- MC 17.0.30625.400 live-objektin linkitys, kapasiteettien ja sivu-/grid-offsetien varmistus. Tutkimuspolun toiminta oikeassa MC-testiprosessissa. Mahdolliset muutokset FlexGrid GetTextin ABI:iin/kutsuketjuun on varmistettava erikseen.
- Uusi, yksilöity ja manuaalisesti tarkistettu tuotantoresepti sekä kaikkien neljän sivun vertailut. AutoTrading-kentän kontrolloitu tutkimus Charting.dll:lle.
- Käyttäjän tuotantoympäristön hyväksyntä, ennen kuin Watchdog-lukuihin tukeudutaan.

Käyttöohje: Docs/MC17.3-Research-Guide.md. **Tämä versio on tutkimusjulkaisu, ei vielä vahvistettu MC 17.3 -tuotantoyhteensopivuus.**

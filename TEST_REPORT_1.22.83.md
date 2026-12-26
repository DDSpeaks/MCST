# Testiraportti – Watchdog 1.22.83 / Bridge V204 – 26.12.2026

**Tila: lähdekoodin tutkimusversio, ei hyväksytty tuotantoversio.** MC 17.0.30625.400:n todelliset Tracker-rivit ja AutoTrading-kenttä ovat UNKNOWN. Versio on tarkoitettu ensimmäiseen eristettyyn Windows-kierrokseen. Linux-ympäristö ei tarjoa Windowsia, Visual Studioa eikä MultiChartsia. Käyttäjä ei ole vielä hyväksynyt käyttöönottoprofiilia.

| Tarkastus | Tulos | Peruste |
|---|---|---|
| Siirtopaketin 9 tiedostoa ja PE-identiteetit | PASS | SHA-256 vastaa manifestia; Tracker 0x6B2D7A2C/3371008, Charting 0x6B2D686D/19120128. Kolme lähde-ZIP:iä testattu. |
| Baseline 1.22.80 / 1.22.81 / 1.22.82 | PASS | Verrattu tiedostomuutokset, preflight-raportit ja aiemmat testit; .82 kopio erilliseen työpuuhun. |
| Offline PE/RTTI inventory | PASS | Inspect-CompatibilityImages.py molemmille toimitetuille x64-DLL:ille; tulos Docs/MC17.3-Offline-Evidence-1.22.83.json. Ei DLL:n latausta tai kutsua. |
| Offline kooditodisteet | PASS | Verify-30625CountEvidence.py: 5 count, 6 coordinate, provider, allocator, constructor, destructor ja slotit. Ei uutta ABI-hyväksyntää. |
| Run-PerformanceValidation.py | PASS | 37 C++17-portable regressiosarjaa sekä Python/SQL, JavaScript ja mockatut Win32 / UI / Bridge -komponentit; exit 0. VALIDATION_1.22.83_PORTABLE.log. |
| Uusi exact-Tracker authorization -testi | PASS | 11 tapausta: vanha tunnettu, uusi estetty, tuntematon/virheellinen fingerprint, hyväksymätön/puuttuva kooditodiste. |
| Uusi AutoTrading safety policy | PASS | 13 tapausta; hyväksytyt exact-profiilit, ei automaattista hyväksyntää, all OFF erotettu epätäydellisestä/jäätyneestä lukemisesta. |
| RunAutoTradingSafetyHarness.py | PASS | Varsinainen lähdekoodin ResolveCompatibilityProfile ja ReadNow mockein: uusi build torjuttu myös INI:stä, aiemmat täsmäprofiilit, usean prosessin onnistuminen, nolla ON, epäonnistunut/puuttuva/dual mismatch, prosessijoukon muutos, ei profiilin persistoimista. |
| Analyze-TrackerAccessibility.py --self-test | PASS | Vakaa vertailukandidaatti, nolla, väärä/puuttuva määrä, epäselvä grid, muuttunut PID, virheelliset/tunnistamattomat/peilatut solut, käyttäjän raportoima ristiriita; actual_rows edelleen UNKNOWN. |
| Test Tracker UI + passive research harness | PASS | Mockattu alkuperäinen koodi; raportin UNKNOWN ei enää esitä nollaa, tutkimustila ei salli native read / save profile; RTTI/locator/lukujen rajat toimivat mockissa. |
| Validate-Source.py | PASS | 425 staattista lähde-/pakettitarkistusta, mukaan lukien hyväksyntä-, regressio- ja versionumerotarkistukset. |
| Validate-Release.ps1 | NOT RUN | Parametrit ja vaatimukset luettu ja sovitettu uuteen versioon. Windows PowerShell puuttuu tältä tietokoneelta. |
| Test-Release-Startup.ps1 | NOT RUN | Parametri -Bin (oletus bin\Release). Edellyttää erikseen käännettyä MCST-StartupProbe.exe ja Watchdog.exe; StartupProbe-projekti ei kuulu nykyiseen ratkaisuun. Windows puuttuu. |
| MSVC Release x64 / native MCST-LogicTests | NOT RUN | Visual Studio 2022 ja Windows eivät ole käytettävissä. Käyttäjän ensimmäinen vaihe Build Solution / Release x64. |
| PowerShell UIA/MSAA worker, Windowsin C# Add-Type ja CMD-käynnistin | NOT RUN | Lähdekoodi ja read-only-rajat tarkistettu, JSON-vertailu erikseen testattu. Todellisen UIA/MSAA-providerin, PowerShell- ja C#-käännöksen toiminta on varmistettava Windowsissa; ei väitetä toimivaksi. |
| PortableRelease rakennettu / käynnistystesti | NOT RUN | Windows EXE/DLL ei rakennettu, ei native portable-jakelua. Rakennusskripti ja workflow päivitetty vain version ja tutkimustyökalujen osalta. |
| Windows/MC neljä sivua: oikeat rivit ja solut, tyhjä/näytetty/virtualisoitu, scroll, filter, vaihteleva data, restart, useat instanssit, puuttuva Tracker, kuorma | NOT RUN | Tarvitaan eristetyn Windows-instanssin raportit. Ei live-tiliä. |
| AutoTrading ON/OFF/UNKNOWN eri charteilla/instansseilla/restart, katkos | NOT RUN | Tarvitaan erillinen kontrolloitu paperitesti. Ei strategia- tai toimeksiantomuutoksia. |
| Vanhan toimivan MC-version todellinen Windows/MultiCharts hyväksyntä | NOT RUN | Portable regressiot läpäisty; natiivitoiminta ja tiukemman lukupolitiikan vaikutus kuormaan/UNKNOWN-esiintyvyyteen eivät vielä varmennettu. |

## Windows-validointikomennot (eristetyn testin kehittäjälle)

VS2022 Developer PowerShell, lähteen MCST-src-hakemistossa:

    .\Tools\Validate-Release.ps1
    msbuild .\MCST.sln /m /restore /p:Configuration=Release /p:Platform=x64
    .\bin\Release\MCST-LogicTests.exe

Aiempi Test-Release-Startup.ps1 on vanha minimaalisen Probe-exen työväline:
sen -Bin voi osoittaa Release-tuloshakemistoon. Jos tarvitaan probe,
käännä MCST.StartupProbe\MCST.StartupProbe.vcxproj erikseen Release/x64
määrittäen SolutionDir lähdehakemistoksi; skripti odottaa probe-prosessin
päättymistä ja ohjaa käynnistämään Watchdogin manuaalisesti. Se ei yksin
todista Watchdogin portable-käynnistystä.

Vain hyväksytyssä testihakemistossa, kun Windows-käännös ja logiikkatestit
ovat onnistuneet, voidaan rakentaa kokeellinen portable-paketti:

    .\Tools\Build-PortableRelease.ps1 -OutputDirectory dist

Älä julkaise GitHub-tagia vielä; version yhtenäisyys ei tarkoita tuotantohyväksyntää.
Tämä toimitus on lähde-ZIP. Katso TESTI_1.22.83.txt ja tarkka
Docs/MC17.3-Accessibility-Research.md. Seuraava vaihe on näiden raporttien
analyysi, ei uuden natiivikutsun arvaaminen.

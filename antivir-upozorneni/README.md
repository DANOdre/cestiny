# Proč antiviry hlásily cestina-upozorneni.dll

**Krátce:** šlo o planý poplach. Soubor ale už v češtině není, od verze **20261229-1323** jsme ho úplně odstranili.

Díky [Tnlrk](https://github.com/Tnlrk), který si toho všiml a dal nám vědět.

## Co to bylo

Malý mod, který jsme do češtiny přidali 28. 12. 2026 (verze 20261228-0300). Instalátor ho dal do složky modů vedle češtiny. Dělal jen tohle:

1. Po spuštění hry počkal 20 sekund, ať se hra v klidu načte.
2. Přečetl si číslo nainstalované verze ze souboru `cestina-verze.txt` (ten zapsal instalátor).
3. Stáhl z našeho GitHubu soubor `cestina-data.txt`. Je to pár řádků textu s číslem nejnovější verze.
4. Když byla na GitHubu novější verze, ukázal oznámení Windows. Kliknutím otevřel stránku s vydáním.

Nic jiného nestahoval, nic nespouštěl a nikam nic neposílal. Celý zdroják je tady ve složce: [cestina-upozorneni.cpp](cestina-upozorneni.cpp), přeložený přes [build.cmd](build.cmd) (Visual Studio, MSVC).

## Co hlásily antiviry

VirusTotal 29. 12. 2026: **6 ze 47** antivirů.

| Antivirus | Nález |
|---|---|
| Microsoft (Defender) | Trojan:Win32/Wacatac.B!ml |
| Antiy-AVL | Trojan/Win32.Yephiler |
| Bkav Pro | W32.Malware.48E9A2FF |
| Cynet | Malicious (score: 100) |
| SecureAge | Malicious |
| Tamiza | ML:Win64/Generic.T5 |

SHA-256: `1f2484dfdd91637483946cdd89f9c2a43902b05a812fd7c4e7294be55e03c7cb` ([VirusTotal](https://www.virustotal.com/gui/file/1f2484dfdd91637483946cdd89f9c2a43902b05a812fd7c4e7294be55e03c7cb))

Žádný konkrétní virus v tom nenašli. Nálezy jako `!ml`, `ML:` nebo `Generic` znamenají, že antivirus odhaduje podle toho, jak se soubor chová. A tenhle se choval podobně jako škodlivé programy: nahrál se do cizího programu (hry), chvíli počkal, připojil se na internet, vytvořil si neviditelné okno kvůli oznámení a uměl otevřít odkaz. K tomu nebyl podepsaný. Že to dělal jen kvůli číslu verze, antivirus nepozná.

## Co jsme udělali

- Od verze **20261229-1323** ho balíček neobsahuje.
- Nový instalátor ho při instalaci i aktualizaci ze složky modů sám smaže.
- Prověřili jsme i ostatní programy v balíčku:

| Soubor | VirusTotal |
|---|---|
| `vicerpf/vicerpf.exe` | [0 ze 70](https://www.virustotal.com/gui/file/e0e8b43405985da64bc370c39f925ca53f2b834bbe49501c55698b4a9b3b58ab) |
| `vicerpf/zavadec/vicerpf_mods.dll` | [0 ze 70](https://www.virustotal.com/gui/file/39d4168ec53962440be1646e64f3c86f225d43780ff1a9c368ae4d6e8a11580a) |
| `vicerpf/lmb/vicerpf_mods.dll` | [1 ze 70](https://www.virustotal.com/gui/file/f50294d8afa905fd2134fdc8b2081fd4fa2d718ce99dd0339e5b6ba978ee7f4f) |
| `vicerpf/nativni/vicerpf_mods.dll` | [2 z 59](https://www.virustotal.com/gui/file/3b7a14dd5a4d62585790a1de29421e1c3c54af834a4641435e58dbf2a7c58191) (Cynet, SecureAge) |

Microsoft Defender u nich nehlásí nic.

## Mám ho u sebe, co mám dělat?

Stáhni nový zip a spusť znovu `Instalovat_Cestinu`, ten ho smaže. Nebo ho smaž ručně ze složky modů svého portu: `cestina-upozorneni.dll`, `cestina-verze.txt` a `cestina-upozorneni.log`. Hra i čeština fungují dál stejně, jen bez toho oznámení.

## Jak se teď dozvím o nové verzi?

Spusť `Aktualizovat_Cestinu` ve složce s češtinou. Řekne ti, jestli je novější verze, a když jde jen o texty, rovnou je stáhne. Nebo si na GitHubu klikni nahoře na **Watch → Custom → Releases** a GitHub ti napíše, když vyjde nová verze.

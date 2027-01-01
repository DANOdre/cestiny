# Čeština pro GTA VI na Macu (WinMac)

Instalátor z balíčku [WinMac](https://github.com/sahib453/WinMac) nezná. Tenhle malý mod dělá totéž co mod pro PengVIn: když si hra řekne o anglický text, dostane český ze souboru `cestina.bin`. Archivy hry se nepřestavují ani nemění, takže stačí asi 27 MB místa.

Vyzkoušeno 1. 1. 2027 na Apple M5, macOS 27.2.1, WinMac 0.1.22, hra 1.0.2.1: hra běží česky pod Rosettou 2 (výchozí) i v nativním ARM64 režimu (CrossArch). Mod je pro oba režimy stejný, při přepnutí není potřeba nic měnit. ARM64 s překladačem FEX vyzkoušený není.

## Instalace

Potřebujete jen WinMac, ve kterém už hra běží.

1. Stáhněte [celý repozitář jako zip](https://github.com/DANOdre/cestiny/archive/refs/heads/main.zip) a rozbalte ho do složky Stažené (Downloads).
2. Zavřete hru i WinMac (Cmd+Q).
3. V Terminálu spusťte:

   ```sh
   bash ~/Downloads/cestiny-main/winmac/instalovat.sh
   ```

4. Otevřete WinMac, spusťte hru a její jazyk nechte anglicky.

[Skript](instalovat.sh) použije hotový mod `cestina.dll` ze stejné složky, stáhne texty z [vydání](https://github.com/DANOdre/cestiny/releases/tag/grand-theft-auto-vi-20261219-183046), ověří je podle SHA-256 a zapíše složku s modem do nastavení WinMacu. Když už ve WinMacu složku modů máte, dá češtinu do ní.

## Aktualizace a odinstalace

Hra i WinMac musí být zavřené.

- **Nové texty:** spusťte `instalovat.sh` znovu.
- **Odinstalace:** `bash ~/Downloads/cestiny-main/winmac/instalovat.sh --odinstalovat`

<details>
<summary>Ruční instalace bez skriptu</summary>

1. Stáhněte `grand-theft-auto-vi-cestina.zip` z [vydání](https://github.com/DANOdre/cestiny/releases/tag/grand-theft-auto-vi-20261219-183046) a [cestina.dll](cestina.dll), zip rozbalte do složky Stažené. Instalátor v něm nespouštějte.
2. V Terminálu spusťte:

   ```sh
   MODY="$HOME/Library/Application Support/WinMac/mody"
   mkdir -p "$MODY"
   cp "$HOME/Downloads/cestina.dll" "$MODY/"
   cp "$HOME/Downloads/grand-theft-auto-vi-cestina/pengvin/cestina/cestina.bin" "$MODY/"
   echo "$MODY"
   ```

3. Zavřete hru. Ve WinMacu otevřete **All switches**, najděte `WINMAC_MODS_DIR` (**Mods folder**) a vložte cestu, kterou vypsal poslední příkaz.

Vypnete ji smazáním téhle hodnoty.

</details>

## Když hra zůstane anglicky

Podívejte se do `cestina.log` ve složce `mody`:

| Co tam je | Co to znamená |
|---|---|
| soubor neexistuje | WinMac mod nenačetl: zkontrolujte, že je u **Mods folder** uložená cesta, a hru spusťte znovu |
| `hra 1.0.2.1 v pameti nenalezena` | jiná verze hry, mod nic nezměnil |
| `chybi cestina.bin` | soubor s texty není vedle `cestina.dll` |
| `hacek nasazen` a `prvni cesky text predan hre` | všechno funguje |

## Vlastní sestavení modu

`cestina.dll` je sestavená z [cestina.c](cestina.c) pomocí GCC 13.2.0 (mingw-w64 13.0.0, balík `gcc-mingw-w64-x86-64` v Ubuntu 26.04). Ve složce `winmac`:

```sh
x86_64-w64-mingw32-gcc -O2 -shared -static -s -Wl,--no-insert-timestamp,--image-base,0x180000000 -o cestina.dll cestina.c
shasum -a 256 -c cestina.sha256
```

Na Macu překladač nainstalujete příkazem `brew install mingw-w64` ([Homebrew](https://brew.sh)), s jinou verzí překladače ale vyjde jiný součet. Výstupní soubor se musí jmenovat `cestina.dll`, jméno je uvnitř DLL.

Se stejnou verzí překladače vyjde stejný soubor, s jinou může mít jiný součet. Po změně `cestina.c` nebo `cestina.dll` zapište nové součty: `shasum -a 256 cestina.c cestina.dll > cestina.sha256`. Když součty nesedí, skript hotový soubor nepoužije a mod si sestaví sám.

## Zdroj a licence

`cestina.c` je port [modu pro PengVIn](https://github.com/DANOdre/cestiny/releases/tag/grand-theft-auto-vi-20261219-183046) (`pengvin/cestina/cestina.c` v balíčku) od DANOdre. Háček na `text_lookup` popsal [ViceHook](https://github.com/0x000NULL/vicehook) (MIT), pod PengVInem ho jako první ukázal monej225. Licence GPL-3.0-or-later, viz [LICENSE](LICENSE).

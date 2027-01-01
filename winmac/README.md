# Čeština pro GTA VI na Macu (WinMac)

Instalátor z balíčku [WinMac](https://github.com/sahib453/WinMac) nezná. Tenhle malý mod dělá totéž co mod pro PengVIn: když si hra řekne o anglický text, dostane český ze souboru `cestina.bin`. Archivy hry se nepřestavují ani nemění, takže stačí asi 27 MB místa.

Vyzkoušeno 1. 1. 2027 na Apple M5, macOS 27.2.1, WinMac pod Rosettou 2 (výchozí), hra 1.0.2.1: hra naběhla česky. Nativní ARM64 režim WinMacu vyzkoušený není.

## Instalace

Potřebujete WinMac, ve kterém už hra běží, a [Homebrew](https://brew.sh).

1. Stáhněte `grand-theft-auto-vi-cestina.zip` z [vydání](https://github.com/DANOdre/cestiny/releases/tag/grand-theft-auto-vi-20261219-183046) a rozbalte ho do složky Stažené (Downloads). Instalátor nespouštějte.
2. Stáhněte do složky Stažené i [cestina.c](cestina.c) (tlačítko „Download raw file“).
3. V Terminálu spusťte:

   ```sh
   brew install mingw-w64
   MODY="$HOME/Library/Application Support/WinMac/mody"
   mkdir -p "$MODY"
   x86_64-w64-mingw32-gcc -O2 -shared -static -o "$MODY/cestina.dll" "$HOME/Downloads/cestina.c"
   cp "$HOME/Downloads/grand-theft-auto-vi-cestina/pengvin/cestina/cestina.bin" "$MODY/"
   echo "$MODY"
   ```

4. Zavřete hru. Ve WinMacu otevřete **All switches**, najděte `WINMAC_MODS_DIR` (**Mods folder**) a vložte cestu, kterou vypsal poslední příkaz.
5. Spusťte hru a její jazyk nechte anglicky.

## Aktualizace a odinstalace

- **Nové texty:** stáhněte nový zip, zavřete hru a znovu zkopírujte `cestina.bin` (příkaz `cp` výše).
- **Vypnutí:** ve WinMacu smažte hodnotu u **Mods folder**.

## Když hra zůstane anglicky

Podívejte se do `cestina.log` ve složce `mody`:

| Co tam je | Co to znamená |
|---|---|
| soubor neexistuje | WinMac mod nenačetl: zkontrolujte, že je u **Mods folder** uložená cesta, a hru spusťte znovu |
| `hra 1.0.2.1 v pameti nenalezena` | jiná verze hry, mod nic nezměnil |
| `chybi cestina.bin` | soubor s texty není vedle `cestina.dll` |
| `hacek nasazen` a `prvni cesky text predan hre` | všechno funguje |

## Zdroj a licence

`cestina.c` je port [modu pro PengVIn](https://github.com/DANOdre/cestiny/releases/tag/grand-theft-auto-vi-20261219-183046) (`pengvin/cestina/cestina.c` v balíčku) od DANOdre. Háček na `text_lookup` popsal [ViceHook](https://github.com/0x000NULL/vicehook) (MIT), pod PengVInem ho jako první ukázal monej225. Licence GPL-3.0-or-later, viz [LICENSE](LICENSE).

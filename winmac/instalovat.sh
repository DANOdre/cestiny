#!/bin/bash
# Čeština pro GTA VI ve WinMacu: instalace, aktualizace a odinstalace.
#   bash instalovat.sh                  nainstaluje češtinu, podruhé stáhne nové texty
#   bash instalovat.sh --odinstalovat   vrátí angličtinu
# Mění jen složku s modem a jednu hodnotu v nastavení WinMacu (WINMAC_MODS_DIR). Soubory hry nemění.
set -u
set -o pipefail

URL=https://github.com/DANOdre/cestiny/releases/download/grand-theft-auto-vi-20261219-183046
APP=com.sahib453.winmac.launcher
NASE="$HOME/Library/Application Support/WinMac/mody"
TADY="$(cd "$(dirname "$0")" && pwd)"

chyba() { echo "CHYBA: $*" >&2; exit 1; }
stahni() { curl -fL --proto =https --proto-redir =https "$@"; }

[ "$(uname)" = Darwin ] || chyba "Tenhle skript je jen pro Mac. Na Linuxu použijte instalovat_cestinu.sh z balíčku."
case "${1:-}" in ''|--odinstalovat) ;; *) chyba "Neznámá volba $1. Jde použít jen --odinstalovat." ;; esac
if pgrep -f 'WinMac\.app/Contents/MacOS/WinMac|release/winmac\.exe' >/dev/null; then
  chyba "Běží hra nebo WinMac. Uložte si hru, zavřete oboje (WinMac přes Cmd+Q) a spusťte skript znovu."
fi
TMP="$(mktemp -d)" || chyba "Nejde vytvořit dočasná složka."
trap 'rm -rf "$TMP"' EXIT

# Nastavení WinMacu je JSON uložený jako data pod klíčem "settings".
precti() {
  defaults export "$APP" "$1.plist" 2>/dev/null \
    && plutil -extract settings raw -o - "$1.plist" 2>/dev/null | base64 -D > "$1" \
    && plutil -extract values json -o /dev/null "$1" 2>/dev/null \
    && plutil -extract extra json -o /dev/null "$1" 2>/dev/null
}
cesta() { plutil -extract extra.WINMAC_MODS_DIR raw -o - "$1" 2>/dev/null; }
zapis() { # $1: nové nastavení; když se nezapíše správně, vrátí se původní
  defaults write "$APP" settings -data "$(xxd -p "$1" | tr -d '\n')" && precti "$TMP/kontrola" && cmp -s "$1" "$TMP/kontrola" && return 0
  defaults write "$APP" settings -data "$(xxd -p "$TMP/nastaveni" | tr -d '\n')"
  return 1
}

ZNAME=
precti "$TMP/nastaveni" && ZNAME=1
STARA=
[ -n "$ZNAME" ] && STARA="$(cesta "$TMP/nastaveni")"
MODY="${STARA:-$NASE}" # kdo už složku modů má, dostane češtinu do ní
case "$MODY" in /*) ;; *) chyba "WINMAC_MODS_DIR ve WinMacu není cesta na Macu: $MODY" ;; esac

if [ "${1:-}" = --odinstalovat ]; then
  rm -f "$MODY/cestina.dll" "$MODY/cestina.bin" "$MODY/cestina.c" "$MODY/cestina.log" || chyba "Soubory v $MODY nejdou smazat."
  rmdir "$MODY" 2>/dev/null # jen prázdnou
  if [ "$STARA" = "$NASE" ] && [ ! -d "$NASE" ]; then
    cp "$TMP/nastaveni" "$TMP/nove" && plutil -remove extra.WINMAC_MODS_DIR "$TMP/nove" >/dev/null && zapis "$TMP/nove" \
      || chyba "Nastavení WinMacu nejde změnit. Ve WinMacu smažte v All switches hodnotu u Mods folder."
  fi
  echo "Hotovo, čeština je pryč a hra bude anglicky."
  exit 0
fi

[ -f "$TADY/cestina.c" ] || chyba "Vedle skriptu chybí cestina.c. Stáhněte celý repozitář, ne jen skript."
mkdir -p "$MODY" || chyba "Složka $MODY nejde vytvořit."

if [ -f "$MODY/cestina.dll" ] && cmp -s "$TADY/cestina.c" "$MODY/cestina.c"; then
  echo "Mod je aktuální."
elif (cd "$TADY" && shasum -a 256 -c --status cestina.sha256 2>/dev/null); then
  cp "$TADY/cestina.dll" "$TMP/" || chyba "Mod nejde zkopírovat."
else # hotový mod chybí, je poškozený, nebo nepatří k téhle verzi cestina.c
  command -v x86_64-w64-mingw32-gcc >/dev/null \
    || chyba "Hotový mod chybí nebo nesedí s cestina.sha256. Stáhněte celý repozitář znovu, nebo si nainstalujte překladač příkazem: brew install mingw-w64  (Homebrew je na https://brew.sh) a spusťte skript znovu."
  echo "Sestavuji mod..."
  x86_64-w64-mingw32-gcc -O2 -shared -static -s -Wl,--no-insert-timestamp,--image-base,0x180000000 -o "$TMP/cestina.dll" "$TADY/cestina.c" || chyba "Mod se nepodařilo sestavit."
fi

echo "Stahuji české texty (27 MB)..."
stahni -sS -m 30 -o "$TMP/info" "$URL/cestina-data.txt" || chyba "Informace o verzi nejdou stáhnout. Jste připojeni k internetu?"
SUMA="$(tr -d '\r' < "$TMP/info" | sed -n 's/^sha256=//p')"
stahni -# -m 3600 -o "$TMP/data.tar.gz" "$URL/cestina-data.tar.gz" || chyba "Texty se nepodařilo stáhnout."
[ -n "$SUMA" ] && [ "$(shasum -a 256 "$TMP/data.tar.gz" | cut -d' ' -f1)" = "$SUMA" ] \
  || chyba "Stažený soubor nesedí s kontrolním součtem. Zkuste to znovu za chvíli."
tar -xzOf "$TMP/data.tar.gz" pengvin/cestina/cestina.bin > "$TMP/cestina.bin" && [ "$(head -c 4 "$TMP/cestina.bin")" = CZT1 ] \
  || chyba "V balíčku nejsou texty, které mod umí přečíst."

if [ -f "$TMP/cestina.dll" ]; then
  cp "$TMP/cestina.dll" "$TADY/cestina.c" "$MODY/" || chyba "Mod nejde zkopírovat do $MODY."
fi
cp "$TMP/cestina.bin" "$MODY/" || chyba "Texty nejdou zkopírovat do $MODY."

if [ -z "$STARA" ]; then
  if [ -z "$ZNAME" ] || ! cp "$TMP/nastaveni" "$TMP/nove" \
    || ! plutil -replace extra.WINMAC_MODS_DIR -string "$MODY" "$TMP/nove" >/dev/null || ! zapis "$TMP/nove"; then
    echo
    echo "Soubory jsou připravené, ale nastavení WinMacu skript nepoznal a nezměnil ho."
    echo "Ve WinMacu otevřete All switches, najděte WINMAC_MODS_DIR (Mods folder) a vložte tuhle cestu:"
    echo "$MODY"
    exit 2
  fi
fi
echo
echo "Hotovo, verze $(tr -d '\r' < "$TMP/info" | sed -n 's/^verze=//p'). Otevřete WinMac, spusťte hru a její jazyk nechte anglicky."

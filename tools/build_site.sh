#!/usr/bin/env bash
# Assemble le site GitHub Pages dans _site/ : page de flash (ESP Web Tools) + firmware.
# Prérequis : firmware compilé (pio run), npm, esptool de PlatformIO.
# Les morceaux restent séparés (bootloader, partitions, boot_app0, updater, application) : une mise à jour
# sans effacement conserve la NVS et LittleFS (WiFi, réglages). Une image « d'usine » complète
# (factory.bin, à écrire à l'adresse 0x0) est aussi publiée pour qui flashe à la main.
set -euo pipefail
cd "$(dirname "$0")/.."
env=audiokit
build=".pio/build/$env"
core="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}"

for f in bootloader.bin partitions.bin firmware.bin; do
  [ -r "$build/$f" ] || { echo "Fichier manquant : $build/$f (lance pio run)" >&2; exit 1; }
done
updater=".pio/build/updater/firmware.bin"
[ -r "$updater" ] || { echo "Fichier manquant : $updater (lance pio run -e updater)" >&2; exit 1; }
# Tailles maximales : partitions « updater » (0x70000) et « app » (0x350000), voir partitions.csv.
[ "$(stat -c %s "$updater")" -le $((0x70000)) ] || { echo "updater trop gros pour sa partition" >&2; exit 1; }
[ "$(stat -c %s "$build/firmware.bin")" -le $((0x350000)) ] || { echo "firmware trop gros pour sa partition" >&2; exit 1; }
boot_app0="$(find "$core/packages" -path '*/tools/partitions/boot_app0.bin' | head -n1)"
[ -n "$boot_app0" ] || { echo "boot_app0.bin introuvable" >&2; exit 1; }

version="$(sed -n 's/^#define FIRMWARE_VERSION "\(.*\)"/\1/p' include/version.h)"
[ -n "$version" ] || { echo "version du firmware introuvable" >&2; exit 1; }
sha="$(printf '%s' "${GITHUB_SHA:-$(git rev-parse HEAD 2>/dev/null || echo dev)}" | cut -c1-7)"
full="$version+$sha"

rm -rf _site
mkdir -p _site/firmware
cp -r site/. _site/
cp "$build/bootloader.bin" "$build/partitions.bin" "$build/firmware.bin" _site/firmware/
cp "$boot_app0" _site/firmware/boot_app0.bin
cp "$updater" _site/firmware/updater.bin
md5="$(md5sum _site/firmware/firmware.bin | cut -d' ' -f1)"
size="$(stat -c %s _site/firmware/firmware.bin)"

# Image d'usine : ESP32 classique, bootloader à 0x1000.
# esptool de PlatformIO, lancé avec le Python de PlatformIO (penv) qui a ses dépendances.
py="$core/penv/bin/python"; [ -x "$py" ] || py=python3
esptool="$core/packages/tool-esptoolpy/esptool.py"
if [ -r "$esptool" ]; then set -- "$py" "$esptool"; else set -- "$py" -m esptool; fi
"$@" --chip esp32 merge_bin -o "_site/firmware/DuskDawnRadio-${full/+/-}-factory.bin" \
  0x1000 _site/firmware/bootloader.bin 0x8000 _site/firmware/partitions.bin \
  0xe000 _site/firmware/boot_app0.bin 0x10000 _site/firmware/updater.bin 0x80000 _site/firmware/firmware.bin

cat > _site/firmware/manifest.json <<JSON
{
  "name": "DuskDawnRadio",
  "version": "$full",
  "ota": { "path": "firmware.bin", "md5": "$md5", "size": $size },
  "new_install_prompt_erase": true,
  "builds": [{
    "chipFamily": "ESP32",
    "parts": [
      { "path": "bootloader.bin", "offset": 4096 },
      { "path": "partitions.bin", "offset": 32768 },
      { "path": "boot_app0.bin", "offset": 57344 },
      { "path": "updater.bin", "offset": 65536 },
      { "path": "firmware.bin", "offset": 524288 }
    ]
  }]
}
JSON
echo "{\"factory\": \"DuskDawnRadio-${full/+/-}-factory.bin\", \"version\": \"$full\"}" > _site/firmware/latest.json

# ESP Web Tools servi depuis le site (pas de CDN : la page marche même si unpkg est bloqué).
tmp="$(mktemp -d)"
npm install --prefix "$tmp" --no-save --ignore-scripts esp-web-tools@10.5.2 >/dev/null
cp -r "$tmp/node_modules/esp-web-tools/dist/web" _site/esp-web-tools
cp "$tmp/node_modules/esp-web-tools/LICENSE" _site/esp-web-tools/LICENSE 2>/dev/null || true
rm -rf "${tmp:?}"

echo "Site prêt dans _site/ (firmware $full)"

#!/usr/bin/env bash
# Assemble le site GitHub Pages dans _site/ : pages Markdown + page de flash en ligne (ESP Web Tools).
# Prérequis : firmwares compilés (pio run à la racine, et dans controller/ s'il existe),
# npm et le paquet Python « markdown ».
set -euo pipefail
cd "$(dirname "$0")/.."
core="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}"
version="${FW_VERSION:-$(date -u +%Y.%m.%d)-$(git rev-parse --short HEAD 2>/dev/null || echo local)}"

python3 tools/site/build.py _site

# Démo de l'interface tablette (robot simulé quand la page est servie par GitHub Pages)
mkdir -p _site/app && cp -r data/. _site/app/

tmp="$(mktemp -d)"
npm install --prefix "$tmp" --no-save --ignore-scripts --no-fund --no-audit --loglevel=error esp-web-tools@10.5.2 >/dev/null
cp -r "$tmp/node_modules/esp-web-tools/dist/web" _site/flash/esp-web-tools
cp "$tmp/node_modules/esp-web-tools/LICENSE" _site/flash/esp-web-tools/LICENSE 2>/dev/null || true
rm -rf "${tmp:?}"

# boot_app0.bin (otadata initialisée) : fourni par le framework Arduino, inutile en ESP-IDF sans OTA
boot_app0="$(find "$core/packages" -path '*/tools/partitions/boot_app0.bin' 2>/dev/null | head -n1 || true)"

# Arguments : dossier de build PlatformIO, dossier du site, nom affiché, famille de puce.
# Parties séparées (bootloader, table, otadata, appli) : une mise à jour sans effacement
# conserve la NVS (réseaux Wi-Fi enregistrés). Les adresses sont lues dans partitions.bin.
flash() {
  local build="$1" out="_site/flash/$2"
  mkdir -p "$out"
  cp "$build/bootloader.bin" "$build/partitions.bin" "$build/firmware.bin" "$out/"
  local fs=""
  if [ -f "$build/littlefs.bin" ]; then cp "$build/littlefs.bin" "$out/"; fs="$out/littlefs.bin"; fi
  BOOT_APP0="$boot_app0" FS_IMAGE="$fs" python3 tools/site/manifest.py "$out" "$3" "$4" "$version"
  echo "$3 : version $version"
}
flash .pio/build/esp32-s3-devkitc-1 robot "MecanumDuino - robot" ESP32-S3
if [ -f controller/platformio.ini ]; then
  flash controller/.pio/build/esp32-s3-devkitc-1 controller "MecanumDuino - télécommande (DevKitC-1)" ESP32-S3
  if [ -d controller/.pio/build/supermini ]; then
    flash controller/.pio/build/supermini controller-supermini "MecanumDuino - télécommande (S3 Super Mini)" ESP32-S3
  fi
fi
echo "Site prêt dans _site/"

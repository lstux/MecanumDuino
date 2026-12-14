# MecanumDuino : notes pour Claude

Robot sur châssis à 4 roues mecanum, piloté comme un drone FPV : radio ExpressLRS (CRSF),
retour vidéo Walksnail, puis bras robot 6DOF (servos sur PCA9685) et pan/tilt caméra.
Lidar YDLidar en série. Le README et `docs/` décrivent l'état actuel ; `docs/roadmap.md` la suite.

## Organisation du dépôt

- Racine : firmware du **robot** (PlatformIO, ESP32-S3 N16R8, framework Arduino) :
  `src/`, `include/` (brochage dans `include/pins_config.h`, réglages dans `include/config.h`),
  `lib/ESPDCMotor/`.
- `controller/` (branche `feat/controller` tant qu'elle n'est pas fusionnée) : **télécommande**
  ESP32-S3 en ESP-IDF (joystick USB hôte, OLED, sortie ESP-NOW), deux cartes : DevKitC-1 et
  S3 Super Mini (envs PlatformIO, brochage par `BOARD_*` dans `controller/src/pins.h`).
  Plan de câblage Super Mini : `docs/telecommande-supermini.json` (ProtoBoardDesigner, dépôt lstux/WebApps). `common/espnow_proto.h` :
  protocole partagé robot / télécommande.
- `data/` : **interface tablette** (PWA : HTML/CSS/JS sans dépendance, 3 thèmes, polices OFL dans
  `data/fonts/`), image LittleFS servie par le robot (`pio run -t uploadfs`) ; mode démo (robot simulé)
  sur le site (`/app/`) ou avec `?demo`. Penser à changer `VERSION` dans `data/sw.js` à chaque modif.
- `docs/` : documentation publiée sur le site (Markdown → HTML), images dans `docs/images/`,
  page de flash en ligne dans `docs/flash/`.
- `tools/` : outils lidar (`lidar_viewer.html`, `lidar_ydlidar.py`) et génération du site
  (`build_site.sh`, `site/`).
- La version Arduino Nano de 2021 est conservée dans le tag `arduino-nano-2021`.

## Matériel (carte V2)

Brochage et points connus : `docs/hardware.md` (tenir ce fichier à jour à chaque changement
de `pins_config.h`). Console sur l'USB natif (`ARDUINO_USB_CDC_ON_BOOT=1`), ce qui libère
l'UART0 pour le lidar. Les moteurs doivent être initialisés à l'arrêt dès le début du `setup()`.

## Intégration continue et site

- `.github/workflows/firmware.yml` : compile le robot et, si `controller/platformio.ini`
  existe, la télécommande ; binaires en artefacts.
- `.github/workflows/pages.yml` : compile, assemble le site (`tools/build_site.sh`) et le publie
  sur GitHub Pages depuis `main` (https://lstux.github.io/MecanumDuino/).
- Pages du site et menu : `site.json`. README → accueil, `docs/xxx.md` → `xxx.html`, une entrée
  avec `"out"` publie un Markdown hors de `docs/` (ex. `controller/README.md`).
- Flash en ligne (ESP Web Tools) : `docs/flash/devices.json` liste les cartes ; les manifests sont
  générés par `tools/site/manifest.py` d'après la table de partitions. Une carte n'apparaît sur
  la page que si son firmware a été compilé.
- Le dépôt est public : ne jamais committer de mot de passe Wi-Fi, de clé ou de jeton.

## Façon de travailler

- Documentation, commentaires et messages de commit en français.
- Proposer avant de faire les changements importants (déplacements, suppressions, câblage).

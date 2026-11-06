# MecanumDuino

Robot sur châssis à roues mecanum, piloté comme un drone FPV :

- **Contrôleur** : ESP32-S3 N16R8 (PlatformIO, framework Arduino)
- **Radio** : récepteur ExpressLRS (protocole CRSF, UART1)
- **Vidéo** : VTX Walksnail Avatar Ascent Lite → lunettes Walksnail (UART2 pour l'OSD/MSP)
- **Propulsion** : 4 moteurs DC à encodeurs, un pont en H par moteur
- **À venir** : bras robot 6DOF + pan/tilt caméra sur PCA9685 (I2C), lidar série (à identifier)

Voir [docs/hardware.md](docs/hardware.md) pour le brochage et les points connus.

## Compilation

```sh
pio run              # compile
pio run -t upload    # flashe
pio device monitor   # console série (115200)
```

## Commandes (radio)

| Voie | Fonction |
|------|----------|
| 1 (roll)  | translation latérale |
| 2 (pitch) | avant / arrière |
| 4 (yaw)   | rotation |
| 5 (AUX1)  | armement (> 1700 µs) |

Sans lien radio ou désarmé, les moteurs sont arrêtés.

## Historique

La première version (2021, Arduino Nano + L298N, librairies HBridge) est conservée
dans le tag `arduino-nano-2021`.

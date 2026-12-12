# Installer le firmware

## En ligne, sans rien installer

**[Ouvrir la page de flash](flash/index.html)** depuis Chrome ou Edge sur un ordinateur
(Web Serial ; ni Firefox, ni Safari, ni téléphone).

1. Robot : coupe l'alimentation des moteurs (batterie débranchée ou robot sur cale).
   Une carte neuve ou mal flashée peut piloter les ponts en H au démarrage.
2. Branche la carte en USB avec un câble de données :
   - **robot** : prise « USB » de l'ESP32-S3 (USB natif) ;
   - **télécommande** : prise « COM » (la prise « USB » sert au joystick).
3. Choisis la carte, clique sur « Installer le firmware », puis choisis le port.
4. Première installation : coche « Erase device ». Mise à jour : laisse-la décochée pour garder
   les réseaux Wi-Fi enregistrés.

Si le port n'apparaît pas ou que la connexion échoue : maintiens **BOOT**, appuie sur **RESET**,
relâche **RESET** puis **BOOT**, et recommence. À la fin, appuie sur **RESET**.

Le firmware proposé est compilé automatiquement par GitHub Actions à chaque modification
de la branche `main`. La télécommande apparaît sur la page quand son code est dans `main`.

## Mise à jour sans fil (robot)

Une fois le robot installé, la page web du robot (http://mecanum.local, ou http://192.168.4.1
en point d'accès) permet d'envoyer un `firmware.bin`. Il est téléchargeable depuis les
artefacts du workflow « Firmware » sur GitHub (onglet Actions).

## Depuis les sources (PlatformIO)

```sh
pio run -t upload              # robot, à la racine du dépôt
pio run -d controller -t upload  # télécommande
pio device monitor             # console série
```

Premier démarrage du robot : voir le [README](../README.md#interface-web) (point d'accès
`MecanumDuino-XXXX`, mode test série).

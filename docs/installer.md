# Installer le firmware

## En ligne, sans rien installer

**[Ouvrir la page de flash](flash/index.html)** depuis Chrome ou Edge sur un ordinateur
(Web Serial ; ni Firefox, ni Safari, ni téléphone).

1. Robot : coupe l'alimentation des moteurs (batterie débranchée ou robot sur cale).
   Une carte neuve ou mal flashée peut piloter les ponts en H au démarrage.
2. Branche la carte en USB avec un câble de données :
   - **robot** : prise « USB » de l'ESP32-S3 (USB natif) ;
   - **télécommande DevKitC-1** : prise « COM » (la prise « USB » sert au joystick) ;
   - **télécommande S3 Super Mini** : sa prise USB-C, joystick débranché, en maintenant BOOT au branchement.
3. Choisis la carte, clique sur « Installer le firmware », puis choisis le port.
4. Première installation : coche « Erase device ». Mise à jour : laisse-la décochée pour garder
   les réseaux Wi-Fi enregistrés.

Si le port n'apparaît pas ou que la connexion échoue : maintiens **BOOT**, appuie sur **RESET**,
relâche **RESET** puis **BOOT**, et recommence. À la fin, appuie sur **RESET**.

Le firmware proposé est compilé automatiquement par GitHub Actions à chaque modification
de la branche `main`. La télécommande apparaît sur la page quand son code est dans `main`.

## Interface tablette (application)

Le robot sert lui-même son interface de pilotage : ouvre **http://mecanum.local** (ou
**http://192.168.4.1** sur son point d'accès) dans Chrome sur la tablette Android. Elle est
pensée pour une tablette en paysage, sous l'écran du retour vidéo : radar lidar, jauges,
un joystick de chaque côté, bras et caméra, réglages (thème Néon, Steampunk ou Sombre).
Une [démo avec un robot simulé](app/index.html) tourne aussi sur ce site.

![Interface tablette, thème Néon](images/app-tablette-neon.jpg)

![Interface tablette, thème Steampunk](images/app-tablette-steampunk.jpg)

Pour l'**installer comme une application** (plein écran, icône, démarrage même sans réseau),
Chrome exige une adresse sûre. Le robot n'a pas de HTTPS : une seule fois sur la tablette,
ouvre `chrome://flags/#unsafely-treat-insecure-origin-as-secure`, mets
`http://mecanum.local,http://192.168.4.1`, passe le réglage à *Enabled* et relance Chrome.
Ensuite : menu de Chrome → « Installer l'application ». Sans ce réglage, « Ajouter à l'écran
d'accueil » crée un simple raccourci.

L'interface est dans une image LittleFS séparée du firmware : la page de flash installe les deux.
L'ancienne page reste disponible sur `/classic`.

## Mise à jour sans fil (robot)

Une fois le robot installé, la page web du robot (http://mecanum.local, ou http://192.168.4.1
en point d'accès) permet d'envoyer un `firmware.bin`. Il est téléchargeable depuis les
artefacts du workflow « Firmware » sur GitHub (onglet Actions). Dans l'app tablette
(Réglages → Système), le même champ accepte aussi `littlefs.bin` pour mettre à jour l'interface.

## Depuis les sources (PlatformIO)

```sh
pio run -t upload              # robot, à la racine du dépôt
pio run -d controller -e esp32-s3-devkitc-1 -t upload  # télécommande DevKitC-1
pio run -d controller -e supermini -t upload           # télécommande S3 Super Mini
pio device monitor             # console série
```

Premier démarrage du robot : voir le [README](../README.md#interface-web) (point d'accès
`MecanumDuino-XXXX`, mode test série).

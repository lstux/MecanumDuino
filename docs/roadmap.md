# Feuille de route

## 0. Fait
- Repo restructuré, M3 hors des broches USB, PCA9685, mode test série, lidar identifié (YDLidar).
- Télémétrie ELRS : batterie (tension + % estimé).
- Wi-Fi (STA multi-réseaux / AP), interface web, API, WebSocket, mise à jour OTA.

## 1. Valider le matériel (mode test)
- Carte V2 : sens des 4 moteurs, PWM sur IN1/IN2, liaison ELRS sur 43/44 (prise « UART » débranchée),
  étalonnage batterie (IO1), pan/tilt sur GPIO 2/42.
- `enc` / `motor n v` / `drive` : sens des moteurs, attribution et sens des encodeurs.
- Encodeur M2 qui compte tout seul (GPIO11/10, câblage V1) : à revoir sur la V2.
- Harmoniser `CHANGE` / `RISING` sur les 4 encodeurs.

## 2. Cartographie de la radio
- Avec `crsf` en mode test : noter la voie de chaque molette, interrupteur et bouton.
- Centraliser les numéros de voie dans `config.h` (aujourd'hui en dur dans `main.cpp`).

## 3. Pan/tilt caméra (servos 6 et 7, GPIO 2 et 42)
- Molette = position absolue du servo (une molette reste où on la laisse).
- Zone morte, limitation de vitesse pour lisser, limites mécaniques par servo.
- Option : un bouton qui recentre.

## 4. Bras 6 axes (sorties PCA9685 0 à 5)

### Modes (interrupteur 3 positions)
| Mode | Véhicule | Bras |
|------|----------|------|
| CONDUITE | sticks comme aujourd'hui | figé, ou 1–2 axes sur les voies libres |
| CONDUITE + BRAS | sticks comme aujourd'hui | gaz → hauteur/portée, molette ou interrupteur → pince |
| BRAS | à l'arrêt (moteurs coupés) | 4 axes des sticks → 4 articulations, interrupteur « shift » → les 2 autres |

- **Commande en vitesse** sur les sticks qui reviennent au centre : déflexion = vitesse
  de l'articulation, au centre l'articulation garde sa position. Plus précis qu'une
  commande en position absolue, et pas de saut quand on change de mode.
- **Commande en position** seulement sur ce qui ne revient pas au centre (gaz, molettes).
  En mode CONDUITE + BRAS, il faut une reprise en douceur (« pick-up ») : l'axe ne suit
  la commande qu'une fois qu'elle a rejoint la position actuelle.
- **Mapping de départ en mode BRAS** (à ajuster selon la géométrie du bras) :
  - shift off : roll = base, pitch = épaule, gaz = coude, yaw = poignet tangage
  - shift on : roll = poignet rotation, pitch = pince
- **Table par articulation** : sortie PCA, min/max µs, position de repos, vitesse max en °/s, inversion.
- **Sécurité** :
  - au premier armement, le bras rejoint lentement la position de repos (sinon il saute) ;
  - sur failsafe, le bras se fige et les moteurs s'arrêtent ;
  - une position « repos/transport » est accessible depuis un bouton.
- **Plus tard, en option** : cinématique inverse (bouger la pince en X/Y/Z plutôt qu'articulation par articulation).

### Architecture
`input` (voies CRSF normalisées) → `modes` (machine à états) → `drive` / `arm` / `camera` → sorties.
Retour d'info : `telemetry` (radio) et `osd` (lunettes).

## 5. OSD Walksnail (UART2 : RX 40 / TX 39)
Le VTX attend un « contrôleur de vol » qui parle MSP :
1. **Écoute** : commande `vtx` en mode test pour voir ce que le VTX envoie au démarrage.
2. **Réponses MSP minimales** : `MSP_FC_VARIANT` (« BTFL »), `MSP_FC_VERSION`,
   `MSP_API_VERSION`, `MSP_STATUS` (le drapeau « armé » déclenche l'enregistrement DVR).
3. **MSP DisplayPort** (commande 182) : effacer l'écran, écrire du texte en (ligne, colonne),
   afficher. Contenu : batterie, LQ/RSSI, mode, armé, articulation sélectionnée,
   distance lidar devant.

## 6. Télémétrie complémentaire
- Trame CRSF « flight mode » (0x21) : afficher CONDUITE / BRAS / REPOS sur l'écran de la radio.

## 7. Lidar
- ~~Choisir un UART, porter le décodeur sur l'ESP32~~ : fait (UART0, `src/lidar.cpp` ; GPIO48 depuis la carte V2).
- Usage : distance devant dans l'OSD, puis freinage automatique près d'un obstacle.

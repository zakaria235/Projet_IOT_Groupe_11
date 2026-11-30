# ColdWatch — suivi de la chaîne du froid

## Objectif

Le programme fourni surveille l'état d'une porte et transmet à **Blynk** une température de chambre froide simulée, l'état de la porte et le niveau d'alerte. L'ESP32 pilote aussi une LED verte, une LED rouge et un buzzer.

## Contenu du projet

- `src/main.cpp` : firmware compilé par PlatformIO.
- `sketch/sketch.ino` : version Arduino IDE du programme.
- `platformio.ini` : configuration ESP32 et bibliothèques DHT et Blynk.
- `diagram.json` et `wokwi.toml` : schéma et configuration de la simulation VS Code/Wokwi.
- `cirkitFile.json`, `jsons/user_defined.json`, `images/` : fichiers de conception et composants Cirkit.
- `project.json` : métadonnées du projet.
- Le projet Cirkit `.ckt` est à côté du dossier du projet : `../Suivi champre froid v_final.ckt`.

## Fonctionnement du code fourni

La température affichée et envoyée à Blynk est **simulée par le programme** : elle commence à −4 °C, augmente de 0,2 °C par seconde quand la porte est ouverte et redescend vers −4 °C quand elle est fermée. Le DHT22 est initialisé dans le code, mais sa mesure n'est pas utilisée pour calculer cette température simulée.

Le contact de porte est lu sur GPIO27 (`INPUT_PULLUP`). Le code interprète HIGH comme porte fermée et LOW comme porte ouverte. Les sorties sont GPIO18 pour la LED verte, GPIO19 pour la LED rouge et GPIO26 pour le buzzer.

| Température simulée | Signal local | Valeur Blynk V2 |
| --- | --- | --- |
| Sous 6 °C | LED verte allumée | `NORMAL` |
| De 6 °C à moins de 8 °C | LED rouge fixe | `AVERTISSEMENT` |
| À partir de 8 °C | LED rouge clignotante et buzzer | `DANGER` |

## Données envoyées à Blynk

Le programme utilise le template Blynk défini par `BLYNK_TEMPLATE_ID` et `BLYNK_TEMPLATE_NAME`, puis se connecte avec `BLYNK_AUTH_TOKEN`. Dans Blynk Console, les datastreams du template doivent correspondre aux broches virtuelles suivantes :

| Broche virtuelle | Donnée | Type conseillé |
| --- | --- | --- |
| `V0` | Température simulée en °C | Numérique / Double |
| `V1` | `FERMEE` ou `OUVERTE` | String |
| `V2` | `NORMAL`, `AVERTISSEMENT` ou `DANGER` | String |

Associer ensuite ces datastreams à des widgets du tableau de bord Blynk, par exemple une jauge pour V0 et des indicateurs texte pour V1 et V2.

### Trajet des données

```mermaid
flowchart LR
    Porte["Contact simulé — GPIO27"] --> ESP["ESP32 dans Wokwi / VS Code"]
    ESP --> Sim["Calcul de température et état d'alerte"]
    Sim -->|"Wi-Fi + bibliothèque Blynk"| Cloud["Blynk Cloud"]
    Cloud --> V0["V0 — température"]
    Cloud --> V1["V1 — porte"]
    Cloud --> V2["V2 — alerte"]
    V0 --> App["Tableau de bord Blynk"]
    V1 --> App
    V2 --> App
```

`BlynkTimer` appelle l'envoi des données chaque seconde. `Blynk.virtualWrite` transmet V0, V1 et V2 par la bibliothèque Blynk via le Wi-Fi jusqu'à Blynk Cloud; les widgets du tableau de bord affichent les dernières valeurs reçues.

## Ouvrir et lancer dans VS Code

1. Installer les extensions **PlatformIO IDE** et **Wokwi for VS Code**.
2. Dans VS Code, choisir **File → Open Folder…** et ouvrir le dossier `ColdWatch`, celui qui contient `platformio.ini`.
3. Ouvrir `src/main.cpp` pour consulter le programme.
4. Dans PlatformIO, lancer **Build**. Cela crée le firmware attendu par `wokwi.toml` dans `.pio/build/esp32dev/`.
5. Ouvrir le schéma Wokwi du projet et lancer **Wokwi: Start Simulator** avec `Ctrl+Shift+P` ou le bouton de lecture. Le circuit simulé s'affiche dans l'éditeur Wokwi intégré à VS Code.
6. Ouvrir le moniteur série PlatformIO pour voir les messages du programme; la vitesse est **115200 bauds**.

## Connexion Wi-Fi

Le code fourni utilise `CirkitWifi` sans mot de passe, comme dans Cirkit. Pour lancer cette même simulation dans Wokwi depuis VS Code, remplacer le SSID dans le code par `Wokwi-GUEST` et laisser le mot de passe vide. Sur une carte ESP32 réelle, mettre le SSID et le mot de passe du réseau Wi-Fi utilisé. Dans les trois cas, l'ESP32 doit avoir accès à Internet pour se connecter à Blynk Cloud.

## Références

- [Démarrer Wokwi dans VS Code](https://docs.wokwi.com/vscode/getting-started)
- [PlatformIO dans VS Code](https://docs.platformio.org/en/latest/integration/ide/vscode.html)
- [Broches virtuelles Blynk](https://docs.blynk.io/en/blynk-library-firmware-api/virtual-pins)
- [Créer les datastreams Blynk](https://docs.blynk.io/en/getting-started/template-quick-setup/set-up-datastreams)

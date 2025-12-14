# R-Type Epitech Project - 2025

Un projet développé par:


[*Abdel-Wahid Maretheu*](https://github.com/0abdel)<br>
[*Eleejah Roudier*](https://github.com/eleejahroudier)<br>
[*Leon Haddad*](https://github.com/leonhaddad)<br>
[*Mike Mathieu*](https://github.com/mamat19)<br>
[*Sacha Vedovatti*](https://github.com/sacha-vedovatti)<br>

## Présentation

R-Type est une application client–serveur temps réel inspirée du shoot’em up éponyme. L’architecture est composée:
- d’un serveur « autoritaire » qui simule le jeu (ECS) et diffuse l’état à tous les clients,
- d’un client SDL2 qui envoie les entrées clavier et affiche l’état reçu.

La communication réseau est réalisée en **UDP** via **Asio (standalone)**, ce qui garantit la portabilité Windows/Linux sans dépendance à Winsock/POSIX côté code. Les paquets sont sérialisés en binaire (les traces d’outils/console peuvent les afficher en hexadécimal pour le debug).

### Serveur

- Simulation autoritaire (ECS) des joueurs, ennemis et projectiles; cadence interne ~60 FPS.
- Réseau en **UDP/Asio** non bloquant: réception des entrées, diffusion périodique d’instantanés d’état.
- Protocole binaire minimal:
	- Entrées client: id 0x06, champs « flags » + « timestamp » en big‑endian.
	- État de jeu: id 0x07, liste des entités (joueurs/ennemis/projectiles) sérialisées.

### Client

- Rendu **SDL2** (fenêtre, affichage simple), réseau **UDP/Asio** pour envoyer les entrées et recevoir l’état.
- Cross‑platform Windows/Linux. Chargement des assets (polices, sprites) depuis le dossier à côté de l’exécutable.
- Décodage des paquets binaires et mise à jour d’une représentation locale (registry) pour l’affichage.

## Prérequis

### Linux
- Outils de build: CMake (≥ 3.15), g++/clang++, Git, Ninja (optionnel)
- Paquets système requis pour les libs graphiques/son (SDL2 se compile depuis les sources mais utilise ces dépendances):

```bash
sudo apt update
sudo apt install -y \
	build-essential cmake git ninja-build \
	libx11-dev libxext-dev libxi-dev libxrandr-dev libxcursor-dev libxrender-dev libxss-dev \
	libgl1-mesa-dev libasound2-dev libpulse-dev libfreetype6-dev
```

### Windows
- Visual Studio 2022 (C++ Desktop), CMake, Git
- Ninja (optionnel mais recommandé pour des builds plus rapides)
- Ouvrir un « x64 Native Tools Command Prompt » ou laisser le script appeler vcvars (déjà géré par `install.bat`).

## Installation et compilation

Le projet inclut deux scripts pour configurer et compiler via CMake.

### Linux/macOS — `install.sh`

```bash
# Depuis la racine du dépôt
./install.sh                        # Configure + build (Release, générateur auto)
./install.sh -c Debug               # Build en Debug
./install.sh -g Ninja               # Force le générateur Ninja
./install.sh -t r-type_server       # Build uniquement la cible serveur
./install.sh --install dist         # Installe dans ./dist (cmake --install)
```

Options utiles:
- `-c, --config`: Release/Debug/RelWithDebInfo (défaut: Release)
- `-B, --build-dir`: dossier de build (défaut: build)
- `-g, --generator`: Ninja, "Unix Makefiles", etc.
- `-t, --target`: cible spécifique (ex: `r-type_server`, `r-type_client`)
- `-j, --jobs`: parallélisme (défaut: nproc)
- `--install <prefix>`: exécute `cmake --install` dans `<prefix>`

### Windows — `install.bat`

```bat
:: Depuis la racine du dépôt (double‑clic possible)
install.bat                         :: Configure + build (Release)
install.bat -c Debug                :: Build en Debug
install.bat -g Ninja                :: Force Ninja (si installé)
install.bat -t r-type_client        :: Build uniquement le client
install.bat --install dist          :: Installe dans .\dist
```

Notes Windows:
- Le script appelle automatiquement `vcvars64.bat` de Visual Studio 2022.
- Si Ninja n’est pas trouvé, le générateur « Visual Studio 17 2022 » sera utilisé.

## Cibles générées

Selon la présence de sources, CMake génère:
- `r-type_server` — serveur UDP (Asio)
- `r-type_client` — client SDL2 + Asio

Les dépendances tierces (Asio, SDL2) sont récupérées via CPM et construites automatiquement. Threads sont liés via `Threads::Threads`.

## Lancer le projet

### Serveur
Le serveur écoute par défaut sur le port 8080 (configuré dans `server/src/include/server.hpp`).

```bash
# Exemple (depuis le dossier de build)
./r-type_server
```

### Client
Le client se connecte à `127.0.0.1` et attend le port en argument.

```bash
# Exemple : connexion au serveur local sur 8080
./r-type_client 8080
```

## Dépannage

- TTF_OpenFont: "Couldn't open assets/.../font.ttf"
	- Cause fréquente: répertoire courant incorrect. Lancez l’exécutable depuis le répertoire courant ou assemblez des chemins absolus via `SDL_GetBasePath()`.
- `Resource temporarily unavailable` lors des lectures UDP
	- Normal en non‑bloquant (Asio would_block/try_again). Le code ignore ces cas et draine les datagrammes disponibles chaque frame.
- Asio introuvable en IDE
	- Lancez une configuration CMake (les includes Asio sont fournis par CPM), puis regénérez l’indexation.

## Architecture rapide

- Réseau: UDP via Asio (standalone), endpoints natifs cross‑platform
- ECS: joueurs, ennemis, projectiles; serveur autoritaire, snapshots binaires (id 0x07) et inputs (id 0x06, flags + timestamp big‑endian)
- Boucle serveur: tick ~60 FPS, réception non‑bloquante, envoi d’états à cadence régulière

## Documentation technique

- **Documentation Technique**: [Documenation technique](https://0abdel.github.io/Mirro_Rtype/)
- **Protocole RFC**: fichier "protocol.txt"

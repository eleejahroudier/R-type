# Documentation complète : fonctionnalités gameplay

Ce document décrit en détail les fonctionnalités gameplay présentes dans le dépôt, donne la liste des éléments (types de projectiles, types d'ennemis, niveaux, sons...), et fournit des recettes concrètes pour ajouter de nouvelles fonctionnalités côté client (affichage/UI) et côté serveur (logique, génération d'entités, update). Tout est en français et contient des chemins de fichiers précis pour aller éditer le code.

---

## Sommaire
- Vue d'ensemble rapide
- Sons (SFX & musique)
- Ennemis
- Projectiles
- Niveaux & arrière-plans (parallax)
- Score & persistance (SQLite)
- Liste des éléments actuellement présents
- Recettes : comment ajouter
  - Ajouter un sprite / nouvel ennemi (client)
  - Ajouter un type de projectile (client)
  - Génération et update côté serveur (ennemis / projectiles)

---

## Vue d'ensemble rapide

Le client est en C++ (C++20) avec SDL2 pour l'affichage et SDL_mixer pour l'audio. L'architecture utilise un registre ECS simple (`client/ecs/entity/registry.*`) contenant des composants pour `Player`, `Enemy`, `Projectile`, etc. Le serveur envoie des snapshots que le client décode (`client/ecs/system/decode/decode.system.cpp`).

Le rendu et l'UI sont gérés dans `client/src/graphical/` (fichiers : `graphical.hpp`, `graphical_audio.cpp`, `graphical_render.cpp`, `graphical_input.cpp`, `ui/`).

La persistance du meilleur score est réalisée via SQLite dans `client/src/graphical/score_db.*` et le fichier DB se trouve par défaut dans `db/best_score.db`.

---

## Sons (SFX & musique)

Fichiers clés
- `client/src/graphical/graphical_audio.cpp` : initialise SDL_mixer, charge et joue les sons et musiques.
- `client/src/graphical/graphical.hpp` : membres audio (Mix_Chunk*, Mix_Music*) et déclarations de fonctions (play/stop).

Points d'entrée / déclencheurs
- Tir (touche F) : `graphic::Game::get_inputs()` appelle `playShootSound()`.
- Touche X : `get_inputs()` appelle `playXSound()`.
- Mort d'un ennemi : le callback `ecs::entity::onEnemyRemoved` est assigné pour appeler `Game::playEnemyDeathSound()` lors de la suppression d'un ennemi.
- Entrée en jeu : `playBackgroundMusic()` est appelée quand on entre en état `InGame`.
- GameOver : lors de la réception du message `GAME_OVER:` le code appelle `stopBackgroundMusic()` puis `playGameOverSound()` avant d'afficher l'écran GameOver (voir `graphical_input.cpp`).

Changer un son
- Remplacer le fichier dans `client/assets/sound_effects/` puis mettre à jour le chemin dans `client/src/graphical/graphical_audio.cpp`.
- Recharger/relancer le client.

Notes
- La lecture de MP3 dépend de la configuration de SDL_mixer et des codecs disponibles.

---

## Ennemis

Où sont définis
- Composant : `client/ecs/components/enemy.component.hpp` (id, type, pos, PV, état, alive, etc.).
- Stockage : maps `ecs::entity::enemies` dans `client/ecs/entity/registry.hpp` / `registry.cpp`.

Décodage et cycle de vie
- `client/ecs/system/decode/decode.system.cpp` décode le snapshot serveur, met à jour ou crée des ennemis et supprime ceux absents.
- Lors d'une suppression, `registry.removeEnemy(id)` est appelée — ce qui déclenche `onEnemyRemoved` s'il est défini.

Rendu
- `client/ecs/entity/registry.cpp` contient la logique pour charger/associer la texture d'un ennemi selon `Enemy::type` et dessiner les frames.
- `client/src/graphical/graphical_render.cpp` appelle les fonctions de rendu du registre.

Ajouter un nouveau type d'ennemi (recette rapide côté client)
1. Ajouter l'asset sprite : déposer l'image(s) dans `client/assets/sprites/ennemies/` (ou dossier choisi).
2. Si vous avez besoin d'une nouvelle valeur d'énumération pour le type d'ennemi, ajoutez-la dans le fichier composant `enemy.component.hpp` (par ex. EnemyType::MEGA_SHIP).
3. Mettre à jour `registry.cpp` :
   - Dans la fonction qui crée/assigne la texture pour un `Enemy::type`, ajouter le cas pour charger le nouveau sprite avec `Game::loadTexture` ou `getTexture`.
   - S'il y a des animations particulières, ajouter la logique d'index/frame.
4. Rebuilder : compiler le client. L'ennemi apparaîtra si le serveur envoie un ennemi avec ce nouveau type.

---

## Projectiles

Où sont définis
- Composant : `client/ecs/components/projectile.component.hpp` (type, shooterId, pos, vitesse, durée de vie, etc.).
- Stockage : `ecs::entity::projectiles` dans le registre.

Rendu
- `ecs::entity::renderProjectiles` (ou équivalent) contient la logique de dessin selon `ProjectileType`.

Ajouter un nouveau type de projectile (client)
1. Déposer l'asset (sprite/animation) dans `client/assets/sprites/projectiles/`.
2. Ajouter une nouvelle valeur dans l'énum `ProjectileType` dans `projectile.component.hpp`.
3. Mettre à jour la fonction de rendu (`renderProjectiles`) pour gérer la nouvelle valeur (choisir la texture, taille, blending, rotation si besoin).
4. (Optionnel) Ajouter un son de tir dans `graphical_audio.cpp` et appeler `playShootSound()` ou un nouveau `playSpecialShoot()` lors de l'action correspondante.

Note : comme pour les ennemis, le serveur doit envoyer la création du projectile (ou le valider) pour qu'il existe en jeu client-side.

---

## Niveaux & arrière-plans (Parallax)

Fichiers clés
- `client/src/graphical/graphical.hpp` : gestion des `ParallaxLayer`, `initParallax()`, `updateParallax()`, `renderParallax()`.
- `client/src/graphical/graphical_init.cpp` : sélection des assets de background selon le niveau.

Ajouter un niveau / nouveau thème de fond (client)
1. Placer les images de fond dans `client/assets/backgrounds/<nom_niveau>/`.
2. Ajouter l'entrée et les vitesses de défilement dans la configuration de `initParallax()` ou la table qui mappe level->assets.
3. Si le changement de niveau est piloté par le serveur, s'assurer que le champ `player.level` (ou équivalent) est décodé et que `Game::changeBackgroundLevel(level)` est appelé.

---

## Score & persistance (SQLite)

Implémentation
- Helpers : `client/src/graphical/score_db.hpp` et `score_db.cpp` exposent :
  - `int db_get_best_score(const char* dbPath)`
  - `bool db_update_best_score_if_better(const char* dbPath, int score)`
- Chemin par défaut : `db/best_score.db` (repo root).
- Par simplicité, la DB est ouverte/fermée à chaque accès. La lecture utilise un callback C (`score_select_callback`) — pas de lambda par demande.

GameOver
- Dans `client/src/graphical/graphical_input.cpp`, lors de la réception de `GAME_OVER:` :
  1. On calcule `playerScore` (recherche par `_playerName` ou fallback max XP).
  2. `db_update_best_score_if_better("db/best_score.db", playerScore)` est appelée.
  3. On récupère le meilleur avec `db_get_best_score(...)` et on met à jour le GameOver UI via `_uiCtrl.setGameOverMessage(renderer, message)`.
  4. On arrête la musique `stopBackgroundMusic()` et on joue le SFX GameOver `playGameOverSound()`.

---

## Recettes détaillées — ajouter une feature (pas-à-pas)

1) Ajouter un nouveau sprite / type d'ennemi (client-side)

 - But : afficher correctement un nouvel ennemi envoyé par le serveur.

Étapes :
 a) Assets
   - Ajouter les images (ou atlas) dans `client/assets/sprites/ennemies/<nom>/`.
   - Respecter le naming et la résolution souhaitée.

 b) Composants
   - Si nécessaire, ajouter une nouvelle valeur dans l'énum `EnemyType` (dans `client/ecs/components/enemy.component.hpp`).

 c) Registre / création de sprite
   - Ouvrir `client/ecs/entity/registry.cpp` et localiser la logique qui crée/associe la texture d'un `Enemy::type`.
   - Ajouter le cas qui charge la texture via `Game::getTexture()` ou `Game::loadTexture()` (ou une fonction utilitaire existante).
   - Si l'ennemi a des frames d'animation, initialiser les indices et la vitesse d'animation.

 d) Décodage
   - Si le serveur envoie un champ `type` pour l'ennemi, le client n'a probablement pas besoin de changer le décodeur ; il mettra à jour le composant et `registry` utilisera la nouvelle valeur.

 e) Tester
   - Recompiler le client, lancer une partie locale et faire générer l'ennemi depuis le serveur (ou simuler via fixtures de snapshot si vous avez un outil de test).

2) Ajouter un type de projectile

 a) Assets
   - Déposer le sprite dans `client/assets/sprites/projectiles/`.

 b) Composant
   - Ajouter une nouvelle valeur dans `ProjectileType` (`client/ecs/components/projectile.component.hpp`).

 c) Rendu
   - Mettre à jour `ecs::entity::renderProjectiles` pour gérer la nouvelle valeur : sélectionner la texture, taille, blending.

 d) Son
   - (Optionnel) ajouter un SFX dans `graphical_audio.cpp` et jouer lors de l'action.

 e) Serveur
   - Le serveur doit créer/autoriser la création du projectile (voir recette serveur ci-dessous).


3) Côté serveur — détails techniques et guide d'implémentation

Cette section explique précisément où modifier le serveur pour ajouter des ennemis, projectiles, et comment la sérialisation / update fonctionnent.

Fichiers et fonctions clés
- Boucle d'update principale : `server/src/network/server_game.cpp`
  - `ServerBase::updateGameLogic()` : la boucle de tick qui appelle `integrateInputs()`, `enemySystem.update(...)`, `ecs::systems::projectile::updateProjectiles(...)`, les contrôles de collisions et `sendBinaryGameState()`.
  - `ServerBase::integrateInputs()` : applique les inputs des joueurs et appelle `ecs::systems::projectile::applyPlayerProjectileInputs(...)` pour générer des projectiles côté serveur.
  - `ServerBase::cleanupDeadEntities()` : supprime ennemis non vivants et projectiles inactifs.

- Système d'ennemis : `server/ecs/system/enemy/`
  - `enemy.system.hpp` / `enemy.system.cpp` : la classe `EnemySystem` expose `update(...)`, `setConfig(...)`, `setDifficultyLevel(...)` et plusieurs fonctions de spawn (`spawnWave`, `spawnTurrets`, `spawnBoss`, ...).
  - `enemy.spawn.cpp` contient des exemples de spawn (création d'un `ecs::components::Enemy`, assignation d'un `entityId` via `ecs::generateUniqueId()`, réglage de `type`, `posX`, `posY`, `health`, etc.).

- Système de projectiles : `server/ecs/system/projectile/`
  - Fonctions importantes : `spawnSimpleProjectile(...)`, `spawnLaser(...)`, `updateProjectiles(...)`, `applyPlayerProjectileInputs(...)`, `enemyAutoFire(...)`, `checkProjectileEnemyCollisions(...)`, `checkEnemyProjectilePlayerCollisions(...)`.

- Sérialisation / envoi aux clients : `server/src/network/server.cpp`
  - `ServerBase::serializeGameStateBinary()` et `serializeProjectilesBinary(...)` construisent le paquet binaire envoyé aux clients (format décrit dans les commentaires de code). Quand un ennemi est marqué non-alive, il ne sera plus inclus ; le client supprime alors le sprite correspondant.

- Génération d'ID : `server/ecs/entities/entities.hpp`
  - `ecs::generateUniqueId()` retourne un `uint32_t` unique pour chaque entité créée (ennemi, projectile, joueur).

Recette pas-à-pas : ajouter un type d'ennemi côté serveur
1. Définir le comportement/spécifications
   - Choisir `type` (uint8) non utilisé, health désiré, pattern de mouvement, fréquence de tir.

2. Code de spawn
   - Ouvrir `server/ecs/system/enemy/enemy.spawn.cpp` et ajouter une nouvelle fonction (ex : `spawnMegaShip(...)`) ou modifier un `spawnX` existant pour instancier un `ecs::components::Enemy` :
     - `enemy.entityId = ecs::generateUniqueId();`
     - `enemy.type = <nouveau_type_id>;`
     - régler `posX/posY`, `health`, `speed`, `fire_cd`, `alive = true`.
   - Insérer l'ennemi dans la map `enemies.emplace(enemy.entityId, enemy);`.

3. Exposer le spawn via `EnemySystem::update` ou un scheduler
   - `EnemySystem::update(...)` est appelé depuis `ServerBase::updateGameLogic()` ; vous pouvez appeler votre `spawnMegaShip(...)` selon un timer, une condition de difficulté, ou un trigger.

4. S'assurer que le packet binaire envoie `enemy.type`
   - `serializeGameStateBinary()` inclut `packet.push_back(enemy.type);` — le client utilisera cette valeur pour choisir le sprite/animation.

5. Tester
   - Lancer le serveur, vérifier dans les logs (`[DEBUG] sendBinaryGameState`) que le nouvel ennemi apparaît. Lancer le client et vérifier le rendu.

Recette pas-à-pas : ajouter un type de projectile côté serveur
1. Choisir/ajouter le type
   - Définir la valeur `type` utilisée dans le paquet (uint8).

2. Créer le projectile
   - Utiliser `ecs::systems::projectile::spawnSimpleProjectile(...)` ou `spawnLaser(...)` depuis :
     - `applyPlayerProjectileInputs(...)` (lorsque le joueur tire),
     - `enemyAutoFire(...)` ou la logique de l'ennemi (ex : dans `EnemySystem::updateX`) pour tirs ennemis.
   - Passer `shooterId` pour savoir qui a tiré.

3. Mettre à jour la sérialisation
   - `serializeProjectilesBinary(...)` lit les projectiles actifs et ajoute `owner`, `type`, `shooterId`, `posX`, `posY`, `velX`, `velY`, `remainingLifeMs` dans le paquet.

4. Tester
   - Vérifier que les projectiles sont envoyés (`[DEBUG] State counts` log) et que le client les affiche.

Collisions et suppression
- Les fonctions `checkProjectileEnemyCollisions(...)` et `checkEnemyProjectilePlayerCollisions(...)` mettent à jour `enemy.health`, `player.health`, et marquent `projectile.active = false` ou `enemy.alive = false` selon le cas.
- `ServerBase::cleanupDeadEntities()` retire les ennemis non vivants de la map et purge les projectiles inactifs.

---

## Inventaire des assets et fichiers importants

Ce document répertorie les ennemis, projectiles, sons, niveaux, sprites et fichiers de logique utiles pour modifier/étendre le jeu. Les chemins sont relatifs à la racine du dépôt.

### Résumé rapide
- Ennemis (types serveur implémentés) : 6 
- Projectiles : 5 types  
- Niveaux : 8
- Sons identifiés : 5+ (SFX et musiques courtes)

---

## Ennemis (server-side)
Les spawn/gestion se trouvent côté serveur sous `server/ecs/system/enemy/`.

- Types d'ennemis gérés (spawn functions) :
  - `spawnWave` (type 2) — vague de drones
  - `spawnWaveSnake` (type 3) — vague en formation "snake"
  - `spawnTurrets` (type 4) — tourelles fixes
  - `spawnTanks` (type 5) — tanks lourds
  - `spawnCarrier` (type 6) — transporteurs
  - `spawnBoss` (type 7) — boss

Fichiers pertinents :
- `server/ecs/system/enemy/enemy.spawn.cpp` — fonctions de spawn
- `server/ecs/system/enemy/enemy.system.hpp` / `.cpp` — logique d'update et d'invocation des spawns

## Projectiles
- Types côté serveur :
  - Simple projectile (spawnSimpleProjectile)
  - Laser (spawnLaser)

Fichiers pertinents :
- `server/ecs/system/projectile/` — spawn/update/collisions côté serveur
- `client/ecs/system/projectile/` — rendu et mapping sprite côté client

## Sprites ennemis (client)
Répertoire : `client/assets/Ennemis_Player/ennemis/`

Fichiers trouvés (exemples) :
- `client/assets/Ennemis_Player/ennemis/Wall_of_Flesh_2_2.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_1.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_2.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_3.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_4.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_5.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_6.png`
- `client/assets/Ennemis_Player/ennemis/ennemy_7.png`


## Projectiles / Missiles (client)
Répertoire principal : `client/assets/Sprite_element/PNG/Sprites/Missile/`

Types pris en charge (noms de dossier/fichiers) :
- `Missile_1` (frames flying + explosion)
- `Missile_2` (frames flying + explosion)
- `Missile_3` (frames flying + explosion)
- `Missile_4` (frames flying)

Exemples de fichiers :
- `client/assets/Sprite_element/PNG/Sprites/Missile/Missile_1_flying_000.png`

## Backgrounds / Niveaux
Répertoire : `client/assets/backgrounds/`

Thèmes / dossiers trouvés (exemples) :
- `green_planet_sky/` (layer1..layer3)
- `lvlmars/` (layer1..layer3)
- `lvlsand/`
- `lvlnavy/`
- `lvlice/`
- `lvlvolcanic/`

Chaque dossier contient plusieurs calques (`layer1.png`, `layer2.png`, `layer3.png`) utilisés pour le scrolling.

## Sons (SFX et musiques courtes)
Répertoire : `client/assets/sound_effects/`

Fichiers :
- `client/assets/sound_effects/enemy_death_3.mp3`  — SFX mort ennemi
- `client/assets/sound_effects/player_shoot/alien-ray-gun-90345.mp3` — tir joueur (type A)
- `client/assets/sound_effects/player_shoot/player_shot_3.mp3` — tir joueur (type B / X)
- `client/assets/sound_effects/game_original_sound/8-bit-game-over-sound-effect-331435.mp3` — GameOver SFX
- `client/assets/sound_effects/game_original_sound/game-8-bit-short-328396.mp3` — courte boucle musique

Fichiers de code liés :
- `client/src/graphical/graphical_audio.cpp` — chargement et play des Mix_Chunk / Mix_Music
- `client/src/graphical/graphical.hpp` — déclarations des méthodes audio (play/stop)

## Boss(es)
- Asset boss : `client/assets/Ennemis_Player/ennemis/Wall_of_Flesh_2_2.png` (apparait comme un boss visuel)
- Serveur : `spawnBoss` dans `server/ecs/system/enemy/enemy.spawn.cpp` (type 7)

## Fichiers code-clé pour modifications

- Client UI / GameOver :
  - `client/src/graphical/graphical_input.cpp` — point où GAME_OVER est géré (affichage Score/Best, arrêt musique, play SFX)
  - `client/src/graphical/ui/` — contrôles UI et templates (GameOver rendering)

- Client audio / DB :
  - `client/src/graphical/graphical_audio.cpp` / `.hpp` — init/close audio, fonctions play/stop
  - `client/src/graphical/score_db.cpp` / `.hpp` — fonctions `db_get_best_score` / `db_update_best_score_if_better`

- Server spawn / logique :
  - `server/src/network/server_game.cpp` — boucle principale et updateGameLogic()
  - `server/ecs/system/enemy/` — spawn/update des ennemis
  - `server/ecs/system/projectile/` — spawn/update des projectiles

## Conseils rapides pour éditer / ajouter
- Ajouter un nouvel ennemi côté serveur :
  1. Ajouter une fonction `spawnNewEnemyType(...)` dans `server/ecs/system/enemy/enemy.spawn.cpp`.
  2. Assigner un type numérique unique et sérialiser ce type dans les snapshots (`serializeGameStateBinary`).
  3. Côté client, mapper ce type vers un sprite (ajouter fichier image dans `client/assets/Ennemis_Player/ennemis/` et mettre à jour le mapping dans `client/ecs/system/enemy` ou `projectile` selon l'implémentation).

- Ajouter un SFX :
  1. Copier le fichier audio dans `client/assets/sound_effects/<...>`.
  2. Charger le fichier dans `graphical_audio.cpp` et exposer une méthode `playXxx()`.
  3. Appeler `playXxx()` au bon endroit (p.ex. sur la suppression d'une entité, collision, ou dans `graphical_input.cpp`).


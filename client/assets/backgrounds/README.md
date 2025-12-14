# Background Assets Structure

Ce fichier explique l'organisation des assets de fond d'écran pour les différents niveaux du jeu.

## Structure par niveau

### Niveau 1 - Espace de base
- `layer1.png` - Couche arrière (vitesse 0.2x)
- `layer2.png` - Couche moyenne (vitesse 0.5x)  
- `layer3.png` - Couche avant (vitesse 1.0x)

### Niveau 2 - Planète verte
- `green_planet_sky/green1.png` - Couche arrière
- `green_planet_sky/green2.png` - Couche moyenne
- `green_planet_sky/green3.png` - Couche avant

### Niveau 3 - Planète sablonneuse
- `lvlsand/sand_planet_sky.png` - Couche arrière
- `lvlsand/sand_planet_midground.png` - Couche moyenne
- `lvlsand/sand_planet_foreground.png` - Couche avant

### Niveau 4 - Planète glacée
- `lvlice/ice_planet_sky.png` - Couche arrière
- `lvlice/ice_planet_midground.png` - Couche moyenne
- `lvlice/ice_planet_foreground.png` - Couche avant

### Niveau 5 - Planète volcanique
- `lvlvolcanic/volcanic_planet_sky.png` - Couche arrière
- `lvlvolcanic/volcanic_planet_midground.png` - Couche moyenne
- `lvlvolcanic/volcanic_planet_foreground.png` - Couche avant

### Niveau 6 - Planète Mars
- `lvlmars/mars_planet_sky.png` - Couche arrière
- `lvlmars/mars_planet_midground.png` - Couche moyenne
- `lvlmars/mars_planet_foreground.png` - Couche avant

### Niveau 7 - Planète Navy
- `lvlnavy/navy_planet_sky.png` - Couche arrière
- `lvlnavy/navy_planet_midground.png` - Couche moyenne
- `lvlnavy/navy_planet_foreground.png` - Couche avant

### Niveau 8 - Planète Navy (réutilisée)
- `lvlnavy/navy_planet_sky.png` - Couche arrière
- `lvlnavy/navy_planet_midground.png` - Couche moyenne
- `lvlnavy/navy_planet_foreground.png` - Couche avant

## Notes importantes

1. Chaque niveau nécessite 3 couches pour l'effet parallax
2. Les couches suivent la nomenclature : `_sky` (arrière), `_midground` (milieu), `_foreground` (avant)
3. Les vitesses de défilement sont : 0.2x, 0.5x, 1.0x (arrière vers avant)
4. Le changement de fond se déclenche automatiquement quand un joueur atteint le niveau correspondant
5. Les fonds se répètent en boucle horizontalement

## Correspondance niveaux/thèmes
- **Niveau 1** : Espace de base
- **Niveau 2** : Planète verte
- **Niveau 3** : Planète sablonneuse/désert
- **Niveau 4** : Planète glacée
- **Niveau 5** : Planète volcanique
- **Niveau 6** : Planète Mars
- **Niveau 7** : Planète Navy
- **Niveau 8** : Planète Navy (boss final)

## Format
- Format : PNG
- Structure des dossiers : `lvl[theme]/[theme]_planet_[layer].png`
- Les fichiers .DS_Store sont ignorés automatiquement
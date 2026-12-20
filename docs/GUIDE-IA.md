# Guide pour une IA qui reprend BLACK MERIDIAN

Ce guide s'adresse à ChatGPT, Codex, Claude ou toute autre IA à qui le propriétaire, Julien, demande de modifier le jeu. Lire aussi [AGENTS.md](../AGENTS.md), [SPEC.md](../SPEC.md) et [DECISIONS.md](../DECISIONS.md). En cas de doute, ces fichiers priment sur ce guide.

## 1. Le projet en deux minutes

FPS solo homebrew pour **Xbox 360 RGH/JTAG sous Aurora**, avec une version PC Linux du même code. Tout est original ou CC0 : modèles, textures, sons, musique sont générés par des scripts Python du dépôt.

- Dépôt : `https://github.com/julienots/BlackMeridian`
- Branche de travail actuelle : `salon-pouvoirs-0.4` (base 0.4.7, évolution 0.4.8 sur `feature/black-meridian-047`). Créer sa propre branche à partir d'elle.
- Contenu : salon d'escouade, 10 modes (Mêlée, Équipes, Élimination, 3 Duos, Mini Royale, Pouvoirs, Éléments, Domination, Stand, Exploration), 4 cartes, 12 armes, grenades, roquettes, 5 pouvoirs, ravitaillement, bots avec navigation, musique.

## 2. Carte du code

| Fichier | Rôle |
|---|---|
| `src/field.hpp` | Toutes les structures : `Game`, `Rival` (bot), `Weapon`, `Look`, `Missile`, `Pickup`, enums `Mode`, `Screen`, `Power`, `Supply`. |
| `src/play.cpp` | Boucle de jeu (`tick`, `update`), menus et salon, mouvement, pouvoirs, armes, projectiles, explosions, ravitaillement, tout l'affichage 3D et le HUD (`draw`, `drawLobby`). Table `looks` : comportement et rendu de chaque arme. |
| `src/match.cpp` | Règles des modes, bots (`ai`), apparitions, tirs du joueur sur les bots, Domination, Mini Royale. |
| `src/field.cpp` | Chargement de `assets/field.bin`, matrices, caméra. |
| `src/sound.cpp`, `src/sound.hpp` | Mixeur 48 voix, `play()`, fonds sonores `ambience()`, musique `music()`. L'enum `Sound` suit l'ordre de `scripts/art/compile.py`. |
| `src/pc.cpp`, `src/gl.cpp` | Plateforme PC : SDL2, OpenGL, clavier et souris, relectures et captures (`--duration`, `--lobby`, `--weapons`, `--match`…). |
| `src/xbox.cpp`, `src/xenos.cpp` | Plateforme Xbox : xsdk, rendu Xenos, manette, journal. |
| `scripts/art/compile.py` | Construit `field.bin` : textures, triangles, obstacles, navigation, armes, sons. |
| `scripts/art/yard.py`, `front.py`, `polar.py`, `town.py` | Les quatre cartes : Quai 07, Ligne de Cendre, Crête polaire, Vieux Port (192 × 264 m, bâtiments où l'on entre). Chaque obstacle physique est un tuple `(x, z, largeur, profondeur, hauteur)`. |
| `scripts/art/armory.py`, `arsenal.py`, `operator_mesh.py` | Armes, bras, soldats, grenades, ravitaillement, explosions. |
| `scripts/art/navigation.py` | Grille de navigation d'un mètre pour les bots, et écriture des armes depuis `assets/weapons.json`. |
| `scripts/audio/foley.py`, `powers.py`, `arsenal.py`, `music.py` | Génération de tous les sons et de la musique. |
| `assets/weapons.json` | Valeurs des 12 armes (cadence, dégâts, recul…). |
| `tests/*.cpp`, `tests/tools_test.py` | Tests CTest : stand, armes, bots (100 parties), salon, pouvoirs, grenades, ravitaillement, son. |

## 3. Règles à respecter

1. **Un seul code pour PC et Xbox**, en C++17. Pas de bibliothèque nouvelle côté console. Pas d'allocation dynamique pendant une partie : tableaux de taille fixe.
2. **Budgets par image** (SPEC.md) : 150 000 triangles soumis et 800 appels de dessin au maximum. Les relectures échouent au-delà. La vue la plus chargée est déjà à 149 349 triangles : tout ajout de décor doit être compensé.
3. **Modèles 2, 3, 4 et 30 à 35** : leur éclairage est précalculé dans `assets/review.ao` par Blender (`scripts/blender/bake_review.py`). Ne pas modifier leur géométrie sans relancer ce calcul, sinon la compilation casse. Pour une nouvelle arme, utiliser un numéro de modèle libre (voir `arsenal.py`).
4. **Enums** `Mode`, `Screen`, `Sound` : toujours ajouter en fin, jamais insérer au milieu. Pour un son, ajouter aussi son nom dans `compile.py` et son niveau dans le tableau `level` de `sound.cpp`.
5. **Format Xbox big-endian** : `compile.py` écrit les deux versions, ne pas écrire de binaire à la main.
6. **Ressources** : uniquement créations originales ou CC0, provenance notée dans `CREDITS.md`. Après modification d'un fichier d'`assets/`, mettre à jour sa ligne dans `assets/SHA256SUMS`.
7. **Décisions** : expliquer chaque choix technique dans `DECISIONS.md`. Captures uniquement issues du moteur.
8. **Ne jamais pousser** de dossier `.deps/`, `build/`, d'exécutable ou de ZIP.

## 4. Compiler et tester

```sh
sudo apt-get install build-essential cmake ninja-build git libsdl2-dev libgl-dev libgl1-mesa-dri python3-pil python3-numpy python3-scipy glslang-tools
scripts/build.sh pc          # compile, construit les assets et lance CTest
cd build/pc
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 ./meridian --weapons   # 25 captures armes-XX.bmp
```

Autres captures : `--lobby` (salon, pouvoirs, mouvement), `--match`, `--front`, `--polar`, `--patrol`, `--arsenal`, `--review`. Pousser une branche déclenche la CI GitHub, qui refait les tests PC et produit le ZIP Xbox `BlackMeridian-J3-Temoin.zip`. Seul Julien valide sur la vraie console.

## 5. Livrer

Une branche par sujet, des commits en français qui disent ce qui change, une PR avec captures et fin du journal CTest. Indiquer les fichiers partagés touchés (`play.cpp`, `field.hpp`, `compile.py`).

## 6. Prompt prêt à coller dans ChatGPT

```text
Tu reprends le jeu BLACK MERIDIAN (FPS homebrew Xbox 360 + PC Linux, C++17).
Dépôt : https://github.com/julienots/BlackMeridian, branche salon-pouvoirs-0.4.
Lis d'abord docs/GUIDE-IA.md, AGENTS.md, SPEC.md et DECISIONS.md et respecte leurs règles :
même code PC et Xbox, pas d'allocation en partie, 150 000 triangles et 800 appels par image,
ne pas toucher aux modèles 2, 3, 4 et 30-35, enums complétés en fin, ressources originales ou CC0,
SHA256SUMS et DECISIONS.md à jour.
Ce que je veux : [DÉCRIRE LA MODIFICATION].
Travaille sur une nouvelle branche, ajoute ou adapte les tests CTest, lance scripts/build.sh pc,
fournis des captures du moteur (--lobby, --weapons ou une nouvelle option) et ouvre une PR
qui résume les changements et les limites restantes.
```

## 7. Feuille de route : des cartes plus grandes et des bâtiments où l'on entre

Demande de Julien : de nouvelles cartes, plus grandes, plus remplies, avec des bâtiments dans lesquels on peut entrer. Voici ce que le moteur impose et l'ordre conseillé.

### Où on en est

- **Fait en 0.4.2** : 600 obstacles par carte, cartes jusqu'à 256 × 352 m (demi-largeur 128 écrite dans les données), 65 000 cellules de navigation, plafonds décrits par carte (`roofs` dans yard.py, front.py, polar.py, lus par `Arena::roof`). Premier bâtiment ouvert : la capitainerie du Quai 07 (`office` dans yard.py), à prendre comme modèle (murs fins, portes de 1,4 m centrées sur un mètre entier, appuis de fenêtre franchissables, plafond dans `roofs`).
- **Reste à faire** :
  - Index spatial des obstacles par cases de 16 m avant de dépasser 300 obstacles environ, sinon collisions et lignes de vue deviennent coûteuses sur Xbox.
  - Linteaux : les tirs passent au-dessus des appuis de fenêtre jusqu'au toit. Ajouter si besoin des obstacles « suspendus » (avec une hauteur de bas) au format.
  - Étages : le joueur peut déjà monter des marches de 0,3 m ; les bots ont besoin d'une grille par étage reliée aux escaliers.
  - Budget : simplifier le décor lointain par lots de 16 m avant d'ajouter beaucoup de bâtiments, ne pas dessiner les intérieurs vus de loin.

### Ordre conseillé

1. Fait : format, limites, plafonds en données.
2. Fait : la capitainerie à deux pièces sur le Quai 07.
3. Simplification du lointain pour regagner au moins 30 000 triangles par image.
4. Fait en 0.4.3 : Vieux Port, 192 × 264 m, quinze bâtiments ouverts (town.py). Suite possible : une carte de 256 × 256 m : village ou zone industrielle avec une dizaine de bâtiments ouverts, rues, cours et toits accessibles par échelle (escalade jusqu'à 2,7 m déjà en place).
5. Étages et escaliers pour le joueur, puis pour les bots.

Chaque étape doit garder la CI verte et le budget de 150 000 triangles respecté sur les relectures.

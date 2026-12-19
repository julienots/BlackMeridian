**Crête polaire et Domination** • Version solo pour Xbox 360 RGH/JTAG sous Aurora. La validation sur Xbox physique reste à faire.

### Démarrage rapide

1. Dans le menu initial, appuyer sur **↑ ←** pour choisir **Crête polaire**. Appuyer sur **↓** pour revenir à la ligne Mode.
2. Depuis Mêlée, **← ← ← A** lance **Domination**. Pour visiter la station sans adversaires, **← A** lance Exploration.
3. En partie, utiliser **Start** pour afficher le plan, **← / →** ou **Y** pour changer d’arme. **Start** puis **B** ramène au menu. **Back** quitte le jeu.

La nouvelle enceinte mesure 96 × 132 m, soit 2,25 fois la superficie de chacune des deux précédentes avant déduction des obstacles. Des galeries couvertes bordent les laboratoires. Les numéros, les antennes et les paraboles servent de repères. Le radar et la zone de Mini Royale sont adaptés au terrain. Le jeu compte trois cartes et huit modes. Le stand et l’inspection restent au quai.

En **Domination**, deux équipes de trois se disputent A, B et C sur chacune des cartes. Entrer dans le cercle avec une ligne de vue sur son centre. Tenir trois secondes pour prendre un point neutre, six secondes pour retourner un point adverse. La présence des deux équipes suspend le décompte du point. Chaque drapeau contrôlé et non contesté rapporte un point toutes les deux secondes. L’équipe qui atteint 60 points ou qui mène à 120 secondes gagne.

### Mise à jour USB

Télécharger **BlackMeridian-J3-Temoin.zip**. Sauvegarder l’ancienne installation en dehors du dossier scanné, puis copier le nouveau dossier **BlackMeridian** complet dans **Games** sur la clé FAT32. Les anciens assets sont incompatibles. Les archives de sources et le ZIP de tests sont réservés au développement et à la consultation.

Dans le gestionnaire de fichiers d’Aurora, ouvrir `Usb0:\Games\BlackMeridian\default.xex` en adaptant le numéro de la clé. Pour la bibliothèque, scanner son dossier Games avec une profondeur de 2. Régler la sortie en 720p si possible.

### Captures et limites

Dans le ZIP de tests, les images PC 01 à 06 proviennent de caméras placées en Exploration. Les images 07 à 11 montrent le menu, la capture, la suite du combat, le plan et le score. Les montagnes sont un panorama. Le sol de jeu reste plat, les bâtiments sont fermés et les échelles sont décoratives. Le jeu est en cours de développement. Pas de réseau.

### Vérifications

[Build GitHub Actions et journaux](https://github.com/julienots/BlackMeridian/actions/runs/50482196243) • [Code](https://github.com/julienots/BlackMeridian/tree/05bb5bc2d8a75ffa4c1dc75a976c8b34c7cbed50) • [Dix contrôles sur console](https://github.com/julienots/BlackMeridian/blob/05bb5bc2d8a75ffa4c1dc75a976c8b34c7cbed50/QA-J3.md#contrôle-console-réservé-au-propriétaire)

Ces extraits concernent le paquet compilé par GitHub Actions. Le contrôle FAT32 utilise une image disque temporaire. Xenia Canary a utilisé le mode de secours VdSwap sous Vulkan logiciel, sans son, avec un fichier xenia.txt ajouté uniquement dans la copie d’essai. L’initialisation vidéo normale échoue dans l’émulateur et l’analyseur signale trois instructions ignorées. La cadence sur ce banc de test ne permet pas de déduire celle de la console. L’essai couvre Domination sur Crête polaire jusqu’au classement. Le fichier partie.txt contient le journal du titre.

```text
$ scripts/build.sh pc
4: Control arena 0: 12 matches, 987 points, 53160 ticks
4: Control arena 1: 12 matches, 839 points, 44400 ticks
4: Control arena 2: 12 matches, 1053 points, 54840 ticks
100% tests passed, 0 tests failed out of 12
Total Test time (real) =  12.01 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=82055340, 54 pages verified
XEX2 PowerPC BE, title=424D3030, entry=82055340, 54 pages verified
Rejected truncation and damaged header/payload
6958b788e587d07d72211d9187c7bffed821836cbf0aa37035dbefd284430d4a  BlackMeridian/default.xex
a147ea3306a16dd54bba055ee38989c3eb93c26e2b6b7938e71adabaac80a0a2  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=82055340, 54 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source 05bb5bc2d8a75ffa4c1dc75a976c8b34c7cbed50
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.wvn3FHag4l/usb.img: 18 files, 249828/322606 clusters
$ bash build/polar/ci-test controle
log: cache:\default.log
log: named after \Device\Harddisk0\Partition1\default.xex
log: no net_log.txt beside the .xex, so not over the network
BLACK MERIDIAN J3 0.3.6.0
Output 1280x720 wide=1 interlaced=0
display: the LUT autofill didn't finish: 0xC00000B5
FAIL: xsdk_present_open 0xC00000B5
Xenia test: VdSwap only, no hardware scanout
Loading game:/assets/
Meshes: 411316 triangles, 478 batches
XamInputGetState port 1: 0x00000000
J3: first frame queued
Screen=1 mode=7 review=0 shots=0 quit=0 gun=0 x=0 z=0 map=2
Screen=2 mode=7 review=0 shots=0 quit=0 gun=0 x=-36 z=5 map=2
Screen=1 mode=7 review=0 shots=0 quit=0 gun=0 x=-36 z=5 map=2
FPS 9 draws 256 tris 96336 flips 0 missed 0
FPS 9 draws 284 tris 107945 flips 0 missed 0
Screen=3 mode=7 review=0 shots=9 quit=0 gun=0 x=0 z=44 map=2
Screen=3 mode=7 review=0 shots=9 quit=1 gun=0 x=0 z=44 map=2
Xenia frames=882
exit: status 0
```

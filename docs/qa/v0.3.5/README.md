**Deux cartes et sept modes hors ligne pour Xbox 360 RGH/JTAG sous Aurora.** La validation sur Xbox physique reste à faire.

### Jouer dans les tranchées

1. Au lancement, appuyer sur **↑** puis **→** pour passer de Quai 07 XL à **Ligne de Cendre**. Le décor du menu change.
2. Appuyer sur **↓** pour revenir à Mode. Depuis Mêlée, **trois pressions sur →** donnent 3 Duos, **quatre pressions sur →** donnent Mini Royale. Pour visiter la carte sans adversaires, appuyer une fois sur **←** depuis Mêlée.
3. Appuyer sur **A**. En partie, utiliser **Start** pour afficher le plan, **← / →** ou **Y** pour changer d’arme. **Start** puis **B** ramène au menu. **Back** quitte le jeu.

Les boyaux en bois traversent les talus et les abris. Les deux itinéraires de flanc passent par les ruines. Une deuxième ambiance de lumière, de la cendre animée et des colonnes de fumée dans le ciel distinguent le front du port.

- **3 Duos** oppose trois équipes de deux. Le joueur et un bot en bleu affrontent les rouges et les dorés. Vingt éliminations pour gagner ou meilleur score à la fin des deux minutes. Tir allié désactivé.
- **Mini Royale** oppose le joueur à six bots. Une vie par participant. Rejoindre la zone orange sur le radar avant sa fermeture. Les caisses indiquées par une croix verte donnent 40 PV au premier combattant qui les rejoint avec 100 PV ou moins. Les deux modes sont disponibles sur les deux cartes.

### Mise à jour USB

Télécharger **BlackMeridian-J3-Temoin.zip**. Sur PC, sauvegarder l’ancienne installation en dehors du dossier scanné, puis copier le nouveau dossier **BlackMeridian** complet dans **Games** sur la clé FAT32. Les anciens assets sont incompatibles. Les archives de sources et le ZIP de tests ne contiennent pas le jeu à installer.

Dans le gestionnaire de fichiers d’Aurora, ouvrir `Usb0:\Games\BlackMeridian\default.xex` en adaptant le numéro de la clé. Pour la bibliothèque, scanner son dossier Games avec une profondeur de 2. Régler la sortie en 720p si possible.

### Captures et limites

Dans le ZIP de tests, les images PC 01 à 06 proviennent de caméras placées en Exploration. Les images 07 à 13 illustrent les commandes, les modes et la récupération d’une caisse. Le sol jouable est à hauteur constante, les crêtes restent infranchissables, la fumée du panorama est fixe. Le jeu reste un prototype J3. Aucun réseau ni parachutage.

### Vérifications

[Build GitHub Actions et journaux](https://github.com/julienots/BlackMeridian/actions/runs/50407017361) • [Code](https://github.com/julienots/BlackMeridian/tree/b63b8d8e9c47ac10cae4b3e7e963ad9600ff0d83) • [Dix contrôles sur console](https://github.com/julienots/BlackMeridian/blob/b63b8d8e9c47ac10cae4b3e7e963ad9600ff0d83/QA-J3.md#contrôle-console-réservé-au-propriétaire)

Ces extraits concernent le paquet compilé par GitHub Actions. Le contrôle FAT32 utilise une image disque temporaire. Xenia Canary a utilisé le mode de secours VdSwap sous Vulkan logiciel, sans son, avec un fichier xenia.txt ajouté uniquement dans la copie d’essai. L’initialisation vidéo normale échoue dans l’émulateur et l’analyseur signale trois instructions ignorées. La cadence sur ce banc de test ne permet pas de déduire celle de la console. L’essai couvre le lancement de 3 Duos, le tir, la pause, le retour au menu puis Mini Royale jusqu’au classement. Le fichier partie.txt contient le journal du titre.

```text
$ scripts/build.sh pc
4: Arena 0 mode 5: 25 matches, longest 7200 ticks (seed 1)
4: Arena 0 mode 6: 25 matches, longest 3120 ticks (seed 18)
4: Arena 1 mode 5: 25 matches, longest 7200 ticks (seed 1)
4: Arena 1 mode 6: 25 matches, longest 3060 ticks (seed 2)
100% tests passed, 0 tests failed out of 11
Total Test time (real) =   9.87 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=82053458, 41 pages verified
XEX2 PowerPC BE, title=424D3030, entry=82053458, 41 pages verified
Rejected truncation and damaged header/payload
35ece5eb189841bbe069ac018c1d81a92bbb365b654d64650a3c3a0f750f05df  BlackMeridian/default.xex
8cadf117fe5afb3239ba8a92f33c1931909085c776208f7a9965ee67b156f5d7  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=82053458, 41 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source b63b8d8e9c47ac10cae4b3e7e963ad9600ff0d83
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.7v72XLYxNU/usb.img: 18 files, 200482/258078 clusters
$ bash build/front/ci-test bataille
display: the LUT autofill didn't finish: 0xC00000B5
FAIL: xsdk_present_open 0xC00000B5
Xenia test: VdSwap only, no hardware scanout
Loading game:/assets/
Meshes: 325488 triangles, 365 batches
XamInputGetState port 1: 0x00000000
J3: first frame queued
Screen=1 mode=5 review=0 shots=0 quit=0 gun=0 x=0 z=0 front=1
Screen=2 mode=5 review=0 shots=8 quit=0 gun=0 x=0 z=0 front=1
Screen=0 mode=5 review=0 shots=8 quit=0 gun=0 x=0 z=0 front=1
Screen=1 mode=6 review=0 shots=0 quit=0 gun=0 x=-2 z=-21 front=1
Screen=2 mode=6 review=0 shots=0 quit=0 gun=0 x=-2 z=-9 front=1
Screen=1 mode=6 review=0 shots=0 quit=0 gun=0 x=-2 z=-9 front=1
FPS 6 draws 271 tris 114693 flips 0 missed 0
Screen=3 mode=6 review=0 shots=0 quit=0 gun=0 x=-2 z=-9 front=1
Screen=3 mode=6 review=0 shots=0 quit=1 gun=0 x=-2 z=-9 front=1
Xenia frames=549
exit: status 0
```

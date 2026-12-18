**Quai 07 XL • Xbox 360 RGH/JTAG sous Aurora**
L’enceinte mesure maintenant 64 × 88 mètres. Le centre du combat reste familier. Quatre nouveaux secteurs entourent les conteneurs. La surface délimitée a plus que quadruplé avant déduction des obstacles.

### Visiter la carte

Depuis **Mêlée**, appuyer une fois sur **←** puis sur **A** pour ouvrir **Exploration**, sans bots ni chrono. En partant du centre, les cuves sont à gauche, le triage à droite, la halle devant et le poste électrique derrière. **Start** affiche le plan orienté au nord. Le repère jaune indique où vous êtes et dans quelle direction vous regardez. Un second appui reprend le jeu.

La mêlée, les équipes 3 contre 3 et l’élimination se déroulent sur le quai agrandi. **Haut / bas** sélectionne une ligne au menu et **gauche / droite** change sa valeur. En jeu, **← / →** ou **Y** change d’arme. Pour revenir au menu, utiliser **Start** puis **B**. Le bouton **Back** quitte le jeu.

### Installer la mise à jour

1. Télécharger **BlackMeridian-J3-Temoin.zip**. Les archives « Source code » et le ZIP de tests ne servent pas à lancer le jeu.
2. Sur PC, sauvegarder l’ancienne installation en dehors du dossier scanné, puis copier le nouveau dossier **BlackMeridian** complet dans **Games** sur la clé FAT32. Les anciens assets et le nouvel exécutable sont incompatibles.
3. Choisir 720p si disponible. Dans le gestionnaire de fichiers d’Aurora, ouvrir `Usb0:\Games\BlackMeridian\default.xex`. Si la clé utilise un autre numéro, sélectionner le volume correspondant. Pour la bibliothèque, scanner son dossier Games avec une profondeur de 2.
4. Si le jeu revient au tableau de bord, conserver default.log et préciser le moment du retour.

### Captures et limites

Le ZIP de tests contient six vues du moteur PC en Exploration, le plan et des captures de Xenia. Les caméras PC sont placées pour montrer les quatre zones. Des parcours au stick vérifient séparément les accès. Les collisions des cuves restent rectangulaires et les wagons sont fixes. Cette version de travail solo reste au jalon J3. La validation de la scène témoin et celle sur Xbox physique restent à faire.

### Vérifications

[Build GitHub Actions et journaux](https://github.com/julienots/BlackMeridian/actions/runs/50395601229) • [Code de cette version](https://github.com/julienots/BlackMeridian/tree/af0f606f6b8bd16826eaf4511340ec47bcee4c82) • [Checklist console](https://github.com/julienots/BlackMeridian/blob/af0f606f6b8bd16826eaf4511340ec47bcee4c82/QA-J3.md#contrôle-console-réservé-au-propriétaire)

Les extraits suivants concernent le paquet compilé par GitHub Actions. Le contrôle FAT32 utilise une image disque temporaire. Xenia Canary sous Vulkan a utilisé le mode de secours VdSwap, sans son, avec un fichier xenia.txt ajouté uniquement dans la copie d’essai. L’initialisation vidéo normale échoue dans l’émulateur et l’analyseur signale trois instructions ignorées. Aucune mesure de fluidité sur console. Le fichier partie.txt contient le journal du titre.

```text
$ scripts/build.sh pc
4: FFA: 100 matches without drawing, 6 bots each, 4 duplicate seeds, hash=caa4e52e
100% tests passed, 0 tests failed out of 10
Total Test time (real) =  13.62 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=8204FC88, 39 pages verified
XEX2 PowerPC BE, title=424D3030, entry=8204FC88, 39 pages verified
Rejected truncation and damaged header/payload
a2048f27b7a5be73db9a843eb0ecebdb59eb39335d3fe73394fc4a88c82f66bf  BlackMeridian/default.xex
bb4302efc932c9ce05b43d995bb8f7fb6e41992fecedfbc9e284fbd886cba5c2  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=8204FC88, 39 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source af0f606f6b8bd16826eaf4511340ec47bcee4c82
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.QvUHkQRmGD/usb.img: 18 files, 153040/258078 clusters
$ bash build/xl/ci-test scouting
Output 1280x720 wide=1 interlaced=0
display: the LUT autofill didn't finish: 0xC00000B5
FAIL: xsdk_present_open 0xC00000B5
Xenia test: VdSwap only, no hardware scanout
Loading game:/assets/
Meshes: 204604 triangles, 190 batches
XamInputGetState port 1: 0x00000000
J3: first frame queued
Screen=1 mode=4 review=0 shots=0 quit=0 gun=0 x=0 z=0
Screen=2 mode=4 review=0 shots=0 quit=0 gun=0 x=26 z=0
Screen=1 mode=4 review=0 shots=0 quit=0 gun=0 x=26 z=0
Screen=1 mode=4 review=0 shots=0 quit=1 gun=0 x=26 z=0
Xenia frames=143
exit: status 0
```

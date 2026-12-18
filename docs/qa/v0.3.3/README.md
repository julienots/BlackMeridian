**Version solo pour Xbox 360 RGH/JTAG sous Aurora.** La validation sur Xbox physique reste à faire. Les modes proposés se jouent hors ligne contre des bots.

### Installer la mise à jour

1. Télécharger **BlackMeridian-J3-Temoin.zip** parmi les fichiers de cette version. Les archives « Source code » sont réservées au développement.
2. Sur PC, extraire le dossier **BlackMeridian**. Sauvegarder l’ancienne installation et copier le nouveau dossier complet dans **Games** sur la clé FAT32. Les données de la 0.3.2 sont incompatibles avec le nouvel exécutable.
3. Choisir 720p si disponible. Dans le gestionnaire de fichiers d’Aurora, ouvrir `Usb0:\Games\BlackMeridian\default.xex`. Si le volume porte un autre nom, le sélectionner dans la liste. En cas de retour immédiat, conserver le fichier default.log.
4. Sur le menu, appuyer sur **haut ou bas** pour choisir la ligne et **gauche ou droite** pour modifier le mode, l’arme de départ, le niveau des bots ou la langue. **A** lance la partie depuis chaque ligne. **Start** met en pause et **Back** quitte le jeu.

### Ce qui change

- Quai 07 agrandi à environ 31 × 43 m avec passages latéraux, pompes, nouveaux abris et radar recalibré.
- Mêlée à sept, **équipes 3 contre 3**, **élimination à une vie** et stand. Repères bleus au-dessus des alliés et aucun dégât entre équipiers en équipe.
- Aperçu 3D de chaque arme. En jeu, croix gauche ou droite pour l’arme précédente ou suivante. Y reste disponible. LT vise, RT tire et X recharge.
- Trois sons de tir distincts, mécanique, réflexions et limiteur. Matières du gant et de l’arme retravaillées, reflet de lunette à la hanche.
- **BlackMeridian-Tests-0.3.3.zip** contient les images de l’émulateur, six vues PC de la scène témoin, le journal et un extrait de neuf secondes provenant du mixeur PC. Les essais Xenia sont sans audio.

Le rendu reste en développement. Les mouvements, les mains et les reflets présentent encore des simplifications. La campagne et le réseau ne sont pas inclus.

### Contrôles de la distribution

[Journal GitHub Actions](https://github.com/julienots/BlackMeridian/actions/runs/50380749449) du commit 83f4867. Le paquet Xbox est l’artefact de la compilation GitHub, vérifié après téléchargement.

```text
$ scripts/build.sh pc
4: Mode 1: 20 matches, 100 first deaths, 238541 bot ticks outside old bounds
4: Mode 2: 20 matches, 29 first deaths, 14565 bot ticks outside old bounds
4: D-pad menu, loadout, pause, teams, friendly fire, last survivor and new routes checked
4: FFA: 100 matches without drawing, 6 bots each, 4 duplicate seeds, hash=353a8081
4: Bot kills=6126, limit reached=54, timer=46, ticks=490577, longest <0.3m=37 ticks (limit 180)
100% tests passed, 0 tests failed out of 9
Total Test time (real) =   9.56 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=8204E340, 94 pages verified
XEX2 PowerPC BE, title=424D3030, entry=8204E340, 94 pages verified
Rejected truncation and damaged header/payload
da8fd0d701339572e44bd93caf8f3ec7210a2dab79f185c3926b8d971fb121e2  BlackMeridian/default.xex
18e9e946d5ccecd064b1ddde6a1d1e4d3372c281d4f958aec9881eebfd03859d  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=8204E340, 94 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source 83f4867299fb8cd771cdd5d9990637004ef04baa
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.0WKOYc1ivO/usb.img: 18 files, 147058/258078 clusters
```

Sous Xenia Canary, la présentation matérielle échoue avec 0xC00000B5. Le mode de test VdSwap est activé dans une copie séparée, avec Vulkan logiciel et le son désactivé. Les FPS des captures ne mesurent pas la console. Laisser le fichier xenia.txt hors de la clé USB.

```text
$ touch xenia.txt
$ xenia_canary --storage_root="$PWD/test" --gpu=vulkan --apu=nop --discord=false --headless=true --async_shader_compilation=false --readback_resolve=full --hid=keyboard --keyboard_mode=1 --keybind_a=H --keybind_dpad_right=J --keybind_dpad_down=V --keybind_dpad_left=G --fullscreen=true "$PWD/default.xex"
$ tail -n 10 test/cache/default.log
J3: first frame queued
Screen=1 mode=1 review=0 shots=0 quit=0 gun=1
Screen=2 mode=1 review=0 shots=21 quit=0 gun=2
Screen=1 mode=1 review=0 shots=21 quit=0 gun=2
FPS 5 draws 153 tris 99652 flips 0 missed 0
FPS 7 draws 160 tris 108010 flips 0 missed 0
Screen=3 mode=1 review=0 shots=21 quit=0 gun=2
Screen=3 mode=1 review=0 shots=21 quit=1 gun=2
Xenia frames=845
exit: status 0
```

Le test utilise les touches J et V pour les directions, H pour A, E pour RT, X pour Start et Z pour Back. Le mode 1 est le 3 contre 3. Gun 1 correspond au Silex, gun 2 à l’Isobar. Screen 1 indique la partie, 2 la pause et 3 le classement. Après la sortie normale du titre, le banc de test ferme le processus de l’émulateur resté ouvert.

Les vues pc-est et pc-ouest proviennent du stand. Les six images pc-temoin sont les captures de l’option --review. L’extrait Armes.wav a été produit séparément avec le mixeur PC et les échantillons de la version 0.3.3. Les commandes et la liste de vérification console figurent dans README.md et QA-J3.md du ZIP du jeu.

**Version de test J3 pour Xbox 360 RGH/JTAG sous Aurora.** La validation sur Xbox physique reste à faire. Le titre fonctionne hors Xbox Live.

### Télécharger et jouer sur clé USB

1. Télécharger **BlackMeridian-J3-Temoin.zip** dans les fichiers ci-dessous. Les liens *Source code* sont destinés aux développeurs.
2. Extraire l’archive et copier le dossier **BlackMeridian** entier dans **Games** sur une clé FAT32 reconnue par Aurora. Garder les deux fichiers du dossier **assets**.
3. Choisir 720p si disponible. Depuis le gestionnaire de fichiers d’Aurora, lancer `Usb0:\Games\BlackMeridian\default.xex` en utilisant le nom réel du volume. Pour la bibliothèque, ajouter `Usb0:\Games\` avec une profondeur de 2 et relancer l’analyse.
4. Appuyer sur A pour la mêlée contre six bots. X au menu choisit le stand. LT vise, RT tire, X recharge, Y change d’arme. Start met en pause et Back quitte.

Le chargement est visible avant la lecture des données et la mise à l’échelle tient compte du format du téléviseur. En cas de retour immédiat, conserver `default.log` près du jeu et relever la résolution utilisée.

La version contient le Quai 07, trois armes, la mêlée, le stand et la scène d’inspection. La campagne et le réseau restent à développer. Le rendu et les performances sur Xbox restent à évaluer.

### Contrôles de la distribution

[Journal GitHub Actions](https://github.com/julienots/BlackMeridian/actions/runs/50329092082) du commit cbd3314. Le ZIP du jeu est l’artefact Xbox inchangé de cette compilation. Les captures et les journaux sont séparés dans **BlackMeridian-Tests-0.3.2.zip**.

```text
$ scripts/build.sh pc
4: FFA: 100 matches without drawing, 6 bots each, 4 duplicate seeds, hash=4e521687
100% tests passed, 0 tests failed out of 8
Total Test time (real) =   5.66 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=8204C5A8, 41 pages verified
XEX2 PowerPC BE, title=424D3030, entry=8204C5A8, 41 pages verified
Rejected truncation and damaged header/payload
974a5d8c5c59b2375ca8f5d5c9501d07ce72567fd3ea700f8270edaa572e35f3  BlackMeridian/default.xex
100093bcbf27cb10bf5accab70fbeb2c955e205c641508f4eb6c46fcb3ccc989  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=8204C5A8, 41 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source cbd3314b2170bb9e77f6b7eb5e0fab04b233da51
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.BikyYozkKr/usb.img: 18 files, 123200/258078 clusters
```

Xenia Canary a utilisé une copie avec le fichier de test xenia.txt, Vulkan logiciel et le son désactivé. L’initialisation vidéo normale y échoue avec 0xC00000B5. Le chemin VdSwap est réservé à cet essai. Les captures ne mesurent pas la fluidité sur console. Le fichier xenia.txt ne fait pas partie du ZIP et ne doit pas être ajouté sur la clé.

```text
$ touch xenia.txt
$ xenia_canary --storage_root="$PWD/test" --gpu=vulkan --apu=nop --discord=false --headless=true --async_shader_compilation=false --readback_resolve=full --hid=keyboard --keyboard_mode=1 --keybind_a=H --fullscreen=true "$PWD/default.xex"
$ tail -n 8 test/cache/default.log
Screen=1 match=1 review=0 shots=0 quit=0
Screen=2 match=1 review=0 shots=9 quit=0
Screen=1 match=1 review=0 shots=9 quit=0
FPS 5 draws 154 tris 126094 flips 0 missed 0
Screen=3 match=1 review=0 shots=9 quit=0
Screen=3 match=1 review=0 shots=9 quit=1
Xenia frames=407
exit: status 0
```

Screen=1 désigne la partie, 2 la pause et 3 le classement. Le titre a quitté sur Back. Le banc de test a ensuite fermé le processus de l’émulateur resté ouvert (code hôte 143).

La capture missing.png et le journal fichier-manquant.txt proviennent d’un essai séparé avec une copie volontairement privée de field.bin. Le code 1 est l’erreur attendue dans cette copie.

**Grand front • Mise à jour solo pour Xbox 360 RGH/JTAG sous Aurora**

- **6 armes.** Ressac 8 à pompe avec neuf plombs et recharge cartouche par cartouche, Bastion 75 à bande, Delta 3 à rafales de trois, Fracture 06, Silex 9 et Isobar 12.
- **11 bots.** Équipes et Domination en 6 contre 6. Mêlée, Élimination et Mini Royale à douze. Le mode 3 Duos garde six participants.
- **Deux cartes quatre fois plus grandes en superficie.** Ligne de Cendre et Quai 07 XL passent de 64 × 88 à 128 × 176 m, avant déduction des obstacles. Crête polaire reste à 96 × 132 m. Les épaves sont des couverts fixes.
- **Rendu et son.** Pièces mobiles, douilles, tirs retravaillés à partir des enregistrements existants et niveau de détail réduit à distance. Les mains, les ruines et les reflets restent à améliorer. L’endurance de deux heures et la validation physique sont en attente.

### Installation sur clé USB

Télécharger **BlackMeridian-J3-Temoin.zip** dans les fichiers de cette version. Sauvegarder l’ancienne version hors du chemin scanné, puis extraire le dossier complet dans `Usb0:\Games\BlackMeridian\`. Garder **default.xex** et **assets** ensemble. Les anciennes données sont incompatibles. Scanner `Usb0:\Games\` dans Aurora avec une profondeur de 2 ou plus, ou lancer directement **default.xex**. Utiliser de préférence la sortie 720p.

### Essai rapide

Depuis le premier menu, faire **↑ → ↓ →** pour jouer en équipe sur Ligne de Cendre. Faire **↓ ← A** pour démarrer avec le Delta. En partie, **←** passe au Bastion puis au Ressac. **X** recharge, **RT** tire et interrompt la recharge du Ressac si une cartouche est disponible. **Start** affiche le plan, **Start puis B** revient au menu.

L’archive **BlackMeridian-Tests-0.3.7.zip** contient les images du moteur et les journaux. Les vues PC 01 à 06 proviennent de caméras placées en exploration, les vues 07 à 09 du menu. Les fichiers Xenia-*.png viennent du XEX de cette version. Les fichiers Quai-* et Quai.txt documentent un second essai sous Xenia avec une compilation locale distincte.

Les quatre vues PC-Domination proviennent d’une séquence automatisée en partie. Le replay --patrol effectue une poussée vers B sur Ligne de Cendre, vise, tire et change deux fois d’arme. Le maximum relevé sur les 26 vues en CI est de 149 063 triangles et 625 appels. D’autres angles peuvent coûter davantage.

### Vérifications

[Build GitHub Actions et journaux](https://github.com/julienots/BlackMeridian/actions/runs/50484480824) • [Code](https://github.com/julienots/BlackMeridian/tree/68983045de2ae01694204b999acee033c118b015) • [Dix contrôles sur console](https://github.com/julienots/BlackMeridian/blob/68983045de2ae01694204b999acee033c118b015/QA-J3.md#contrôle-console-réservé-au-propriétaire)

Le contrôle FAT32 utilise une image disque temporaire. Sur les 100 mêlées simulées de la CI, le chronomètre a tranché chaque partie. Les quatre graines rejouées sur un même build donnent les mêmes résultats. L’empreinte des parties diffère entre la compilation Linux locale et celle de GitHub. Le déterminisme entre machines reste à établir.

Les extraits ci-dessous concernent le paquet de GitHub Actions. Xenia Canary a utilisé le mode de secours VdSwap sous Vulkan logiciel, sans son, avec un fichier xenia.txt ajouté uniquement dans la copie d’essai. L’initialisation vidéo normale échoue dans l’émulateur et l’analyseur signale trois instructions ignorées. La cadence sur ce banc de test ne permet pas de déduire celle de la console. L’essai couvre Équipes sur Ligne de Cendre jusqu’au classement. Le fichier partie.txt contient le journal du titre.

```text
$ scripts/build.sh pc
4: Pump: single-shell reload interrupted by trigger
4: Arsenal: 3-round burst, interruption, belt capacity, magazine memory, buckshot and ejection checked
4: FFA: 100 matches without drawing, 11 bots each, 4 duplicate seeds, hash=20091645
4: Bot kills=5704, limit reached=0, timer=100, ticks=540000, longest <0.3m=37 ticks (limit 180)
100% tests passed, 0 tests failed out of 14
Total Test time (real) =  27.88 sec
$ scripts/build.sh xbox
xenia_scan: 3 instructions Xenia skips; Xenia results through these functions are unreliable
XEX2 PowerPC BE, title=424D3030, entry=82056580, 85 pages verified
XEX2 PowerPC BE, title=424D3030, entry=82056580, 85 pages verified
Rejected truncation and damaged header/payload
153cf5a6d282618bf3517b4bc39417ef6915396e8c6c95d8e952ee771643d3fd  BlackMeridian/default.xex
bd24044412bbbd474a90d0734aac8739a638e6ea95310db76c1826e00e768086  BlackMeridian-J3-Temoin.zip
$ scripts/check_usb.sh
XEX2 PowerPC BE, title=424D3030, entry=82056580, 85 pages verified
FAT32: 13 files identical, Games/BlackMeridian, source 68983045de2ae01694204b999acee033c118b015
fsck.fat 4.2 (2021-01-31)
/tmp/tmp.eN1g7utAKc/usb.img: 18 files, 325324/387134 clusters
$ bash build/large/ci-test bataille
log: named after \Device\Harddisk0\Partition1\default.xex
log: no net_log.txt beside the .xex, so not over the network
BLACK MERIDIAN J3 0.3.7.0
Output 1280x720 wide=1 interlaced=0
display: the LUT autofill didn't finish: 0xC00000B5
FAIL: xsdk_present_open 0xC00000B5
Xenia test: VdSwap only, no hardware scanout
Loading game:/assets/
Meshes: 802748 triangles, 1671 batches
XamInputGetState port 1: 0x00000000
J3: first frame queued
Screen=1 mode=1 review=0 shots=0 quit=0 gun=5 x=0 z=0 map=1
Screen=2 mode=1 review=0 shots=8 quit=0 gun=3 x=0 z=0 map=1
Screen=1 mode=1 review=0 shots=8 quit=0 gun=3 x=0 z=0 map=1
FPS 3 draws 493 tris 121706 flips 0 missed 0
FPS 3 draws 493 tris 121676 flips 0 missed 0
Screen=3 mode=1 review=0 shots=8 quit=0 gun=3 x=19 z=97 map=1
FPS 9 draws 295 tris 120912 flips 0 missed 0
Screen=3 mode=1 review=0 shots=8 quit=1 gun=3 x=19 z=97 map=1
Xenia frames=916
exit: status 0
```

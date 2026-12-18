# BLACK MERIDIAN • J2

Stand de tir 3D du Quai 07 pour Xbox 360 RGH/JTAG sous Aurora. La validation sur console appartient au propriétaire. L'exécutable homebrew est non signé. Utiliser uniquement une console déjà préparée, hors Xbox Live.

## Installer le ZIP

1. Extraire **BlackMeridian-J2.zip** sur PC. Garder ensemble `BlackMeridian/default.xex`, `BlackMeridian/assets/`, les notices et le manifeste.
2. Copier tout le dossier sur un support lisible par Aurora, par exemple `Usb0:\Games\BlackMeridian\` ou `Hdd1:\Games\BlackMeridian\`. En FTP sur le réseau local, quitter le titre avant de transférer en binaire dans `/Hdd1/Games/BlackMeridian/`. Ne pas écraser un dossier existant sans sauvegarde.
3. Dans les réglages de contenu d'Aurora, ajouter le chemin `Hdd1:\Games\` ou `Usb0:\Games\` en utilisant le nom réel du volume. Choisir une profondeur d'au moins 2, puis rescanner. On peut aussi lancer directement `default.xex` depuis le gestionnaire de fichiers d'Aurora.
4. Utiliser la manette du port 1. Le titre n'a besoin d'aucune connexion.

## Partie de 60 secondes

Toucher les silhouettes avant la fin. Un impact au corps rapporte 100 points, à la tête 200. Les cibles se redressent après deux secondes. Les chargeurs de réserve sont illimités. Le record est conservé jusqu'à la fermeture. Le stand possède une carabine et sept cibles. Les adversaires, les missions et le réseau ne sont pas inclus.

| Manette | PC | Action |
|---|---|---|
| A | Entrée ou Espace | Démarrer, reprendre, rejouer ou sauter en partie |
| Sticks gauche et droit | ZQSD ou WASD, flèches et souris | Se déplacer et regarder |
| LT, RT | Boutons droit, gauche de la souris | Viser, tirer |
| X | R | Recharger |
| Clic gauche maintenu en avançant | Maj gauche | Sprinter |
| B | Ctrl gauche | S'accroupir, glisser en sprint ou revenir au menu depuis la pause |
| Start | P | Pause et reprise |
| Y | F | Langue depuis les menus |
| Back | Échap | Quitter |

Voir les dix contrôles matériels dans QA-J2.md. Seul le propriétaire peut valider la Xbox.

## Version PC Linux x86-64

Extraire BlackMeridian-J2-PC-Linux.zip. Sur un bureau Linux avec SDL2, OpenGL et un pilote graphique, entrer dans BlackMeridian puis lancer `sh jouer.sh`. Si le support ne permet pas l'exécution, recopier le dossier sur le disque Linux et utiliser `chmod +x meridian`. Le jeu utilise une fenêtre de 1280 × 720. Pour reproduire les captures sur Mesa dans un dossier accessible en écriture, lancer `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 sh jouer.sh --replay`. Cette option écrit six fichiers quai-*.bmp et trois fichiers menu-*.bmp.

## Recompiler depuis les sources

Sur Linux, utiliser les paquets de la section Dependencies de .github/workflows/build.yml. Depuis la racine d'un dépôt Git, lancer successivement `scripts/build.sh pc`, `python3 scripts/package_pc.py`, `scripts/build.sh toolchain` puis `scripts/build.sh xbox`. L'archive des sources contient aussi les scripts d'assets. En cas d'extraction sans historique Git, utiliser le bundle joint par la livraison ou initialiser un dépôt et créer un commit local pour le manifeste. La première compilation télécharge xsdk et les sources de la chaîne. Le paquet Xbox contient le XEX2 produit par le convertisseur xsdk, les assets big-endian et les licences. Ne jamais mélanger les fichiers PC et Xbox.

## Dépannage

Si le jeu est absent de la bibliothèque, contrôler profondeur, volume et absence de double dossier. L'identifiant local est 424D3030. En cas de retour immédiat, lire `default.log` près du XEX sur un support inscriptible. Une erreur de palette indique un fichier manquant, modifié ou issu de la version PC. Recopier l'archive entière. En cas de blocage, conserver la dernière ligne et le code d'erreur avant de relancer. Une sortie normale par Back devrait se terminer par `exit: status 0`. La mention « first frame queued » indique une soumission à l'affichage, elle ne suffit pas à valider l'image.

Vérifier la présence de assets/field.bin et assets/theme.bin. Une erreur xsdk_present_open indique que la présentation vidéo n'a pas démarré. Xenia peut échouer pendant l'initialisation de la LUT. En cas de retour au tableau de bord, relever le modèle, le mode vidéo et les dernières lignes du journal. Un rendu hors écran ne confirme pas le fonctionnement de la sortie vidéo.

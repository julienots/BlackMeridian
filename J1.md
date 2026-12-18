# BLACK MERIDIAN • J1

Visite 3D du Quai 07 pour Xbox 360 RGH/JTAG sous Aurora. La validation sur console appartient au propriétaire. L'exécutable homebrew est non signé. Utiliser uniquement une console déjà préparée, hors Xbox Live.

## Installer le ZIP

1. Extraire **BlackMeridian-J1.zip** sur PC. Garder ensemble `BlackMeridian/default.xex`, `BlackMeridian/assets/`, les notices et le manifeste.
2. Copier tout le dossier sur un support lisible par Aurora, par exemple `Usb0:\Games\BlackMeridian\` ou `Hdd1:\Games\BlackMeridian\`. En FTP sur le réseau local, quitter le titre avant de transférer en binaire dans `/Hdd1/Games/BlackMeridian/`. Ne pas écraser un dossier existant sans sauvegarde.
3. Dans les réglages de contenu d'Aurora, ajouter le chemin `Hdd1:\Games\` ou `Usb0:\Games\` en utilisant le nom réel du volume. Choisir une profondeur d'au moins 2, puis rescanner. On peut aussi lancer directement `default.xex` depuis le gestionnaire de fichiers d'Aurora.
4. Utiliser la manette du port 1. Le titre n'a besoin d'aucune connexion.

## Visite libre

Les sticks déplacent la caméra et orientent le regard. Back quitte le titre. PC avec SDL2 et OpenGL, utiliser ZQSD ou WASD, la souris et Échap. La visite libre traverse les obstacles.

## Dépannage

Si le jeu est absent de la bibliothèque, contrôler profondeur, volume et absence de double dossier. L'identifiant local est 424D3030. En cas de retour immédiat, lire `default.log` près du XEX sur un support inscriptible. Une erreur de palette indique un fichier manquant, modifié ou issu de la version PC. Recopier l'archive entière. En cas de blocage, conserver la dernière ligne et le code d'erreur avant de relancer. Une sortie normale par Back devrait se terminer par `exit: status 0`. La mention « first frame queued » indique une soumission à l'affichage, elle ne suffit pas à valider l'image.
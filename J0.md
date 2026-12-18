# BLACK MERIDIAN • J0

Diagnostic de démarrage et de manette pour Xbox 360 RGH/JTAG sous Aurora. Cet écran 2D précède le gameplay. La validation sur console appartient au propriétaire. L'exécutable homebrew est non signé. Utiliser uniquement une console déjà préparée, hors Xbox Live.

## Installer le ZIP

1. Extraire **BlackMeridian-J0.zip** sur PC. Garder ensemble `BlackMeridian/default.xex`, `BlackMeridian/assets/theme.bin`, les notices et le manifeste.
2. Copier tout le dossier sur un support lisible par Aurora, par exemple `Usb0:\Games\BlackMeridian\` ou `Hdd1:\Games\BlackMeridian\`. En FTP sur le réseau local, quitter le titre avant de transférer en binaire dans `/Hdd1/Games/BlackMeridian/`. Ne pas écraser un dossier existant sans sauvegarde.
3. Dans les réglages de contenu d'Aurora, ajouter le chemin `Hdd1:\Games\` ou `Usb0:\Games\` en utilisant le nom réel du volume. Choisir une profondeur d'au moins 2, puis rescanner. On peut aussi lancer directement `default.xex` depuis le gestionnaire de fichiers d'Aurora.
4. Utiliser la manette du port 1. Le titre n'a besoin d'aucune connexion.

## Commandes de ce diagnostic

| Entrée | Réponse attendue |
|---|---|
| Sticks, clics LS/RS | Axes X/Y bruts, haut positif. Les clics s'allument. Une petite dérive au repos est possible. |
| LT, RT | Pourcentage et jauge indépendants. |
| A | Incrémente le compteur une fois par appui, limite 9999, demande une impulsion de vibration. |
| X | Bascule français/anglais. |
| B, Y, LB, RB et croix | Mise en évidence pendant l'appui. |
| Start | Remet le compteur à zéro. |
| Back | Arrête les vibrations, ferme le titre et rend la main au système. |

Relâcher les touches déjà enfoncées au branchement avant de les tester.

## Contrôle console par le propriétaire

- [ ] 1. Vérifier la détection dans Aurora ou le lancement direct de default.xex.
- [ ] 2. Vérifier le titre BLACK MERIDIAN, les accents et les quatre marges à trois mètres.
- [ ] 3. Sans manette, lire « BRANCHER MANETTE », puis connecter le port 1.
- [ ] 4. Balayer les deux sticks et vérifier les signes X/Y et les deux clics.
- [ ] 5. Vérifier LT et RT de 0 à 100 %, séparément et ensemble.
- [ ] 6. Maintenir A, vérifier un seul incrément et une vibration brève, puis tester Start.
- [ ] 7. Tester X deux fois, puis B, Y, LB, RB et les quatre directions.
- [ ] 8. Débrancher et rebrancher la manette, vérifier la reprise sans appui fantôme.
- [ ] 9. Ouvrir puis fermer le Guide, attendre une minute et vérifier que l'affichage continue.
- [ ] 10. Quitter avec Back, vérifier le retour au tableau de bord et conserver default.log avec le modèle de console, le type de modification, le mode vidéo et le SHA-256 du XEX.

## Dépannage

Si le jeu est absent de la bibliothèque, contrôler profondeur, volume et absence de double dossier. L'identifiant local est 424D3030. En cas de retour immédiat, lire `default.log` près du XEX sur un support inscriptible. Une erreur de palette indique un fichier manquant, modifié ou issu de la version PC. Recopier l'archive entière. En cas de blocage, conserver la dernière ligne et le code d'erreur avant de relancer. Une sortie normale par Back devrait se terminer par `exit: status 0`. La mention « first frame queued » indique une soumission à l'affichage, elle ne suffit pas à valider l'image.

Xenia Canary sous Windows peut servir à rechercher un crash de démarrage. Lancer `xenia_canary.exe C:\Games\BlackMeridian\default.xex` avec le dossier assets adjacent. Vérifier le journal de l'émulateur et `cache\default.log`. Selon le guide xsdk §9, l'absence de contrôleur d'affichage émulé peut provoquer `xsdk_present_open 0xC00000BB`. Conserver cette distinction lors du rapport.

## Reconstruire depuis le dépôt sur Debian ou WSL

Prévoir 10 Go libres. Le script de préparation récupère automatiquement la révision xsdk de versions.env. La première construction GCC est longue. En cas de changement du SDK, utiliser un répertoire de travail neuf pour les sources et la chaîne.

```bash
sudo apt-get update
sudo apt-get install build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev curl xz-utils patch python3 cmake ninja-build git libsdl2-dev
scripts/build.sh pc
scripts/build.sh toolchain
scripts/build.sh xbox
```

Lancer la version PC depuis son propre répertoire avec `(cd build/pc && ./meridian)`. Une manette SDL est prise en charge. Sans manette, F1 active ou désactive la simulation du port 1 au clavier avec Espace, X, Entrée, flèches et Q/E. Échap ferme la fenêtre. La commande `(cd build/pc && SDL_VIDEODRIVER=dummy ./meridian --capture)` utilise une manette virtuelle et produit six BMP.

Les variables optionnelles XSDK_ROOT, PREFIX, WORK et JOBS règlent le dossier du SDK, celui du compilateur, les fichiers temporaires et le parallélisme. Le paquet est écrit dans `dist/BlackMeridian-J0.zip`. Le fichier sans extension `build/xbox/meridian` est un ELF intermédiaire. Seul le fichier emballé par elf2xex.py et vérifié par scripts/verify_xex.py est placé dans le ZIP.

### Diagnostic hors écran sur Xenia

La version Linux Canary 912a647 peut aussi signaler le registre 0x1928 comme inconnu et provoquer le délai dépassé 0xC00000B5 dans xsdk. Pour diagnostiquer le rendu après cet échec, ajouter les paramètres `--async_shader_compilation=false --readback_resolve=full` au lancement. Le titre lit alors une fois l'entrée, dessine dans une texture et journalise son empreinte RGB. Le code 0x48F indique une manette absente. Pour émuler le port 1 au clavier, ajouter `--hid=keyboard --keyboard_mode=1`. Comparer la ligne « Offscreen RGB-1280x720 » du journal à celle de la capture PC du même état (01 sans manette, 02 au repos). Une concordance documente uniquement le rendu hors écran. Le titre conserve le statut 1 si la présentation a échoué.

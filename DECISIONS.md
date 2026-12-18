# BLACK MERIDIAN • Décisions

## Choix du SDK en cinq lignes

1. [xsdk](https://github.com/xenosworks/xsdk/tree/9e6de98f6b5d737bce0fecd2864edae94bdd2637) compile le C++ pour powerpc-xsdk-elf et son outil elf2xex.py produit directement des titres XEX2.
2. [Revive360](https://github.com/revive360/devkit/tree/6e2cda595a3bb465fcd4a833ce3093ed178aab68) utilise aussi xsdk et partage le rendu via SDL3 et vulkan4xenon, au prix de dépendances supplémentaires.
3. Je retiens xsdk pour contrôler les résolutions eDRAM, la présentation et les allocations Xenos.
4. J0 utilise le texte intégré et XAM de xsdk, ce qui évite de compiler une seconde pile graphique pour lire la manette.
5. Je garde de Revive360 la séparation des cibles et le principe du paquet vérifié avec notices, en partageant la logique C++ et les coordonnées des textes.

Les deux révisions sont figées dans `versions.env`. Revive360 reste une référence de conception. Sources consultées chez xsdk, à la révision indiquée ci-dessus, dans `docs/{GETTING_STARTED,GUIDE,PITFALLS}.md`, `samples/{template,hello}`, `tests/test_text.c`, `include/xsdk/{kernel,present,gpu,text,log}.h`, `cmake/xsdk.cmake`, `tools/{toolchain/build.sh,elf2xex.py}`. Chez Revive360, voir notamment `template/CMakeLists.txt`, `scripts/package.py` et `docs/compiler.md`.

## J0

- Identifiant homebrew proposé 0x424D3030 (BM00), version 0.1.0.0. Vérifier les éventuels doublons dans la bibliothèque Aurora du propriétaire. Aucun service en ligne.
- Deux tampons 720p, intervalle d'un rafraîchissement, sans MSAA. Premier resolve avant le dessin pour initialiser le fond. Pas de logo de démarrage tiers. Utiliser xsdk_add_shaders dès les premiers shaders du jeu en J1.
- C++17, état fixe, entrée du port 1 à chaque image. Comptage sur fronts, neutralisation à la déconnexion, relâchement obligatoire après connexion pour les commandes sensibles. Vibration courte sur A. Back ferme le titre. L'écran mesure les entrées brutes pour que la dérive des sticks reste observable.
- PC Linux debug via SDL2 (disponible dans Debian), rendu logiciel avec les mêmes glyphes du SDK. Les captures PC vérifient la composition et les transitions. Les vues rapprochées de J0 sont des recadrages des diagnostics 2D.
- Les couleurs sont un asset compilé dans l'ordre des octets de chaque cible, validé au chargement. Les shaders du texte et sa police sont intégrés dans xsdk. Aucune scène, arme ou ressource factice en J0.
- Le contrôle statique reconstruit les pages de l'image XEX2 et vérifie leur chaîne d'empreintes et le PE PowerPC. Le chargeur d'une console reste le seul arbitre de la compatibilité. Xenia peut refuser la présentation 720p (GETTING_STARTED §9).
- Contournement du risque RTL combine documenté par Revive360 pour l'application Xbox. Requalifier les comparaisons 64 bits avant d'utiliser de grands fichiers.
- Première livraison limitée à J0. La demande de réalisme prime pour les jalons suivants. Pour concilier hitscan et balistique, prévoir un rayon instantané à courte portée et une trajectoire par segments à distance. Le seuil dépendra des essais. Un enregistrement de mouvement doit être original ou CC0, sauf extension explicite des licences autorisées.
- La chaîne est construite depuis les archives vérifiées par xsdk. Pour économiser l'espace disque et le temps de construction du compilateur hôte, CFLAGS et CXXFLAGS utilisent -O0 -g0 pendant son amorçage. Les bibliothèques cibles gardent leurs propres options et le titre Xbox utilise RelWithDebInfo.
- Les contrôles de format portent sur le profil précis de cet exécutable sans chiffrement, avec compression simple et pages de 64 Kio. Les SHA-1 du format contrôlent l'intégrité de la structure. Le SHA-256 du paquet est publié séparément.
- Quand l'ouverture de l'affichage remonte STATUS_IO_TIMEOUT ou STATUS_NOT_SUPPORTED, lire une fois le port 1 et dessiner le diagnostic vers une texture hors écran. Comparer son empreinte RGB 32 bits à la capture SDL de même état. Ce chemin garde une sortie en erreur. Il n'intervient jamais quand xsdk_present_open accepte l'affichage. Aucun contournement du registre matériel.

## J1
Le banc d’essai « Quai 07 » se situe dans une cour industrielle au coucher du soleil. Il est distinct du port pluvieux de la carte finale. Un fichier natif par plateforme contient sommets, couleurs précalculées, UV et chaînes de mipmaps. Le premier pipeline utilise des scans en ARGB8, avec éclairage hors ligne simplifié et ombres au sol. DXT, matériaux spéculaires et éclairage dynamique restent à mesurer avant validation artistique. Même projection en mètres et mêmes lots de triangles sur OpenGL et Xenos, sans MSAA.

## J2
- Un défi de 60 secondes rend le stand rejouable. Sept silhouettes dont six mobiles, 100 points au corps, 200 à la tête. Record en mémoire de session. Les cibles ne sont pas des bots.
- Simulation à 60 Hz, collisions horizontales avec les volumes précalculés, recul amorti et rayon contre couvertures et plaques à courte portée. Déplacement à 4 m/s, sprint à 6 et visée à 1,6. Aucun chargement de fichier pendant le combat.
- Mixage PCM à 48 kHz avec seize voix fixes, stéréo identique à gauche et à droite. Sur Xbox, le thread du SDK alimente les deux voies avant par blocs de 256 échantillons. Référence dans samples/sound/main.c et include/xsdk/{audio,thread}.h. Les événements identiques dans un bloc sont regroupés.
- Rendu 3D avec matériels procéduraux et scans, prévisualisation de l'arme et de la manche en caméra subjective. Les accessoires, le rig final, la balistique longue distance et le mixage spatial ne sont pas validés. Les ressources d'essai ne remplacent pas la scène de validation artistique.
- Lecture des contrôles sur le premier port, pause à la déconnexion. Journal Xbox toutes les 300 images. Pour diagnostiquer une erreur de présentation d'affichage, une seule image du stand est lue hors écran. Si le journal est dans cache:, une copie PPM de cette image y est déposée. Le code de sortie reste en erreur.
- Les certificats de compilation sont locaux tant que le dépôt GitHub de destination reste inconnu. Le workflow prépare séparément les ZIP Linux et Xbox.

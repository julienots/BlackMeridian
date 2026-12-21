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

## J3
- Conserver le stand et ouvrir par défaut la mêlée générale à sept au Quai 07. Fin à 15 éliminations ou 90 secondes. Égalité en tête admise. Difficultés traduites en délais de réaction et probabilités de toucher dépendant de la distance.
- Les bots suivent un graphe de navigation de cellules d'un mètre. Les trajets sont calculés hors ligne à partir des obstacles et stockés en ordre natif. Un contrôle de visibilité précède chaque tir. La mémoire des contacts et l'écoute du tir guident le mouvement. Les bots blessés cherchent un couvert. La réapparition privilégie la distance avec les combattants actifs.
- Le radar signale les détonations proches pendant 35 pas, sans suivi permanent. Les tirs distants utilisent panoramique, délai de propagation, atténuation selon la distance et filtrage si le rayon rencontre un obstacle. Les statistiques des trois armes proviennent de assets/weapons.json. Les trois armes du joueur emploient des rayons à courte distance. Les bots ont une arme de service et leur propre logique de dispersion.
- Un squelette rigide de six os et une texture de camouflage procédurale permettent de contrôler la silhouette de jeu. Les scripts du moteur et l'export Blender partagent les mêmes générateurs. Commande d'inspection `blender -b -t 2 -noaudio --factory-startup --python-exit-code 1 --python scripts/blender/export.py`. Le GLB de contrôle conserve la géométrie, les UV et les couleurs, sans les matériaux du moteur. La compression Draco n'est pas requise.
- La version est 0.3.0.0. J3 reste une tranche de jeu et ne valide pas les exigences artistiques de J4. Les essais PC utilisent SDL2, Mesa et un périphérique audio factice. La sonde Xenia reste diagnostique.

## Scène témoin avant J4

Version 0.3.1.0. La zone inspectable du Quai 07 va de −10 à 10 m sur X et de −4 à 16 m sur Z. Le décor environnant reste visible. Une géométrie fixe conserve la pose de la Sentinelle pendant l'inspection. Le script scripts/blender/bake_review.py utilise le BVH de Blender et 72 rayons par position pour écrire assets/review.ao. Chaque octet représente la visibilité ambiante d'un sommet, indépendante de l'ordre des octets. L'assemblage applique ces valeurs aux copies d'inspection et projette une ombre au sol. Relancer ce script via Blender après une modification géométrique de l'arme ou du soldat, avant la génération des deux cibles. Le témoin ne franchit pas à lui seul la validation artistique du propriétaire.

## Reprise collaborative

Le guide AGENTS.md synthétise les contraintes de compilation, de provenance et de validation. Les tâches proposées dans docs/REPRISE.md séparent les composants et indiquent les fichiers à coordonner. Les vues PC de référence du commit be735cd sont conservées dans docs/qa/j3. Le modèle de pull request sépare les résultats par plateforme. Les binaires et la chaîne locale restent hors de l'historique Git.

## 0.3.2.0 • Démarrage USB et sortie vidéo

- Ouvrir le GPU et l’affichage avant de lire les données du niveau. L’écran de chargement et les erreurs utilisent la police embarquée et restent disponibles en cas d’absence du dossier assets. Ouvrir les deux fichiers via game:/, quel que soit le volume Aurora. Afficher les erreurs de lecture pendant huit secondes.
- Garder le rendu 1280 × 720 du SDK. Sur sortie entrelacée, xsdk peut conserver le mode du noyau. Quand la cible est plus petite, résoudre la scène et le HUD dans une texture de 3,52 Mio avant de les dessiner à la taille reçue. Le format physique de VdQueryVideoMode détermine les bandes 4:3. Ne rien allouer par image. Après un dessin du Guide, réinitialiser couleur et profondeur. Relever les flips au démarrage.
- Sur une copie pour émulateur exclusivement, le fichier xenia.txt autorise après erreur d’affichage le passage par xsdk_gpu_swap, fonction interne déclarée dans src/gpu_private.h de la révision épinglée. Vérifier son contrat à chaque changement de xsdk. La voie de test attend une barrière GPU par image. Sans ce fichier, une erreur de LUT mène à la sonde hors écran et au code 1. Ne pas ignorer cette erreur sur console.
- Contrôler dans la CI un aller-retour du ZIP par une image FAT32 temporaire, sans montage, et vérifier le manifeste, les deux assets et la chaîne de pages XEX2 après relecture. Le ZIP distribué conserve le dossier BlackMeridian à copier sous Games.

## 0.3.3.0 • Extension du Quai 07

À la demande du propriétaire, élargir le quai, ajouter des modes solo, simplifier les commandes et reprendre le son pendant la revue artistique. La scène de 20 × 20 m reste accessible et attend sa validation. Ces travaux ne clôturent pas J4.

- Choisir une rencontre équilibrée à trois contre trois avec cinq bots et deux marqueurs bleus. Le mode Élimination s’arrête à la mort du joueur, sans attente ni réapparition. Les deux modes conservent le moteur de mêlée et la simulation à 60 Hz. Pas de réseau.
- Croix haut et bas pour la ligne, gauche et droite pour la valeur, A pour commencer. Conserver les anciens raccourcis. Les chargeurs gardent leur contenu lors d’un changement d’arme. Un modèle complet avec crosse et poignée apparaît sur la ligne Arme.
- Étendre les cellules de navigation de x = −15 à 15 et z = −7 à 35. Augmenter la capacité statique des routes à 1 400 cellules (3,74 Mio de réserve). Les pompes utilisent un volume de collision commun au socle et aux réservoirs. Réduire les faces cachées des tôles et passer le sol à une maille de 40 cm pour tenir le budget de triangles.
- Nouvel identifiant de données 0x424D3304 pour les trois prises de tir et le sélecteur. Conserver le mixage sans allocation, la stéréo, l’atténuation et le filtrage par obstacle. Un limiteur progressif au-dessus de 0,70 amortit les crêtes. La réverbération des tirs reste préparée hors ligne.
- Conserver la police native xsdk et les shaders communs. Cuire l’occlusion sur les maillages du soldat et de l’arme en jeu. Les reflets restent approximatifs. Ils utilisent le panorama dans la lunette à la hanche et s’effacent quand on vise.

## 0.3.4.0 • Quai 07 XL

- Conserver les lignes de tir du centre et ouvrir quatre secteurs autour. L’enceinte mesure 64 × 88 m. Les limites du centre du joueur passent de 30,72 × 42,64 m à 62,8 × 86,8 m avant déduction des obstacles. La scène d’inspection reste limitée à 20 × 20 m en attendant la validation artistique.
- Ajouter Exploration sans chrono ni adversaires, accessible avec gauche depuis Mêlée. Représenter les volumes de collision sur le plan au nord fixe. Garder le radar limité aux alliés et aux tirs proches.
- Remplacer la matrice des chemins par huit voisins par case et une recherche en largeur depuis la destination de chaque bot. La réserve fixe pour les cases et six parcours est de 269 ko environ. Reprendre le calcul tant que la destination reste la même. Répartir les départs et favoriser une réapparition à couvert à environ 17 m du combat.
- Passer au format 0x424D3305. Découper le décor en 4 × 6 secteurs, écarter les lots hors du champ de la caméra et espacer les sommets du sol de 67 cm. Les mesures sur vues fixes ne couvrent pas tous les angles de la carte. Vérifier la fluidité sur Xbox avant d’augmenter la densité du décor.

## 0.3.5.0 • Ligne de Cendre et nouveaux modes

- Étendre le prototype solo J3 sur demande. Garder la validation artistique du témoin et le réseau pour la suite. Ligne de Cendre et Quai 07 XL ont deux maillages distincts de 64 × 88 m. Le sol de référence est le fond du boyau. Les talus sont infranchissables. La portée du stand et le témoin restent au quai.
- Précharger deux jeux de collisions et de graphes de navigation sans allocation en combat. Le format 0x424D3306 contient les deux puis les données d’armes et le son partagés. Invalider le cache de recherche sur changement de carte. Relever à 512 la limite de lots pour les deux environnements. Limiter les détails du sol à 23 m de profondeur par lot.
- Ajouter la ligne Carte en dernière position pour la rendre accessible en une pression vers le haut et conserver les raccourcis de la version précédente. Préserver la sélection en quittant le stand.
- Répartir six combattants en trois duos au lieu de privilégier une équipe. Le sixième bot reste inactif comme en 3 contre 3. Identifier chaque combattant par son camp pour le ciblage, le tir allié et le score.
- Mini Royale utilise sept combattants, un centre fixe accessible sur chaque carte, une seule vie et une zone décroissante. Les cinq caisses confèrent 40 points de vie supplémentaires à 100 PV ou moins, sans cumul au-delà de 140. Même règle pour les bots. Pas de parachutage, d’inventaire ni de réseau.
- Conserver les silhouettes originales, remplacer les reflets du quai sur les lunettes par le ciel du front et réutiliser les matières CC0. Les colonnes de fumée sont peintes procéduralement dans le panorama. Les cendres sont animées.

Le premier assemblage 0.3.5 utilisait une instruction PowerPC rldic dans Scene::load pour sélectionner trois numéros de modèles. Xenia peut ignorer cette instruction. Calculer les bornes de tous les lots une seule fois au chargement supprime ce masque et évite des tests de visibilité incohérents dans l’émulateur.

## 0.3.6.0 • Crête polaire et Domination

- Ajouter une station de 96 × 132 m pour proposer des lignes de tir plus longues et deux routes couvertes. Conserver le centre de référence en (0, 14). Les limites, le radar, le plan, les points de départ des bots et la zone de Mini Royale utilisent le rapport 1,5. Le cercle de capture reste fixé à 3,5 m sur chaque carte.
- Conserver les trois graphes en mémoire. Réserver 12 500 cellules par graphe et six files de parcours réutilisables, sans allocation supplémentaire par image. Nouveau format 0x424D3307, limite de 768 lots et image de test FAT32 portée à 160 Mio. Les textures et les maillages occupent environ 120 Mio avant alignement, pilote, son et tampons.
- Domination se joue avec cinq bots et un humain, par équipes de trois. Répartir les bots sur les trois postes. Une fois leur point tenu, ils se dirigent vers un autre poste. Un objectif contesté ne rapporte aucun point. Les prises nécessitent une ligne de vue, même lorsque le poteau est masqué à moins d’un mètre de la caméra.
- L’agrandissement et les objectifs poursuivent la version solo demandée. La validation visuelle du témoin et les essais matériels restent ouverts. Le multijoueur et les modes de campagne restent hors de cette livraison.

Transmettre explicitement le choix de filtrer les lots hors champ lors du dessin du décor. Une comparaison avec les trois identifiants de carte générait une instruction rldic dans Scene::show, ignorée par Xenia Canary.

## 0.3.7 • Grand front

- J3 continue avant validation artistique. Étendre le quai et les tranchées de 64 × 88 à 128 × 176 m, autour du même centre. Conserver Crête polaire à 96 × 132 m pour proposer aussi un trajet court. Les murs, graphes de navigation et plans suivent ces limites.
- Limiter le combat à onze bots et un humain. Cinq alliés contre six ennemis en Équipes et Domination. La règle des trois duos reste à six personnes. Le premier ravitaillement de Mini Royale reste à environ huit mètres du départ sur les deux cartes agrandies. L’IA repère une cible visible à 38 m au maximum.
- Ajouter trois armes de fonctions différentes. Le Ressac tire neuf plombs déterministes par cartouche. Au stand, la précision compte les pressions qui touchent. Le Bastion dispose de 75 coups et d’une recharge longue. Le Delta termine sa rafale au relâchement de RT. Changer d’arme ou recharger l’interrompt.
- Le format 0x424d3308 étend les données avec le nombre de plombs et la longueur de rafale par tir. Les onze sons sont préparés au build. Changer ensemble XEX et assets. Aucun ajout de bibliothèque console.
- Répartir le terrain en lots de 16 mètres, indexés par modèle au chargement. Au-delà de 17 mètres de profondeur estimée par lot, retirer les petits triangles du terrain en conservant les coordonnées des sommets restants. Partager les limites entre versions d’un même lot pour éviter les trous aux transitions. Alléger les soldats à partir de 20 m. Conserver tous les détails de l’arme et des mains.
- Les buffers CPU sources de textures et de sommets représentent respectivement 86 682 304 et 77 063 808 octets. Ces tailles de données ne mesurent ni le pic d’allocation ni le débit de la console. L’image FAT32 de vérification passe à 192 Mio.
- Une patrouille automatisée vers B en Domination a exposé un dépassement à la 20e seconde (150 973 triangles, 626 appels). Réduire les nappes de cendres de trois à deux, puis anticiper la simplification du décor lointain. Il n’y a pas de passe séparée pour les ombres lointaines. Conserver cette séquence de 26 vues en CI sous --patrol. La limite est vérifiée sur les échantillons, elle ne garantit pas chaque image de jeu.

## 0.3.8 • Sons et maniement

- Le format 0x424d3309 remplace les onze sons fixes par 61 événements et 256 prises, 11,4 Mio en PCM alloués une fois au chargement. Les prises graves ou lointaines sont stockées à 24 kHz. Changer ensemble XEX et assets.
- Le choix de la prise utilise un générateur séparé de Game::random. Le son ne peut donc pas modifier une relecture.
- Mixeur à 48 voix avec interpolation, filtre à deux pôles, panoramique, file de 128 événements sans verrou et limiteur. Un nouvel écho remplace le précédent en tir automatique. Les bruits faibles s'effacent brièvement après une détonation proche.
- Le recul se compose d'un ressort, comme avant, et d'une montée que le joueur doit compenser. La part latérale suit un motif propre à l'arme. La dispersion dépend du mouvement, du saut, de la posture et de la rafale. Les valeurs se trouvent dans assets/weapons.json.
- Les bots gardent leur modèle de tir et leurs dégâts. Seuls leurs sons changent.

## 0.4.0 • Salon, Pouvoirs, mouvement

- `Screen::Lobby` est ajouté en fin d'énumération et n'est affiché qu'au lancement réel (PC interactif, Xbox). Les relectures et tests démarrent toujours sur l'écran de réglages pour rester comparables. Le salon réutilise l'opérateur cuit (modèle 40) et les pièces des bots (30 à 36) posées à l'arrêt, sans nouvelle géométrie.
- `Mode::Powers` est ajouté en fin d'énumération et s'insère entre Mini Royale et Domination dans le cycle du menu. Les raccourcis documentés depuis Mêlée (← A, ← ← ← A, → × 3, → × 4) restent valides.
- Les pouvoirs sont des minuteries en ticks dans Game, sans allocation. Temps mort cumule 0,3 pas d'IA par tick et dessine les bots entre leurs deux dernières positions. La vision thermique dessine les ennemis avec une profondeur comprimée entre 0,36 et 0,38 (z' = 0,02 z + 0,36 w), donc devant le décor et derrière l'arme, valable en OpenGL comme sur Xenos.
- L'onde de choc ne pousse un bot que si le déplacement reste dégagé. Le recul n'utilise pas la navigation, le bot rejoint ensuite son nœud suivant.
- Les esquives ennemies du mode Pouvoirs consomment Game::random. Les relectures des autres modes ne changent pas.
- Le sol du joueur est le plus haut sommet d'obstacle sous ses pieds, à 0,12 m près. Les marches de 0,34 m se franchissent en marchant. Les bots restent au sol et leurs lignes de vue tiennent déjà compte de la hauteur.
- Escalade : franchissement si l'obstacle fait au plus 1,2 m de haut et 1,05 m d'épaisseur, montée au-delà de 0,55 m d'épaisseur jusqu'à 2,7 m. Durées 26, 30, 40 ou 54 ticks. Refus si la réception est occupée, hors limites ou sous un toit trop bas.
- Les toits qui ne sont pas des obstacles (halle du quai, abris de Ligne de Cendre) sont décrits par `Game::ceilingAt`. Toute modification de leur géométrie dans yard.py ou front.py doit être reportée là.
- Sept sons originaux (14 prises) sont générés par scripts/audio/powers.py. Format de données inchangé (0x424d3309), 68 événements.
- Budget : l'image la plus chargée des relectures reste à 149 349 triangles soumis pour 150 000. Aucune géométrie de carte n'a été ajoutée dans cette version. Une passe de réalisme des cartes demande d'abord d'alléger le décor lointain.

## 0.4.1 • Arsenal

- weaponCount passe à 12. Le fichier garde le format de Weapon (76 octets, même en-tête 0x424d3309) avec douze entrées. Tout ce qui dépendait du numéro d'arme (modèles, bouche, cadrage de l'armurerie, bras, mouvement de la pièce mobile, sons, verre de visée) est dans la table `looks` de play.cpp, avec un type d'action : chargeur, pompe, bande, verrou, revolver, lance-roquettes.
- Modèles 25 à 29 et 38 pour les corps, 46 à 49, 58 et 59 pour les pièces mobiles, 87, 88, 89 et 92 pour le verre des optiques (masqué en visée), 67 à 69 pour grenades et roquette, 93 et 94 pour la boule de feu et la fumée. Générés par scripts/art/arsenal.py. Les modèles 2, 3, 4 et 30 à 35 restent intacts pour ne pas invalider assets/review.ao.
- Les roquettes sont des projectiles (8 emplacements, sans allocation) : vol à 62 m/s, légère chute, impact sur obstacle, sol ou bot. L'explosion utilise la ligne de vue pour la couverture, ne blesse pas les alliés en équipes, blesse le tireur. Un bot projeté ne garde sa nouvelle position que s'il reste à 0,32 m de tout obstacle, comme la navigation l'exige.
- Les sept nouveaux sons (six détonations à quatre prises, une explosion à trois prises) sont produits par scripts/audio/arsenal.py à partir des détonations du projet. 75 événements.
- Budget : la vue la plus chargée reste à 149 349 triangles. Les nouvelles armes vont de 4 700 à 11 700 triangles, sous le Fracture 06 (17 000).
- Grenades : croix haut et bas, inutilisées jusque-là en jeu. La fragmentation partage l'explosion des roquettes (7,5 m, 150 dégâts au centre). Mèche de 210 ticks qui démarre à la goupille. L'aveuglante coupe la cible des bots (110 à 270 ticks) et blanchit l'écran du joueur selon la distance et l'angle. Les bots lancent une grenade par vie en balistique vers leur cible, avec Game::random, donc déterministe à graine égale. Crédit des éliminations au lanceur, y compris un bot.
- Sons ring et pin ajoutés par scripts/audio/arsenal.py. 77 événements.
- Musique : deux boucles mono à 24 kHz (54,9 s et 48 s) synthétisées par scripts/audio/music.py, réverbération calculée sur trois passages pour une boucle sans raccord. `music(track)` en fondu enchaîné de deux secondes, joué sur une seule voix bouclée, atténué comme les fonds sonores après une détonation. `play()` ignore les événements de musique. La limite par prise passe à 1 600 000 échantillons. Banque totale : 10,9 millions d'échantillons pour 12 millions autorisés.
- Ravitaillement : réserves limitées seulement en partie (`limited()`), remises à neuf à chaque réapparition. Seize emplacements de ramassage sans allocation : six caches fixes (indices 10 à 15, retour après 1 500 ticks) placées sur des nœuds de navigation, dix dépôts temporaires (1 800 ticks) laissés par les éliminations du joueur, tirés avec Game::random (52 % munitions, 28 % bandages, 12 % trousse). La régénération automatique s'arrête à 60 PV. Modèles 78, 79 et 86. Aucun son nouveau : les bruits réemploient la banque existante.

## 0.4.2 • Cartes, étape 1 : limites et premier bâtiment

- Format 0x424d330a : chaque carte écrit sa demi-largeur (32 à 128 m), ses obstacles (600 au plus), ses plafonds (16 au plus, `Arena::roof`) puis sa grille. `Game::extent()` vient de la demi-largeur, `Game::ceilingAt` des plafonds : plus aucun toit écrit dans le code. maxCells passe à 65 000 (indices 16 bits conservés). Mémoire : trois grilles de 1,56 Mo et onze routes de 260 Ko.
- La capitainerie (yard.py, `office`) est faite de murs fins en obstacles séparés avec de vraies ouvertures : portes de 1,4 m centrées sur un mètre entier pour que la grille passe, appuis de fenêtre de 1 m en obstacles bas (franchissables), linteaux visuels seulement. Plafond à 3,06 m dans les données. Peau intérieure peinte plus sombre que l'extérieur pour lire l'intérieur, sans éclairage dynamique.
- En franchissement, la tête descend jusqu'à 0,95 m sous la hauteur normale pour passer sous un linteau de fenêtre.
- Budget : 26 obstacles et environ 640 triangles de plus. Vue la plus chargée des relectures : 135 264 triangles.

## 0.4.3 • Vieux Port

- Quatrième arène (`mapCount` = 4, `Game::town()`), demi-largeur 96 m, donc `extent()` = 3 : apparitions, caches, points et tempête suivent l'échelle sans code nouveau. Ordre de la ligne Carte : Quai, Ligne de Cendre, Vieux Port, Crête polaire, pour garder les raccourcis documentés (droite = tranchées, gauche = crête).
- Monde en modèle 100, tuiles de 24 m (88 tuiles) pour limiter les appels de dessin, copie lointaine en modèle 102 traitée comme 90 et 91. `maxModels` passe à 128, `maxBatches` à 4 096 (2 528 utilisés), `maxRoofs` à 48.
- scripts/art/town.py génère tout avec une graine fixe : sol en dalles de 2 m (le sol d'un mètre aurait coûté 100 000 triangles), 575 obstacles, 15 plafonds. Les poches fermées par des murs sont retirées de la grille de navigation (9 cellules), le joueur peut toujours y sauter.
- Le radar d'une carte de plus de 300 obstacles ne dessine que les murs de bâtiments (hauteur 3 m et plus, 2 m de long au moins) : un rectangle par obstacle faisait dépasser 800 appels.
- Son : la queue de détonation et le fond sonore du Quai servent en ville, les impacts sont ceux de la pierre.
- Mémoire : field.bin passe à 215 Mo (textures 87 Mo, sommets 105 Mo). Vue la plus chargée des relectures : 135 264 triangles et 629 appels. À vérifier sur console : temps de chargement et mémoire libre.

## 0.4.4 • Réalisme

- Impacts : anneau de 40 positions et faces (±x, ±z, sol) écrit par `strike` et par la balle qui traverse, décollé de 3,2 cm pour passer devant la peau peinte des intérieurs. Modèle 95. Dessinés jusqu'à 30 m, 40 appels au plus.
- Traversée : si le premier obstacle touché fait 32 cm d'épaisseur au plus et plus de 1,2 m de haut, et que l'arme tire une seule balle d'au moins 26 de puissance, `shotAtRivals` est rejouée jusqu'à l'obstacle suivant avec `through` à 0,5 (0,7 à partir de 60). Un bot devant le mur prend toujours les dégâts pleins (`shotAtRivals` renvoie maintenant si elle a touché).
- Respiration : `sway()` décale la visée et la caméra pour les zooms d'au moins 0,45, maintien de LS jusqu'à 240 ticks puis 150 ticks d'essoufflement. Dégâts de chute au-delà de 9 m/s à la réception, en partie seulement. À-coup de visée quand un bot touche le joueur. Détonation sous plafond : réflexion courte et queue filtrée.

## 0.4.5 • Réalisme, deuxième passe

- Pluie : modèle 104 (260 traînées dans une case de 16 m), dessiné en deux couches sur les neuf cases autour de la caméra, coupé sous un plafond. Fond sonore `Rain` (boucle de 20 s, scripts/audio/weather.py) joué comme lieu 3 de `ambience`, tonnerre avec les grondements existants. `play()` ignore Rain comme la musique, et les tests de son l'excluent. Environ 18 000 triangles et 36 appels de plus en ville.
- Traçantes : anneau de 10, modèle 103 étiré sur 4 m qui avance de 15 m par tick. Une balle sur deux des bots (selon `focus`, déterministe), une sur trois du joueur.
- Bots : chargeur par arme de bot (30, 40, 27 ou 75), 150 ticks de rechargement entendus (MagOut puis MagIn). Repli unique sous 45 PV vers le nœud situé dix mètres à l'opposé du tireur. Jambes à 0,75.
- Endurance : 360 ticks de sprint, récupération 1,5 par tick, sprint rendu à 150. Son `Breath` à l'épuisement.

## 0.4.6 • Mode Éléments

- `Mode::Elements` ajouté en fin d'énumération, entre Pouvoirs et Domination dans le cycle (raccourcis depuis Mêlée inchangés ; la capture --front fait un pas de plus vers la gauche). Ligne « Mode Éléments » au salon en troisième position. Les pouvoirs LB/RB restent actifs.
- Pas d'arme : tir, rechargement et changement d'arme sont coupés. Énergie 0 à 100, +0,22 par tick hors coût. Feu : 64 braises en anneau, cône de 9,5 m à 21°, 4 à 6 dégâts tous les 3 ticks et brûlure de 150 ticks (4 tous les 10 ticks, créditée au joueur). Boule de feu et glace sont les projectiles 3 et 4 (vol droit, contact avec un bot). Foudre : cible à moins de 0,16 rad du viseur et 38 m, deux rebonds à 9 m.
- Bots du mode : même tir que d'habitude, mais son `Cast` et traçante de feu à chaque coup. Brûlure et froid visibles (flammes sur le corps, teinte bleue).
- Modèles 105 (éclat), 106 (langue de feu de 250 triangles : la boule de feu de 2 900 triangles faisait passer le lance-flammes à 143 000 triangles). Cinq sons nouveaux (scripts/audio/elements.py). La réserve de la banque passe de 12 à 16 millions d'échantillons.
- Mains du mode Éléments : modèles 107 (droite) et 108 (gauche, miroir) construits paume vers +Y, avant-bras le long de +Z, gant à phalanges et pouce séparés, manche en toile. La droite tient l'élément paume en l'air, la gauche reste ouverte vers la cible et accompagne les deux mains pour le feu et la boule de feu. Le bras de soutien des armes (modèle 4) n'est plus détourné.

## 0.4.7 • Feu, fumée et mains réalistes

- Sprites doux : modèle 109 (carré d'un mètre, texture `glow` n° 15, falloff radial bruité, noir au bord). `Scene::glow()` les met en file (224 au plus, sans allocation) et `Scene::flushGlows()` les dessine après la passe opaque, sans écrire la profondeur : d'abord la fumée en mode assombrissant (ZERO, ONE_MINUS_SRC_COLOR), puis le feu en additif (ONE, ONE). Deux vidages par image : avant les mains, puis après les mains et l'arme.
- `renderAdditive(int)` existe dans gl.cpp et xenos.cpp (états de mélange et de profondeur créés une seule fois dans `rendererOpen`). Les sprites du monde font face à la caméra par `turn(yaw, pitch, roll)`, ceux des mains sont posés directement dans l'espace de l'œil.
- Les modèles 93 et 94 ne servent plus aux explosions ni au feu, seulement à d'autres effets existants. Le modèle 106 reste dans field.bin mais n'est plus dessiné.
- Mains 107/108 : gants mi-doigts en toile (matériau 10), dernière phalange en peau avec ongle, renflement aux articulations, sangle au poignet ; reflet limité à 22 % pour ne pas paraître métallique.

## 0.4.8 • Durée des manches et détails des quatre cartes

- La branche dérive du commit c3dbf98759d912339ca6925084512b68054970a3 de la 0.4.7. Elle conserve le salon, Pouvoirs et Éléments au jalon J3.
- Les deux plateformes ouvrent le salon à 10 minutes. Un cran vaut une minute, de 1 à 30. Le cran zéro active Express pour conserver les règles et les relectures historiques. Le choix vit en mémoire pour la session. Carte reste accessible en une pression vers le haut et Durée en deux.
- Les manches chronométrées avec réapparition vont au bout du temps de simulation à 60 pas par seconde. Un plafond proportionnel risquerait encore de les arrêter trop tôt. En Domination, les trois postes peuvent produire jusqu’à 2 700 points en 30 minutes. Le HUD accepte quatre chiffres. Les modes à vie unique restent éliminatoires. Le cercle de Mini Royale se contracte de la dixième seconde au début des quinze dernières.
- Les détails de décor sont préparés hors ligne dans les lots statiques existants. Un atlas de 1024 × 1024 avec mipmaps ajoute environ 5,33 Mio. Les couleurs de sommet portent les traces d'humidité et la teinte de neige. La pluie utilise des reflets fixes. Les petites pièces de finition ne changent pas les obstacles de navigation. Les dimensions des quatre terrains et les modèles d’armes et de mains sont conservés.

## 0.4.9 • Grande bataille, séries, poussière

- `botLimit` passe à 19 (capacité), `playerId` à 19 ; `squad = 11` garde onze bots pour tous les autres modes, donc les rejouages et graines restent identiques. `Mode::Battle` est ajouté en fin d'enum : équipes 9 alliés (0 à 8) contre 10 (9 à 18), 75 éliminations en Express ou 180 s, 20 min depuis le salon. Les tableaux par bot de onze entrées (`kit`, `kitBox`) sont indexés `i % squad`.
- Dans le cycle des modes, Bataille se place entre Domination et Stand : un appui à gauche depuis Mêlée donne toujours Exploration. Les captures `--front` et `--polar` ont un appui de plus.
- Durées : 1 à 30 min, puis 45 et 60, puis Express.
- Séries : `streaks()` compare `kills` et `deaths` à chaque image et ne change donc aucun chemin de mort existant. Obus de mortier dans `shells[10]`, sans allocation, `explode(kind 0)` à l'impact, sifflement 70 images avant. Sons `Whistle` et `Radio` ajoutés en fin d'enum et générés par `scripts/audio/support.py`.
- Poussière : `puffs[16]` créés par `mark()`, sprite additif faible : l'assombrissement ne se voit pas sur l'asphalte mouillé.
- Troisième niveau de détail des soldats : modèles 110 (corps et tête), 111 et 112 (jambes), fusion des modèles 30 à 35 avec la couleur moyenne de chaque texture dans les sommets, simplifiés à 8,5 cm. Pleine définition à moins de 10 m pour les quatre plus proches, modèles 80 à 85 jusqu'à 30 m, modèles 110 à 112 au-delà, ou dès le cinquième plus proche. La capture `--battle` place les 19 bots à l'écran : 675 appels et 140 000 triangles.

## 0.5.0 • Grand Royale et Île de Meridian

- 32 joueurs : `botLimit = 31`, `playerId = 31`. La bataille garde 19 bots (`legion`), les autres modes 11 (`squad`). `Mode::Grand` est ajouté en fin d'enum. `royale()` vaut aussi pour lui, donc la vie unique, les caisses, la zone et ses dégâts restent ceux de Mini Royale. `grand()` ajoute le reste. Il impose la carte 4 dans `mapIndex()`. Le cycle des cartes des autres modes garde ses quatre cartes.
- Carte 4, `scripts/art/island.py` : 576 × 792 m (`size = 288`). La côte est une courbe polaire `land(x, z)` répétée telle quelle dans `Game::shore` : le joueur ne quitte pas la terre, et il est ramené vers la plage s'il descend au-dessus de la mer. Le graphe de marche est à 2 m (`navigation.bake(grid=2, land=...)`), pour 51 900 cellules. On garde la plus grande zone connexe : les portes de 1,4 m ne passent pas à 2 m, donc les bots ne rentrent pas dans les maisons. Le butin intérieur est posé avec la liste des toits.
- Limites relevées : 1 400 obstacles par carte, 6 144 lots, 5 cartes, taille de carte jusqu'à 320. Le format de field.bin ne change que par son contenu : une cinquième arène et trois textures (`grass`, `sand`, `water`, générées dans `surfaces.nature`), soit 20 au maximum.
- Rendu de l'île : modèle 113 en tuiles de 48 m, copie grossière 114 sur le même pavage (au-delà de 17 m), rien au-delà de 320 m. Copie lointaine 119 en tuiles de 96 m, simplifiée à 1,4 m, pour la vue au-dessus de 26 m d'altitude. Mer 115 en cases de 100 m jusqu'à 1,6 km, puis de 2 km : la brume se calcule aux sommets, il les faut rapprochés. Une brume négative dans le shader (`factor.a < 0`) va jusqu'à 100 % au lieu de 78 %. Le plan lointain est un paramètre de `lens()` : 520 m au sol et 6 000 m dans les airs. Le dôme du ciel est repoussé au fond de la profondeur. Une jupe couleur de brume (modèle 120) cache le sol de la photo du ciel sous l'horizon.
- Mur de tempête : modèle 116 (cylindre unité en dégradé), en additif. `Scene::glow` prend un numéro de modèle.
- Avion 117 et voile 118, procéduraux. Le saut est l'état `sky` (1 avion, 2 chute, 3 voile), traité par `skyDive()` avant les armes.
- Butin : `loot[96]`, rareté sur 5 niveaux, +10 % de dégâts par niveau (`tier[]`). On ne dessine que les deux armes posées les plus proches, à moins de 15 m, car une arme fait de 5 000 à 17 000 triangles. Les autres n'ont que leur faisceau.
- Chute des balles : dans `shotAtRivals`, la cible est relevée de ½ g t², avec t égal à la distance divisée par la vitesse de bouche de l'arme. À 50 m, l'écart est de 1,6 cm pour un fusil et de 9 cm pour un pistolet ; à 200 m, de 25 cm pour un fusil.
- Mémoire : 135 Mo de maillages et 97 Mo de textures sur PC. À vérifier sur la console, qui a 512 Mo partagés.

## 0.5.1 • Île plus réaliste

- Ombres de l'île cuites dans les couleurs des sommets du sol : masque au 1 m (PIL) des empreintes extrudées selon le soleil de `geometry.light`, décalage (1,125 ; 0,964) par mètre de hauteur, couronnes des arbres en ellipses, flou de 2,1 m pour que les sommets à 3 m les captent. Plus un masque de contact flou de 2,2 m au pied des obstacles.
- Le sol passe à 3 m pour la copie détaillée (113). La copie grossière (114) prend un sol à 6 m (`mid_ground`) à la place du pré et des touffes, la copie lointaine (119) un sol à 12 m (`far_ground`). Les mêmes ombres sont appliquées partout.
- Touffes : trois brins par touffe, de 1 à 3 par case hors routes et hors pied des obstacles. Seule la copie détaillée les porte. Vue la plus chargée de `--grand` : 530 appels et 130 000 triangles.
- Bots en parachute : `Rival::jump` et `Rival::land`. Jusqu'à `land`, le bot n'agit pas, ne peut être visé ni touché, et il est dessiné en chute puis sous voile (modèles 110 et 118), entre son point de saut sur la trajectoire de l'avion et son point au sol.
- Sons `Surf` (lit de 23 s qui boucle sans raccord) et `Gull` (3 prises), ajoutés en fin d'enum et générés par `scripts/audio/island.py`. Ambiance n° 4.

## 0.5.2 • Ciel, soleil et mer

- Ciel de l'île en couleurs de sommets (modèle 121, dôme de 48 × 12 quads) : la rangée de l'horizon et le dessous ont exactement la couleur de brume du shader (0,78 ; 0,71 ; 0,63), d'où l'absence de raccord. La photo du ciel et la jupe (120) ne servent plus sur l'île. Nuages (122) en sprites additifs sur le dôme, qui tourne de 0,00004 rad par image. Le dôme est repoussé au fond de la profondeur (0,99999 ; nuages 0,99998 ; soleil 0,99997).
- Soleil dans la direction de `geometry.light` : disque et halo additifs. Reflets d'objectif dans l'espace de l'œil (`lens(fov)` sur six points de la droite soleil-centre), seulement si `Arena::clear` entre l'œil et le soleil.
- Écume (modèle 125) : bande en dégradé sur la côte, deux vagues déphasées. Mise à l'échelle autour du centre de l'île de 0,65 % au plus, ce qui fait 1,5 à 2 m de montée sur le sable.
- Mouettes (123) calculées sans état à partir du pas de temps et de la côte la plus proche. Rien n'est alloué.
- `surface()` sur l'île : bois sous un toit, neige (le crissement du sable) dans la bande de plage, boue (pas étouffés) dans le pré.

## 0.5.3 • Relief et armes de poing

- Relief de l'île : grille de 145 × 199 hauteurs tous les 4 m à partir de (-288, -382), écrite après le graphe de marche de chaque arène (0 × 0 ailleurs). L'en-tête de field.bin passe à 0x424d330b, et `check_usb.sh` suit. `Arena::height` lit la grille en bilinéaire. `node()` renvoie la hauteur, donc les bots, le butin, les caisses et les apparitions sont posés sur le sol sans autre changement. La forme : huit bosses gaussiennes et une ondulation de 2 m. Elle est multipliée par une rampe sur la côte (plages plates) et une rampe autour de chaque lieu-dit (de son rayon + 6 m à son rayon + 40 m). La pente reste sous 15° environ.
- Joueur : le sol de `floorAt` part de la hauteur du terrain. En descente, les pieds restent collés au sol jusqu'à 35 cm sous eux, ce qui évite les faux atterrissages.
- Lignes de vue : `Arena::clear` échantillonne le terrain tous les 2,5 m. Les tirs du joueur (`groundHit`) avancent par pas de 1 m, puis affinent l'impact par dichotomie. Grenades et roquettes rebondissent sur la normale de la pente.
- Géométrie posée sur le relief : sol, touffes, routes, arbres, buissons, rochers (`lifted` remonte les sommets ajoutés). Le sommet des obstacles est augmenté de la hauteur du sol à leur pied. Le tri pré/touffes (`meadow`) se fait maintenant par rapport au relief et non plus à y = 0.
- Armes : `rounded`, `section` et `loft` (arsenal.py) habillent des profils arrondis successifs. La nouvelle `grip()` est moulée d'une seule pièce. Aiguille 15 (28/49) et Taureau 6 (29/58) sont reconstruits avec les mêmes points de référence (visée, bouche, main), donc `looks[]` ne change pas. Les modèles 2, 3, 4 et 30 à 35 ne sont pas touchés.

## 0.5.4 • Éléments lourds, effectifs, mémoire

- Mémoire 360 : la 0.5.3 chargeait 142 Mo de maillages et 92 Mo de textures. L'allocation du réservoir de sons (26,5 Mo) échouait ensuite. `write_texture` réduit toute texture 1024 × 1024 à 512 × 512 (44 Mo gagnés), les touffes passent à 1 en moyenne par case avec deux brins, et les copies grossières sont simplifiées à 0,4 m (0,5 m sur l'île). Total : 133 Mo de maillages et 52 Mo de textures. `xbox.cpp` les journalise.
- Éléments 4 à 7 (`elementCount = 8`) : `meteors[3]`, `singular` et `shocks[3]` sont à taille fixe, sans allocation. Ils avancent dans `elementStep()` à chaque pas du mode Éléments. Les dégâts radiaux passent par `crush()`, qui applique la ligne de vue, la décroissance et la projection avec `roomAt` et `clear`, comme `explode`. La déflagration utilise le test de cône du lance-flammes. Le séisme frappe sur la bande que l'anneau parcourt à chaque pas (12 m en 30 pas). L'explosion du météore est le souffle de roquette à l'échelle 2,3 (blast de type 5), celle du trou noir un éclair violet (type 6).
- Effectifs : `crew` (6 par défaut), conservé par `begin()`. `sized()` vaut pour Équipes, Pouvoirs, Éléments et Domination. `botCount = 2 * crew - 1` si `crew` vaut autre chose que 6, donc les rejouages à 6 contre 6 ne changent pas. Au départ, les équipes plus grandes se placent en vagues de 5 ou 6 autour des postes de chaque camp, comme la bataille. La limite d'éliminations vaut `30 * crew / 6`.
- Réglages : sept lignes au pas de 41 px. La ligne JOUEURS n'apparaît et n'est atteignable qu'en mode à effectif réglable.

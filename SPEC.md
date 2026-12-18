# BLACK MERIDIAN • Cahier des charges

FPS militaire moderne original pour Xbox 360 RGH/JTAG, lançable depuis Aurora, avec version Linux de diagnostic. Rythme rapide et contrôles réactifs. Cible visuelle réaliste de la génération 2011–2013. Univers, insignes, lieux, dialogues, armes et sons propres au projet. Contenu original ou CC0 avec provenance dans CREDITS.md. Outils libres et publics uniquement. Aucun SDK Microsoft, fichier divulgué ou Xbox Live.

## Contrat et jalons

Chaque passage demande une compilation verte et des preuves conservées (commande, fin du journal, commit et SHA-256 du paquet). Séparer compilation, tests PC, essais Xenia Canary et validation sur matériel par le propriétaire. À chaque jalon, relever six vues dont trois de détail, analyser dix défauts visibles, corriger, reprendre les vues et fournir au plus dix contrôles console.

| Étape | Critère de sortie |
|---|---|
| J0 | GCC, xsdk et titre XEX2 vérifié, texte et diagnostic de la manette, tests PC, CI et ZIP. Vérification du démarrage sur console réservée au propriétaire. |
| J1 | Triangle, textures, caméra et mesure du temps par image sur les deux plateformes. |
| J2 | Stand de tir, collisions, déplacements, une arme, sons. |
| J3 | Une carte, trois armes, six bots, partie complète du menu au score. |
| Verrou artistique | Scène témoin de 20 × 20 m, arme et soldat de qualité finale. Suspendre toute autre production jusqu'à validation explicite du propriétaire avant J4. |
| J4 | Modes solo compétitifs, dix armes, progression, équipement et sauvegarde. |
| J5 | Trois cartes finies, campagne et survie. |
| J6 | Après stabilisation du solo, System Link pour 2 à 8 joueurs en LAN avec serveur autoritaire, prédiction et interpolation. |
| J7 | Profilage sur matériel, endurance, corrections, finitions et validation finale. |

## Budgets à mesurer

Xenon in-order, trois cœurs et six threads matériels. Fixer la simulation, séparer soumission graphique et tâches indépendantes après profilage. Préallouer les pools, zéro allocation dynamique en combat. Conversion hors ligne des données numériques vers le big-endian Xbox et l'ordre natif PC. VMX128 seulement après validation du compilateur et gain mesuré.

| Plafond de travail en Mio | Catégorie |
|---:|---|
| 112 | Textures et détails |
| 48 | Géométrie, indices et LOD |
| 32 | Lightmaps, sondes et reflets |
| 32 | Tampons d'affichage, résolutions et post-traitement |
| 32 | Audio |
| 24 | Personnages et animations |
| 20 | Simulation, IA et navigation |
| 18 | Code, piles et runtime |
| 16 | Chargement et décompression |
| 16 | Réserve interne |
| **350** | **Maximum sur les 512 Mio partagés, à vérifier par télémétrie** |

1280 × 720, couleur et profondeur à 32 bits chacune, 7 372 800 octets bruts avant alignement dans 10 Mio d'eDRAM. Aucun MSAA par défaut, valider le tiling avant activation. 30 i/s stables au minimum (33,33 ms), objectif 60 (16,67 ms). Plafonds initiaux de 150 000 triangles, 800 appels de dessin par image, 12 personnages visibles et textures DXT 512 à 1024. Mesurer pics mémoire par catégorie, temps CPU/GPU, vblanks ratés et percentiles en combat. En cas de dépassement, réduire les particules, puis les ombres lointaines, puis le décor éloigné. Préserver arme, mains et fluidité.

## Jeu

- Sticks avec zone morte et courbe, LT vise, RT tire, A saute, B accroupit ou glisse, X recharge ou interagit, Y change d'arme, LB tactique, RB grenade, clic gauche sprint, clic droit mêlée, Start pause. Remappage, sensibilité, inversion Y, vibrations, balancement de tête et aide à la visée réglables.
- Marche 1,6 m/s, course 4 m/s, sprint 6 m/s avec accélération, inertie, saut, glissade, franchissement et sons selon surface. Visée épaulée, dispersion, recul amorti, coups à la tête, portée, vitesse, chute, pénétration par matériau et retour visuel d'impact. Sang discret sans gore.
- Trois fusils d'assaut, deux pistolets-mitrailleurs, un fusil à pompe, un fusil de précision, une mitrailleuse et deux pistolets. Quatre accessoires par arme, statistiques externes. Grenades à fragmentation, aveuglantes et fumigènes. Récompenses par série avec drone radar, frappe et tourelle.
- Classes personnalisables, XP, trente niveaux, défis et camouflages. Sauvegarde versionnée, contrôle d'intégrité et copie précédente récupérable après interruption.
- Contre bots en équipes, domination, recherche et destruction, mêlée générale. Survie par vagues avec boutique. Campagne de trois missions avec objectifs, checkpoints, dialogues et conclusion.
- IA sur maillage navigable, vision, ouïe, mémoire, couverture, flanc, grenades, repli et objectifs. Quatre niveaux modulant réaction et précision sans information cachée. Détecter le manque de progrès et recalculer avant trois secondes. Compter les blocages supérieurs à trois secondes comme échecs.
- Port industriel pluvieux de nuit, village méditerranéen au soleil, station scientifique enneigée. Trois axes et verticalité par carte, repères, collisions et réapparitions sûres. Tester les volumes avant habillage, exclure tout cube provisoire des jalons livrés.
- Menu 3D, armurerie, mode, carte, difficulté, HUD, minimap, scores, options, pause et bilan. FR/EN, navigation manette, marges TV et lecture à trois mètres.

## Production réaliste

- Une unité par mètre, yeux à 1,70 m, portes de 2,10 m. Scans CC0 individuels à vérifier sur Poly Haven ou ambientCG. Diffuse, normale, spéculaire et brillance par matière (métal, bois, tissu, peau, béton), 512 px/m au premier plan et 256 ailleurs. Détails et variations pour casser les répétitions. Biseaux, saleté, usure, rouille, coulures, fissures, câbles, végétation, débris et décalcomanies.
- Scripts Blender en ligne de commande pour génération, rig et export. Cycles avec rebonds et occlusion précalculée, sondes, cubemaps locales, espace linéaire et rendu filmique. Une lumière dynamique principale, ombres, brouillard, reflets, particules, flashs, douilles, impacts, étalonnage, bloom, grain et flou subtils. LOD, élimination des objets occultés. Interrupteur par effet pour comparaison.
- Arme FPS de 12 à 18 k triangles et texture 1024, gants et manches détaillés. Culasse, chargeur, détente et éjection animés. Recharge à vide ou tactique avec poids et arrêts, mains en IK, respiration, inertie, ressort amorti et flou périphérique.
- Soldat de 6 à 9 k triangles, trois LOD, proportions humaines et équipement plausible, 45 os au plus. Capture de mouvement réutilisable avec droits vérifiés, nettoyage et reciblage, fusion haut/bas, pieds en IK sans dérive. Départs, arrêts, virages, réactions localisées et morts variées avec articulations limitées.
- Son 48 kHz, enregistrements réels CC0, sans bips. Mixage 3D, atténuation, délai et occlusion filtrée. Tirs mêlant mécanique, corps et réverbération intérieure ou extérieure, claquement proche, pas et impacts propres au matériau avec poussière, éclats ou étincelles, voix d'équipe, ambiances par carte et musique dynamique.

## Risques et qualification

Les douze personnages au LOD maximal consommeraient 108 k triangles, laissant 24 k après une arme de 18 k. Régler LOD et visibilité sur les pires lignes de vue. Tester alignement, ordre des octets, fermeture par Guide, débranchements et journal sur support inscriptible. Une image XEX correcte peut échouer au chargement. Contrôler l'identifiant local et distinguer un refus du pilote d'affichage de l'émulateur d'un défaut matériel.

Tests unitaires PC et relecture déterministe à chaque changement. Dès que la simulation le permet, rejouer 100 rencontres sans rendu avec graines enregistrées, comparer les résultats, surveiller navigation et allocations. Exécuter deux heures d'endurance, suivre la mémoire et garder des journaux disque. Xenia Canary sert au dépistage de crashs. Seul le propriétaire valide l'exécution console. Le ZIP contient BlackMeridian/default.xex, assets, README français et notices.

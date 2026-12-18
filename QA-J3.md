# J3 • Mêlée au Quai 07

Les six images proviennent de la lecture du framebuffer PC par --match. Les trois vues larges présentent l'aire de jeu puis le passage au Silex. Les trois détails présentent les visées successives des trois armes. Les touches sont rejouées par le programme, sans repositionner les bots ni modifier les points. Un second passage teste le menu, la pause et la fin. Le pilote de capture vidéo fait suivre les adversaires visibles par des commandes automatiques. Sa cadence de sortie fixe ne mesure pas celle du matériel.

## Retour sur la première passe

1. La monture de l'Isobar empiétait sur la visée. Support abaissé et tube élargi.
2. La dernière capture répétait la même lunette. Relâchement effectif de Y entre les changements.
3. Les bottes pointaient dans la direction du fusil même en déplacement latéral. Rotation distincte du bas du corps.
4. Le casque était lisse. Ajout des fixations et de la sangle.
5. Les mains de l'opérateur ressemblaient à deux masses. Doigts et prises ajoutés au modèle distant.
6. Les silhouettes en combat avaient toutes la même teinte. Six nuances de tissu.
7. Impossible de localiser les tirs hors champ. Radar des détonations à moins de 16 mètres.
8. Le cadre rouge ne donnait pas la direction du danger. Arc orienté vers le tireur.
9. Les statistiques de fin étaient isolées. Tableau des sept participants trié par éliminations.
10. En visée rapprochée, le dernier regard pointait dans le vide. Correction du geste de souris du replay.

Les tests PC échantillonnent la position des adversaires actifs. Le seuil de blocage surveillé est 180 pas dans un rayon de 30 cm. Il ne garantit pas l'absence de tous les cas de blocage possibles. Les compteurs de rendu comptent les lots soumis par le moteur, hors texte de la plateforme. L'occupation des textures et sommets est calculée avant alignement et hors tampons du pilote. Le CPU et la fluidité sur console ne sont pas mesurés.

## Limites artistiques

Animation rigide sans capture de mouvement, IK des pieds ni ragdoll. Des glissements, des contacts approximatifs entre soldats et des intersections d'équipement sont possibles. Les trois armes partagent le même bas de carcasse, la manche et le geste de rechargement. L'éclairage reste fixe. La scène de référence de 20 × 20 mètres avec arme et soldat de qualité finale n'est pas validée. Pour la suite, prévoir sculpture originale des gants et ajout de scans textiles CC0 de Poly Haven ou ambientCG.

## Contrôle console réservé au propriétaire

- [ ] 1. Lancer Games/BlackMeridian/default.xex sur la clé depuis Aurora et vérifier le chargement puis le menu en 720p.
- [ ] 2. Vérifier la lisibilité à trois mètres et la langue via Y.
- [ ] 3. Choisir la mêlée et sa difficulté avec X puis LB ou RB. Démarrer avec A.
- [ ] 4. Tester les deux sticks, sprint, saut, glissade et collisions contre le béton.
- [ ] 5. Viser et tirer, vérifier recul, vibration, pas et tirs latéraux.
- [ ] 6. Passer par les trois armes avec Y, contrôler 30, 40 et 12 cartouches et X pour recharger.
- [ ] 7. Contrôler radar, tirs reçus, retour en jeu et progression des scores.
- [ ] 8. Vérifier Start, interruption de manette et reprise.
- [ ] 9. Attendre la fin, lire le classement, puis tester le stand de 60 secondes.
- [ ] 10. Noter les FPS aux moments chargés, quitter avec Back et récupérer default.log si disponible.

## Scène témoin 0.3.1

La zone mesure 20 × 20 m entre les repères jaunes du Quai 07. RS au titre ouvre la scène. Approcher le personnage, presser RS pour masquer ou montrer le fusil, puis utiliser Start et B pour sortir. Les trois premières vues de --review montrent la silhouette au sol et l'arme. Les trois suivantes sont des vues de détail sans arme au premier plan. Les six points de vue utilisent les mêmes modèles et le même rendu que l'inspection interactive.

Retour sur le premier passage et corrections de la scène témoin

1. Manches cylindriques. Ajout de plis et poignets resserrés.
2. Coudes très clairs. Réduction de la réflectance du tissu.
3. Brassard orange vif. Teinte des bandes assourdie.
4. Camouflage du pantalon trop contrasté. Réduction de la plage de luminance.
5. Côtés du casque nus. Supports et rails ajoutés.
6. Coques audio sans articulation. Anneaux, fixation et tige de maintien.
7. Gants lisses aux poignets. Sangles et nervures de protection.
8. Garde-main du fusil distant uniforme. Ajout d'ouïes et d'anneaux.
9. Corps de lunette sans détail. Bagues et tourelle de réglage.
10. Ombre absente sous le soldat. Projection au sol et occlusion calculée avec Blender.

Les plis sont procéduraux. Le modèle garde des angles visibles et le textile manque de finesse. Les reflets restent fixes, la scène ne propose pas encore le niveau final demandé. Aucune validation artistique n'est présumée.

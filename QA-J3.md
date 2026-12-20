# J3 • 0.4.8 • Chrono et quatre cartes

Ces captures viennent des relectures du moteur PC en 1280 × 720, avec la caméra d’exploration placée aux mêmes coordonnées que dans la 0.4.7. Les six vues montrent l'environnement hors combat. Les captures complémentaires de `--duration` passent par le salon et les réglages. La quatrième image de ce test injecte 1 024 et 987 points pour contrôler le cadrage du compteur.

| Vues larges | Vues rapprochées |
|---|---|
| ![Fret est](docs/qa/048/tour-02.jpg) | ![Cuves](docs/qa/048/tour-01.jpg) |
| ![Tranchées](docs/qa/048/front-01.jpg) | ![Façade du Vieux Port](docs/qa/048/ville-04.jpg) |
| ![Crête polaire](docs/qa/048/polar-01.jpg) | ![Seuil du laboratoire](docs/qa/048/polar-04.jpg) |

![Éléments, début de manche](docs/qa/048/duration-03.jpg)

## Dix défauts observés et corrections

1. Les cuves se confondaient avec les autres volumes du quai. Les conduites à brides et les plaques de carburant les identifient.
2. Les baies des hangars formaient une bande unie. Des vitres et des traverses la divisent.
3. Les talus avaient une teinte constante. Les traces d'humidité suivent leur hauteur et la position dans le monde.
4. Le ciel derrière les parapets paraissait vide. Une spirale de fil dessine maintenant leur silhouette.
5. Les abris se ressemblaient. Leur numéro reste visible des deux côtés avec câbles et renforts.
6. La première plaque polaire disparaissait derrière l'auvent. Elle est fixée sur le côté de la porte.
7. Le pied des laboratoires coupait net la neige. Des congères et des seuils striés font la transition.
8. Les fenêtres du port étaient des aplats sombres. Quatre vitrages alternent reflets, stores, rideaux et lumière intérieure.
9. Les flaques formaient des rectangles. Leurs contours sont irréguliers et leurs bords plus sombres.
10. Un jour laissait voir le ciel au plafond de certaines maisons. Une dalle et des poutres ferment le raccord.

Le rendu reste stylisé par la géométrie des bâtiments et le faible nombre de variantes de vitrages. Les reflets restent fixes, la tôle et la terre se répètent par endroits. Le brouillard et les contours fins demandent encore une vérification sur téléviseur.

## Mesures locales et reproduction

Configuration Linux Debug du même projet CMake que la CI. `XSDK_ROOT` pointe sur le SDK libre épinglé, `PREFIX` sur la toolchain. Les journaux détaillés de CI sont associés au commit de la branche.

```sh
pc=/dev/shm/meridian048/pc
xb=/dev/shm/meridian048/xbox
cmake -S . -B "$pc" -G Ninja -DXSDK_ROOT="$XSDK_ROOT" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$pc" -j2
ctest --test-dir "$pc" --output-on-failure -V -j2
```

```text
4: Clock: Domination 10 min, 36000 ticks, 339-403. Express, 1/30 min, pause, replay and survival checked
4: Bot kills=5749, limit reached=0, timer=100, ticks=540000, longest <0.3m=37 ticks (limit 180)
20/20 Test #18: duration .........................   Passed    0.70 sec

100% tests passed, 0 tests failed out of 20

Total Test time (real) =  26.18 sec
```

Sur 155 images journalisées, le maximum observé est de 129 088 triangles et 654 appels. Les textures occupent 92 624 128 octets, les sommets 105 173 760 et les échantillons audio 24 288 648. Le pic mémoire total et la cadence sur matériel restent inconnus.

```sh
cmake -S . -B "$xb" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$XSDK_ROOT/cmake/xsdk.cmake" -DXSDK_TOOLCHAIN="$PREFIX" -DXSDK_GLSLANG="$(command -v glslangValidator)" -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$xb" -j2
python3 scripts/verify_xex.py "$xb"/meridian.xex
```

```text
field: big 1095560 triangles 2892 batches 224184200 bytes
XEX2 PowerPC BE, title=424D3030, entry=82071358, 156 pages verified
```

Le scanner statique avertit que Xenia ignore trois instructions rldic dans plan_values et _dtoa_r. L’exécution sur console reste à valider par le propriétaire.

## Vérification Aurora 0.4.8

1. Copier le dossier complet sur la clé sans mélanger les versions. Depuis Aurora, lancer `Usb0:\Games\BlackMeridian\default.xex` en 720p.
2. Ouvrir Jouer avec A, appuyer deux fois sur ↑ et vérifier « Durée 10 MIN ».
3. Tester 1, Express et 30 avec ← / →. Vérifier la lisibilité des deux langues avec Y.
4. Lancer une partie Éléments de 1 minute sur Ligne de Cendre. Tester RT et le changement avec Y.
5. Mettre sur pause avec Start, attendre dix secondes et reprendre. Le temps restant doit rester inchangé pendant la pause.
6. Attendre les résultats, rejouer avec A puis revenir aux réglages avec Start et B. Vérifier la durée conservée.
7. En Domination 10 minutes, dépasser 60 points et vérifier la fin au chrono.
8. Essayer Pouvoirs avec LB et RB et vérifier les sons, les vibrations et la réapparition.
9. En Mini Royale, vérifier le cercle et la fin à la mort du joueur. Inspecter le quai, les tranchées, les laboratoires et les maisons en Exploration.
10. Noter tout ralentissement, disparition de décor ou blocage, avec carte et mode. Vérifier le retour à Aurora via Back.

---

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

- [ ] 1. Lancer depuis Aurora sur clé FAT32 avec le dossier complet de la 0.3.7 en 720p. Attendre le menu.
- [ ] 2. Faire ↑ → ↓ → pour choisir Ligne de Cendre en Équipes 6 vs 6 puis ↓ ← A pour le Delta 3.
- [ ] 3. Appuyer brièvement sur RT et vérifier le passage de 27 à 24. Tester LT, le son et les vibrations.
- [ ] 4. Faire ← pour le Bastion 75. Tenir RT, recharger puis changer avec ← pour le Ressac 8.
- [ ] 5. Tirer trois fois, presser X et interrompre avec RT après une cartouche. Observer la pompe et la douille rouge.
- [ ] 6. Vérifier les cinq alliés bleus, six adversaires et douze lignes de classement. Noter les FPS en plein combat.
- [ ] 7. Essayer Exploration, Start pour le plan, puis les fermes, les épaves et les passages des deux lignes de défense.
- [ ] 8. Sur Quai 07 XL, contrôler la collision des docks et des cuves puis essayer Mini Royale à douze.
- [ ] 9. Tester le contrôle des drapeaux en Domination sur Crête polaire puis les trois duos et le stand.
- [ ] 10. Vérifier la pause par déconnexion et le retour au menu, quitter avec Back et récupérer default.log si disponible.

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

## Quai étendu 0.3.3

Les replays PC --match et --review fournissent chacun six captures. --modes parcourt les lignes du menu, montre le Silex, démarre le 3 contre 3, passe à l’Isobar et lance l’élimination. Les tests sans dessin ajoutent 20 parties par nouveau mode. Ils contrôlent notamment les cibles de l’IA, la mort définitive et le passage dans les extensions.

| Défaut observé | Correction |
|---|---|
| Le menu obligeait à mémoriser plusieurs raccourcis | Quatre lignes activables à la croix, ligne active contrastée |
| Le haut du casque et le fusil sortaient du cadre du menu | Changement d’angle et recul de la caméra |
| La crosse manquait dans l’aperçu | Ajout de la crosse et de la poignée basse |
| L’aperçu du Silex touchait le bord droit | Distance de caméra par arme |
| Aucun indice visuel pour identifier son équipe | Teinte froide et repère au-dessus des alliés |
| Le radar coupait les extensions | Recalcul de l’échelle et du centre |
| L’intérieur de la lunette à la hanche présentait une coupure noire | Réflexion du panorama sur le verre, passage en vue dégagée lors de la visée |
| La manche formait une suite d’anneaux disjoints | Sections raccordées et plis décalés |
| Le tissu et la carcasse avaient le même grain | Matériaux de tissage et de métal rayé séparés |
| Les bords de carte offraient peu de repères | Ajout de pompes, gaines, caniveaux et passages latéraux |

La géométrie des mains reste anguleuse. Les ombres de contact et les reflets restent précalculés. Cette révision conserve le blocage de la validation artistique avant le jalon suivant.

## 0.3.4 • Quai 07 XL

Le test range simule quatre parcours au stick depuis le départ, dont un de 52 m vers le nord. Le test bots compte les passages dans les quatre extensions après dix secondes. Le test tour utilise six caméras fixes dans Exploration puis affiche le plan avec Start. Ces captures PC montrent les lieux, les parcours au stick sont testés séparément.

Les cuves, le triage et les transformateurs donnent des points de repère aux trois axes. La première vue de la halle indiquait encore « Conteneurs ». Le seuil du secteur est avancé de deux mètres avant la toiture. Les volumes des cuves restent rectangulaires pour les collisions, les wagons sont immobiles et les ombres sont précalculées. La répétition des citernes et des structures est visible. Sur console, surveiller en priorité les vues diagonales d’un bout à l’autre de la carte et les chutes de cadence en combat.

## 0.3.5 • Ligne de Cendre

Le replay PC --front produit six vues en exploration (trois larges, trois détails), les sélections et l’ouverture de 3 Duos, Mini Royale avec une graine fixe, le plan, une caisse puis le ramassage. Les six caméras de visite sont placées pour l’inspection. Les séquences suivantes passent par les commandes du jeu. Le test bots ajoute 25 parties par combinaison des deux cartes et deux nouveaux modes, avec contrôle du ciblage et des déplacements. Les tests isolent aussi le tir allié, les dégâts hors zone, la pause, les caisses et le redémarrage.

| Observation initiale | Modification |
|---|---|
| Terre surexposée | Réduction du contraste de la lumière directe |
| Dessous des abris aussi lumineux que le ciel | Ombres précalculées au sol |
| Sacs en suspension | Hauteur ajustée à chaque talus |
| Sacs anguleux et clairs | Profils supplémentaires, tissu assombri et normales rectifiées |
| Soleil ovale | Correction du rayon horizontal |
| Anciens reflets bleus du port | Second panorama pour les lunettes |
| Lampes sans attaches visibles | Cages, brides et câblage |
| Raccords nets au pied des talus | Herbes sèches, graviers et assombrissement de contact |
| Bâtiments lointains uniformes | Corniches, ouvertures latérales et fers saillants |
| Caisse hors champ à l’approche du joueur | Regard incliné dans le replay de ramassage |

Le rendu reste celui d’un prototype. Répétitions des renforts, sacs facettés, fumée distante fixe, collisions simplifiées et sol jouable à une seule hauteur. Les crédits et les limites de l’animation du témoin restent applicables. Vérifier la lisibilité des couleurs et le coût de la diagonale sud-est sur console.

## 0.3.6 • Crête polaire et Domination

Le replay PC --polar propose trois vues générales, trois détails, le menu, la prise du point central, la suite du combat, le plan et le score. Les six caméras de visite sont positionnées dans le moteur. La séquence de jeu utilise les commandes à partir du menu. Les tests sans dessin ajoutent 12 parties de Domination sur chaque carte, des parcours au stick sur les quatre axes et des cas de capture, contestation, changement de camp, victoire et remise à zéro.

| Première passe | Correction |
|---|---|
| Mât devant le viseur | Masquage à moins d’un mètre, cercle conservé |
| Distances illisibles sur le ciel | Fond sombre pour les trois distances |
| Pourcentage perdu dans la neige | Fond et barre de capture colorée |
| Objectifs difficiles à identifier en pause | Lettres sur le plan |
| Neige grise et trop contrastée | Éclaircissement et modulation des normales |
| Laboratoires similaires | Numéro sur les deux façades de chaque bâtiment |
| Toits trop uniformes | Toitures en pente sur une partie des bâtiments |
| Murs plats | Échelles, gaines, prises d’air et glaçons |
| Flancs exposés | Deux galeries couvertes |
| Sol lumineux sous les galeries | Ombres au sol précalculées |

Le relief montagneux est un panorama. Les bâtiments sont fermés, les échelles décoratives, la neige ne se déforme pas et le sol reste horizontal. Les câbles et les tubes supérieurs sont décoratifs. Les compteurs de rendu décrivent les lots soumis sur les vues mesurées. Mesurer la mémoire et les FPS sur Xbox.

## 0.3.7 • Grand front

La commande --arsenal place la caméra PC dans six secteurs en exploration. Les trois premières vues montrent les docks et le flanc des épaves. Les trois suivantes montrent les éjections de près. Les trois dernières ouvrent les fiches du menu. Les positions sont imposées pour comparer les rendus. Utiliser --match pour la mêlée et --polar pour le classement complet à douze.

| Observation | Modification ou limite |
|---|---|
| Acier des nouvelles armes trop plat | Même éclairage de bord que le Fracture |
| Cartouches latérales du Ressac sans amorce | Culots et amorces en relief |
| Œilleton noir sur fond sombre | Bague métallique sur la face arrière |
| Pieds de visée lisses | Boulons traversants et molette crantée |
| Hausse du Bastion trop uniforme | Repères et vis de réglage |
| Capot du Delta peu lisible | Rainures, attaches et repères latéraux |
| Approvisionnement trop semblable entre armes | Cartouches individuelles pour le Ressac et boîte à bande mobile du Bastion |
| Portée des tirs du Ressac mal décrite au menu | Nombre de plombs et dégâts par plomb sur sa fiche |
| Rails décalés sur le plan après agrandissement | Recalcul en coordonnées du terrain |
| Ancien panneau de score limité à sept lignes | Douze places et rangs à deux chiffres |

Les silhouettes des épaves restent sommaires, particulièrement dans le contre-jour. Les fermes se ressemblent et les mains partagent une animation de base. Les reflets restent précalculés. Le test de deux heures, les mesures en conditions réelles et la validation visuelle du témoin restent à faire.

Le test --patrol avance trois secondes vers B en Domination sur Ligne de Cendre, vise et tire par intervalles puis change deux fois d’arme. Il enregistre une image par seconde pendant 26 secondes et contrôle le budget de 150 000 triangles et 800 appels sur chaque image.

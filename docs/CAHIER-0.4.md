# Cahier des charges 0.4.0 • Salon, Pouvoirs, mouvement

Base : branche `sons-et-armes-0.3.8` (sons à 256 prises, maniement revu). Demande du propriétaire, 19 décembre 2026 : un salon façon Call of Duty, un mode avec des pouvoirs réalistes et stylés, des mouvements réalistes (accroupi qui reste, sauts stylés), des cartes plus réalistes.

## 1. Salon

- Nouvel écran d'accueil `Screen::Lobby`, affiché au lancement réel (PC et Xbox). Les relectures automatiques gardent l'écran de réglages pour rester comparables.
- Scène 3D : l'opérateur au premier plan à droite et son escouade de cinq soldats alignés derrière lui sur le quai, éclairage de fin de journée, caméra plus large que l'ancien titre.
- Colonne gauche, cinq entrées : JOUER, POUVOIRS, STAND DE TIR, INSPECTION, QUITTER. Haut/bas pour se déplacer, A pour valider, B pour revenir.
- Panneau escouade : six noms, rang de session, état PRÊT.
- Bandeau bas : arme de départ et les deux pouvoirs équipés (LB et RB), niveau et XP de session.
- Sous-panneau POUVOIRS : deux lignes (LB, RB), gauche/droite change le pouvoir. Description, durée, recharge. Un pouvoir ne peut pas occuper les deux emplacements.
- XP de session : 100 par élimination, 10 par touche, bonus victoire. Niveau = XP / 1000 + 1. Conservée entre les parties tant que le titre tourne.
- Écran de réglages : B revient au salon. Pause > Menu principal revient aux réglages comme avant.

## 2. Mode POUVOIRS

- Nouveau mode `Mode::Powers`, ajouté en fin d'énumération : six contre six, premier à 30 éliminations ou meilleur total après 120 s. Les pouvoirs sont aussi actifs en Exploration pour s'entraîner.
- Deux pouvoirs équipés, LB et RB. Recharge affichée en bas au centre avec jauge et touche.
- Cinq pouvoirs, chacun avec effet de jeu, effet visuel, son dédié, recharge :

| Pouvoir | Effet | Durée | Recharge |
|---|---|---|---|
| RUÉE | Poussée de 7 m en 0,2 s dans la direction du stick, aussi en l'air. Champ de vision élargi, traînées. | 0,2 s | 4 s |
| ONDE DE CHOC | Au sol : impact immédiat. En l'air : piqué puis impact. 7 m de rayon, jusqu'à 90 dégâts, recul et vacillement des bots, secousse, anneau de poussière. | instant | 9 s |
| TEMPS MORT | Le monde tourne à 30 %, le joueur garde sa vitesse. Teinte froide, battements. | 4,5 s | 15 s |
| THERMIQUE | Ennemis visibles à travers les murs en signature chaude, sur le radar aussi. Décor assombri. | 6 s | 13 s |
| BOUCLIER | Dégâts reçus réduits de 70 %. Liseré cyan. | 4 s | 12 s |

- Passif du mode : double saut propulsé (deuxième A en l'air), bouffée d'exosquelette.
- Bots ennemis du mode : esquive rapide (vitesse ×2,6 pendant 0,35 s) quand ils survivent à une touche, une fois toutes les 3 s.

## 3. Mouvement (tous les modes)

- Accroupi hybride : appui bref sur B = bascule accroupi, qui reste. Maintien 0,4 s = allongé. Nouvel appui : debout (depuis allongé : accroupi). A ou sprint relèvent.
- Allongé : yeux à 0,42 m, 0,8 m/s, dispersion minimale, pas de saut.
- Glissade en sprint conservée. Saut pendant la glissade : garde la vitesse.
- Saut : contrôle en l'air réduit (élan conservé), roulis caméra léger en l'air, réception amortie selon la hauteur de chute.
- Escalade : A face à un obstacle bas. Jusqu'à 1,15 m et fin : franchissement par-dessus. Jusqu'à 2,1 m et épais : montée sur le dessus. Animation caméra et arme, sons.
- On peut se tenir sur les obstacles (caisses, murets, blocs) et en tomber.

## 4. Cartes

- Mesure : la vue la plus chargée des relectures soumet déjà 149 349 triangles pour un plafond de 150 000. Ajouter du détail sans alléger le lointain ferait échouer le budget.
- Reporté à la 0.4.1 : simplification du décor lointain par lots, puis détails de proximité (palettes, câbles, flaques, éclairages de quai, sacs et planches dans les tranchées, congères sur la station), sans dépasser le budget.

## 5. Contraintes

- Code commun C++17, mêmes chemins PC et Xbox, pas d'allocation en combat, budgets SPEC.md.
- Sons nouveaux générés par `scripts/audio/powers.py`, WAV mono 16 bits 48 kHz, créations originales.
- CTest complet vert, captures moteur du salon, des pouvoirs et du mouvement.
- Version 0.4.0.0, README et DECISIONS à jour.

## 0.4.9 • Grande bataille, contenu, réalisme

Demande du développeur : reprendre la toute dernière version (0.4.8 de Codex), améliorer, ajouter du contenu, plus de réalisme, des parties plus grandes et plus longues.

1. Parties plus grandes : mode 10 contre 10 (19 bots), Vieux Port par défaut, entrée directe au salon.
2. Parties plus longues : 20 min par défaut pour la bataille, durées 45 et 60 min.
3. Contenu : séries d'éliminations (radar, mortier, barrage) avec sons, annonce et compteur.
4. Réalisme : poussière et étincelle aux impacts.
5. Budget 360 tenu avec vingt soldats à l'écran : niveau de détail supplémentaire, capture `--battle` qui l'impose (moins de 800 appels et 150 000 triangles).
6. Tests : règles de la bataille, séries, remise à zéro, poussière, six batailles complètes au Vieux Port sans bot bloqué ni dans un mur, au moins 20 éliminations chacune.
7. Version 0.4.9.0, README, DECISIONS, captures docs/qa/049.

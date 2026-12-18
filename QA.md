# Revue visuelle J0 • PC

Trois images complètes et trois détails par série. Les captures sont obtenues avec SDL en rendu logiciel, à partir de la police de xsdk, via une manette virtuelle. Les trois détails sont extraits du tampon d'affichage par le programme. Aucun rendu Xbox ou Xenia dans cette revue.

| Fichiers dans les dossiers avant et après | Contenu |
|---|---|
| 01-offline, 02-ready, 03-active | Débranché, au repos, puis manette virtuelle active avec changement de langue |
| 04-status, 05-stick, 06-buttons | État, axe et gâchette gauche, puis touches et compteur |

Le premier passage est lisible à l'écran PC mais hiérarchise mal l'état de la manette. Les principaux risques restent la distinction entre repos et absence de signal, et la lisibilité à distance.

| N° | Constat sur la première série | Modification contrôlable sur la seconde |
|---|---|---|
| 1 | Le filet touche les accents du statut. | Statut déplacé au-dessus du filet avec marge. |
| 2 | « DÉCONNECTÉE » ne dit pas quoi faire. | Invitation à brancher la manette. |
| 3 | Le numéro de port est absent. | Port 1 nommé lors de la connexion. |
| 4 | Sans signal, les axes et gâchettes imitent le repos. | Tirets réservés à l'absence de signal. |
| 5 | Le signe + sur les zéros encombre les axes. | Affichage signé uniquement pour les valeurs négatives. |
| 6 | Jauges sans graduation. | Cinq segments de 20 points. |
| 7 | Boutons, épaules et croix forment une seule ligne indifférenciée. | Deux séparateurs et espacement des groupes. |
| 8 | La couleur seule signale une touche active. | Soulignement en plus de la couleur. |
| 9 | Les raccourcis du bas sont dispersés et RAZ est abrégé. | Deux colonnes alignées et libellé complet. |
| 10 | L'appui sur A ne visualise pas la commande de vibration. | Témoin bref à côté du compteur, sans prétendre mesurer les moteurs. |

Après correction, la police bitmap conserve des marches d'escalier à fort grossissement. Il faut encore contrôler la netteté, le contraste, le recadrage TV, la reprise après Guide et la réponse réelle des moteurs sur matériel. Le diagnostic ne représente pas encore le niveau artistique du FPS.

## Vues comparables

| Cas | Avant | Après |
|---|---|---|
| Déconnexion | [Image 1](docs/qa/before/01-offline.png) | [Image 1](docs/qa/after/01-offline.png) |
| Repos | [Image 2](docs/qa/before/02-ready.png) | [Image 2](docs/qa/after/02-ready.png) |
| Appuis simultanés | [Image 3](docs/qa/before/03-active.png) | [Image 3](docs/qa/after/03-active.png) |
| Statut | [Détail 4](docs/qa/before/04-status.png) | [Détail 4](docs/qa/after/04-status.png) |
| Axes | [Détail 5](docs/qa/before/05-stick.png) | [Détail 5](docs/qa/after/05-stick.png) |
| Boutons | [Détail 6](docs/qa/before/06-buttons.png) | [Détail 6](docs/qa/after/06-buttons.png) |

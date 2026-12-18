# J2 • Stand de tir du Quai 07

Le mode --replay avance la simulation par pas de 1/60 s et lit directement le framebuffer OpenGL en 1280 × 720, avant échange des tampons. Il reproduit une entrée dans le stand, un tir, un pas de côté, une visée, un rechargement et une approche. Le compteur de FPS est masqué dans ces vues à temps imposé. Les vues rapprochées utilisent les transformations d'arme du jeu. Les trois vues de menu proviennent d'une seconde partie automatisée.

## Dix problèmes observés et changements apportés entre les passes

1. Chronomètre confondu avec la grue. Fond sombre et chiffres géométriques.
2. Points illisibles sur la tôle. Bloc séparé et cinq chiffres pour les scores élevés.
3. Comptage des tirs mal aligné. Deux colonnes fixes pour impacts et tirs.
4. Munitions noyées dans le béton clair. Jauge par cartouche avec alerte de fin de chargeur.
5. Le point rouge ressemblait à un caractère. Réticule dessiné au centre de la projection.
6. Étoile de tir uniforme. Faisceau irrégulier resserré à la bouche.
7. Le tube de visée était presque noir. Reflets de bord et graduations de réglage.
8. Manche trop régulière. Reliefs décalés et coutures ajoutées.
9. Rechargement peu lisible sur le canon. Fond et progression liés au temps restant.
10. Paroi industrielle vide à gauche. Conduites, brides et marquages supplémentaires.

## Limites visuelles et techniques

La lumière des pièces mobiles est approximative. Des arêtes scintillent sans anticrénelage. Les ombres des cibles sont absentes et l'asphalte se répète. Les mains et le chargeur n'ont pas encore d'IK. Cette carabine procédurale ne valide pas le niveau final. La scène de référence demandera un modèle haute définition original, des tissus et métaux issus de scans CC0 de Poly Haven ou ambientCG, ainsi que l'accord du propriétaire.

Les parties accélérées du test range sont des passages de stand sans rendu, pas des matchs de bots ni deux heures d'endurance réelle. Le chronomètre dépend du temps simulé. Le mixeur délivre le même signal à gauche et à droite. Les performances GPU, la latence et le plafond mémoire sur matériel restent à mesurer.

## À vérifier par le propriétaire sur console

- [ ] 1. Scanner la clé dans Aurora et lancer default.xex.
- [ ] 2. Vérifier le menu, les marges et la langue avec Y.
- [ ] 3. Appuyer sur A, voir le stand, le minuteur et 30 cartouches.
- [ ] 4. Tester les deux sticks, le sprint, le saut et les collisions.
- [ ] 5. Tester accroupissement et glissade avec B.
- [ ] 6. Viser avec LT et tirer avec RT. Contrôler son, recul et vibration.
- [ ] 7. Toucher une cible, vérifier le score et recharger avec X.
- [ ] 8. Vérifier Start, la reconnexion de manette et la reprise.
- [ ] 9. Attendre la fin, lire les statistiques et recommencer avec A.
- [ ] 10. Relever les FPS, quitter avec Back et récupérer default.log si disponible.

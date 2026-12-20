# Cahier des charges 0.5.0 • Grand Royale

Demande du développeur : « encore plus de réalisme, pousse au max, plus de gens, et un gros battle royale vraiment grand comme Fortnite ».

## Ce qui est livré

1. Mode Grand Royale à 32 joueurs, accessible depuis le salon et le cycle des modes.
2. Une cinquième carte, l'Île de Meridian (576 × 792 m), avec sept lieux-dits, trente bâtiments où entrer, des routes, des forêts, des rochers, une plage et un lagon, une mer jusqu'à l'horizon.
3. Saut depuis un avion, chute dirigée, voile, atterrissage.
4. Butin d'armes au sol avec cinq raretés, inventaire limité à ce qu'on ramasse.
5. Tempête en six phases avec un mur visible, un compte à rebours et le nombre de survivants.
6. Fil des éliminations, classement TOP n / 32.
7. Réalisme : chute des balles selon la vitesse de bouche, brume d'horizon, mer animée.
8. Budget 360 : moins de 800 appels et 150 000 triangles sur les douze vues de `--grand`, qui sert aussi de test.
9. Tests : règles, saut et atterrissage sans dégâts, butin et rareté, la mer qui arrête le joueur, une partie complète de 4 minutes avec les six phases et des bots qui restent sur la terre.

## Limites connues

- La surface n'atteint pas celle d'une île de Fortnite : le graphe de marche est limité à 65 535 cellules (index sur 16 bits) et la mémoire de la 360 à 512 Mo.
- Les bots n'entrent pas dans les maisons de l'île (graphe à 2 m), ils ne sautent pas de l'avion (ils commencent au sol) et ne ramassent pas d'armes.
- Le sol de l'île est plat.

## Suites possibles

Graphe de marche sur 32 bits et relief, bots qui sautent et pillent, véhicules, objets de soin propres au mode, et une deuxième île.

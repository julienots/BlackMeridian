# BLACK MERIDIAN • J3

FPS solo sur l'Île de Meridian, Vieux Port, Crête polaire, Ligne de Cendre et Quai 07 XL pour Xbox 360 RGH/JTAG sous Aurora. La validation sur console appartient au propriétaire. L'exécutable homebrew est non signé. Utiliser uniquement une console déjà préparée, hors Xbox Live.

![Salon d'escouade au Quai 07, capture PC du moteur](docs/qa/salon/salon-01.jpg)

## Éléments lourds, équipes jusqu'à 16 contre 16, mémoire 360 • 0.5.4

**Correctif console** : la 0.5.3 manquait de mémoire au chargement sur la 360 (`NtAllocateVirtualMemory ... 0xC0000017` dans default.log). Les textures carrées passent de 1024 à 512 px sur console et PC (les panoramas de ciel gardent 2048 × 1024), les touffes d'herbe sont moitié moins nombreuses et les copies lointaines plus légères. Les données graphiques passent de 234 Mo à 185 Mo. Le log Xbox indique désormais les Mo de maillages et de textures chargés.

**Quatre nouveaux éléments** (Y pour changer, huit en tout) :

| Élément | Énergie | Effet |
|---|---:|---|
| MÉTÉORE | 70 | Appelé sur le point visé (90 m au plus). Il tombe du ciel une seconde plus tard, derrière la cible, avec une traînée de feu et un marqueur au sol, puis écrase tout dans un rayon de 10 m (210 dégâts au centre, brûlure, projection). |
| TROU NOIR | 85 | Une graine sombre vole 20 m puis s'ouvre. Pendant 3 s, elle aspire les ennemis dans un rayon de 16 m et les ronge, puis explose (150 dégâts dans un rayon de 8 m, projection). |
| DÉFLAGRATION | 26 | Le « fusil à pompe » des éléments : un cône de force de 9 m qui projette et frappe fort à bout portant (jusqu'à 130 dégâts). |
| SÉISME | 55 | Le poing dans le sol : un anneau qui court jusqu'à 12 m, blesse et repousse tout le monde autour. |

**Équipes plus grandes** : sur l'écran de réglages, la nouvelle ligne **JOUEURS** propose 6, 8, 9, 10, 12 ou 16 joueurs par équipe (jusqu'à 32 joueurs) en Équipes, Pouvoirs, Éléments et Domination. La limite d'éliminations augmente avec l'effectif (45 pour 9 contre 9).

![Météore, trou noir, déflagration, réglage 12 contre 12](docs/qa/054/elements.jpg)

## Relief et armes de poing • 0.5.3

- **L'île n'est plus plate** : le Mont du Pic culmine à 24 m au nord-ouest, une crête longe l'est des bois et des collines basses occupent le sud. Les plages, les lieux-dits et leurs abords restent plats. Le joueur monte et descend les pentes sans sautiller et sans dégâts de chute. Arbres, rochers, buissons, herbe et routes suivent le terrain.
- **Les collines cachent** : les bots ne te voient pas à travers une colline, et ni les balles, ni les grenades, ni les roquettes ne la traversent. Les impacts et les rebonds se font sur la pente.
- **Pistolet AIGUILLE 15 refait** : culasse arrondie et chanfreinée au nez, stries de manipulation avant et arrière, fenêtre d'éjection avec le canon visible, organes de visée à queue d'aronde avec points lumineux, couronne de bouche, pontet arrondi, queue de castor, arrêtoir de culasse, levier de démontage, bouton de chargeur.
- **Revolver TAUREAU 6 refait** : carcasse et pontet arrondis, canon avec tenon sous le canon sur toute sa longueur et bande ventilée, guidon à insert rouge, chien à crête striée, poignée en noyer d'une seule pièce.
- Les poignées de toutes les armes de la 0.4.1 sont désormais moulées d'une seule pièce, avec renflement et panneaux striés, au lieu d'un empilement de blocs.

![Relief vu de la voile et depuis le pré, pistolet et revolver refaits](docs/qa/053/relief-armes.jpg)

## Ciel, soleil et mer • 0.5.2

- **Un vrai ciel** sur l'île à la place de la photo : bleu profond au zénith, chaud du côté du soleil bas, et qui se fond dans la brume à l'horizon, sans ligne de raccord. Des cirrus et des cumulus éclairés par le soleil dérivent lentement.
- **Le soleil** a son disque et son halo. Quand on le regarde et que rien ne le cache (mur, maison, tronc), il éblouit et laisse des reflets d'objectif en travers de l'image.
- **Écume** : toutes les huit secondes, une vague remonte la plage en ligne d'écume puis se retire. Le sable mouillé n'est plus une bande blanche fixe.
- **Mouettes** qui planent et tournent au-dessus de la plage la plus proche.
- **Bruits de pas** selon le sol de l'île : herbe, sable sur la plage, plancher dans les maisons.

![Ciel, nuages et soleil depuis la voile, le bourg, le phare face au soleil](docs/qa/052/ciel.jpg)

## Île plus réaliste • 0.5.1

- **Ombres portées** : bâtiments, arbres, rochers, conteneurs et miradors projettent au sol de longues ombres douces, à l'opposé du soleil bas de fin d'après-midi, avec un assombrissement au pied des murs. Elles sont calculées au 1 m puis appliquées à un sol trois fois plus fin qu'avant (cases de 3 m).
- **Herbe** : 25 000 touffes et quelques fleurs sur les prés près de toi. Elles disparaissent au loin et ne coûtent rien vues de l'avion.
- **Les autres sautent aussi** : les 31 bots quittent l'avion le long de sa trajectoire. On les voit tomber, ouvrir leur voile et planer jusqu'à leur point d'atterrissage pendant la première demi-minute. Ils ne combattent et ne peuvent être touchés qu'une fois au sol.
- **Ambiance sonore de l'île** : vagues qui déferlent sur la plage, vent dans les pins, cris de mouettes de temps en temps.

![Ombres longues vues de la chute, herbe et ombres des pins au sol](docs/qa/051/ile.jpg)

## Grand Royale à 32 sur l'Île de Meridian • 0.5.0

Dans le salon, **Grand Royale** lance une partie à 32 joueurs (toi et 31 bots) sur une nouvelle carte, l'**Île de Meridian** : 576 × 792 m de jeu, environ 0,23 km² de terre, onze fois le Quai 07 et plus de quatre fois le Vieux Port. Ce n'est pas la taille de l'île de Fortnite (plusieurs km²) : la 360, sa mémoire et le format du graphe de marche (65 000 cellules) fixent la limite actuelle.

- **Le saut** : la partie commence dans un avion qui traverse l'île sur un cap au hasard. **A** pour sauter, stick gauche pour diriger la chute, regarder vers le bas pour piquer. La voile s'ouvre seule à 80 m, puis on plane jusqu'au sol sans dégâts. On ne peut pas tirer avant d'avoir touché le sol.
- **Le butin** : on commence avec le pistolet AIGUILLE 15. 96 armes sont posées sur l'île, dont la moitié sur les planchers des maisons, chacune avec un faisceau à la couleur de sa rareté : commun, peu commun, rare, épique ou légendaire. Chaque niveau ajoute 10 % de dégâts. Marcher dessus prend l'arme, une meilleure rareté remplace la tienne, un doublon donne des munitions. Y ne fait défiler que les armes que tu possèdes.
- **La tempête** : six phases. La zone attend, puis se referme sur un nouveau cercle tiré au hasard à l'intérieur du précédent (430, 250, 150, 90, 48, 20 m, puis 0). Un mur violet la matérialise. L'écran affiche les survivants, le rayon et le temps avant la prochaine fermeture.
- **Sept lieux-dits** : Port-aux-Sels (port, quais, bateaux), Bourg-Meridian (place, église, dix maisons), Base Orion (hangars, casernes, conteneurs, miradors, héliport), Le Phare, Ferme du Pic (grange, silos, champs), Les Pins (cabanes en forêt) et La Carrière. Trente bâtiments où entrer, des routes de terre, 420 arbres, 70 rochers, une plage et un lagon tout autour.
- **Fil des éliminations** à gauche, classement final « TOP n / 32 » et « VICTOIRE ROYALE » pour le dernier en vie.
- **Réalisme** : les balles tombent avec la distance, selon la vitesse de bouche de chaque arme (environ 25 cm à 200 m pour un fusil, bien plus pour un pistolet). La brume avale l'horizon, la mer est animée et se fond dans la brume vue d'avion, et le soleil de fin d'après-midi baigne l'île.

Durée par défaut : 15 minutes, réglable de 1 à 60 minutes.

![Grand Royale : l'avion, la voile au-dessus de Bourg-Meridian, Port-aux-Sels, la tempête](docs/qa/050/royale.jpg)

## Grande bataille 10 contre 10 • 0.4.9

Dans le salon, **Grande bataille** lance un 10 contre 10 au Vieux Port (192 × 264 m) pour 20 minutes : toi et neuf alliés contre dix ennemis. La carte et la durée se changent ensuite sur l'écran des réglages, jusqu'à 60 minutes. En Express, la première équipe à 75 éliminations gagne. Le tableau des scores garde douze lignes, et ta ligne reste visible même si tu es plus bas.

**Séries d'éliminations**, sans mourir, dans toutes les parties avec bots :

| Série | Récompense |
|---:|---|
| 3 | Radar 30 s : les ennemis clignotent sur la mini-carte |
| 5 | Mortier : cinq obus, appel radio, sifflement, sur l'ennemi le plus proche du viseur (8 à 120 m) |
| 8 | Barrage : dix obus sur une zone plus large |

La série s'affiche sous la mini-carte et repart à zéro à la mort.

**Réalisme** : chaque balle qui touche un mur ou le sol soulève une étincelle et un petit nuage de poussière. Au-delà de 30 m, et au-delà des quatre plus proches, les soldats passent sur un modèle simplifié en trois morceaux, pour que vingt soldats tiennent dans le budget de la 360.

![Grande bataille : départ, foule à l'écran, mortier, impacts](docs/qa/049/bataille.jpg)

## Parties à la carte • 0.4.8

Dans le salon, choisir **Jouer**, **Mode Pouvoirs** ou **Mode Éléments** avec ↑ / ↓ puis A. Depuis la ligne Mode, **↑ ↑** sélectionne **Durée**. Régler avec **← / →**, puis **A** pour jouer. La durée initiale est de **10 minutes**. Chaque pression ajoute ou retire une minute entre 1 et 30, puis 45 et 60 minutes. Avant 1 ou après 60, **Express** retrouve les anciennes parties courtes. Le choix reste mémorisé jusqu’à la fermeture du jeu.

En Mêlée, Équipes, 3 Duos, Pouvoirs et Éléments, le meilleur total d’éliminations au terme du temps de jeu l’emporte. En Domination, les points des drapeaux départagent les équipes. La pause arrête le décompte. En Mini Royale et Élimination, la durée choisie est une limite et la manche peut se terminer plus tôt avec la mort du joueur ou la victoire du dernier survivant. Le stand dure toujours une minute. L’exploration reste libre.

![Réglage de durée sur PC](docs/qa/048/duration-01.jpg)

Les quatre cartes gardent leurs dimensions. Les cuves et les hangars du Quai ont des repères industriels, les tranchées des abris numérotés et du fil de fer en spirale, la station des seuils enneigés et des vitrages, le Vieux Port des façades éclairées et des intérieurs retravaillés. [Six vues du moteur PC et contrôles sur console](QA-J3.md).

## Feu, fumée et mains réalistes • 0.4.7

Le feu n'est plus fait de blocs : flammes, explosions, boules de feu, éclairs et lueurs de bouche sont des sprites doux en mélange additif, et la fumée assombrit ce qu'elle couvre au lieu d'être une boule grise. Une explosion gonfle en lobes jaunes qui refroidissent vers l'orange, puis une colonne de fumée monte, s'étale et se dissipe. En mode Éléments, les mains portent des gants mi-doigts (bout des doigts nus, ongles, phalanges, sangle au poignet) et l'élément tenu éclaire les mains. La flamme dans la paume monte, ondule et vacille.

## Mode Éléments • 0.4.6

Un mode sans armes : six contre six, mains nues, et quatre éléments sur la gâchette droite. Y (ou la croix gauche / droite) change d'élément. Une jauge d'énergie remplace les munitions et se recharge seule. LB et RB gardent les pouvoirs choisis dans Équipement, et le double saut marche aussi.

| Élément | Gâchette | Effet | Énergie |
|---|---|---|---:|
| Feu | Maintenir | Lance-flammes de 9 m qui enflamme : brûlure de 3 s | 37 / s |
| Boule de feu | Appui | Projectile en cloche, explosion de 5,5 m qui met le feu | 35 |
| Foudre | Appui | Éclair sur l'ennemi le plus proche du viseur à 38 m (55), puis rebondit sur deux voisins (32) | 30 |
| Glace | Appui | Éclat rapide (40) qui ralentit la cible à 40 % pendant 3 s | 14 |

Les ennemis répondent par des boules de feu. Un corps en feu se voit de loin. On choisit le mode au salon (Mode Éléments) ou sur la ligne Mode des réglages.

![Lance-flammes, boule de feu, éclair en chaîne et éclat de glace](docs/qa/salon/elements.jpg)

## Réalisme, deuxième passe • 0.4.5

- **Pluie sur le Vieux Port** : rideaux de pluie autour du joueur, ciel gris, rues assombries, bruit de pluie et de gouttières, tonnerre au loin. À l'abri d'un toit, la pluie s'arrête.
- **Balles traçantes** : une balle sur deux des bots et une sur trois des vôtres laisse une traînée lumineuse ; un tir manqué passe tout près.
- **Les bots rechargent** : chargeur vide, deux secondes et demie sans tirer, et on entend le chargeur tomber et entrer. C'est le moment d'avancer.
- **Les bots se replient** : sous 45 PV, un bot rompt le contact et recule de dix mètres, une fois par vie.
- **Dégâts par zone** : tête ×3, torse ×1, jambes ×0,75.
- **Endurance** : six secondes de sprint, puis le souffle court et un simple trot jusqu'à récupérer.

![Pluie sur l'avenue et combat dans les rues du Vieux Port](docs/qa/cartes/pluie.jpg)

## Réalisme • 0.4.4

- **Impacts qui restent** : chaque balle laisse un trou dans le mur, le meuble ou le sol, avec éclats et fissures. Les 40 derniers restent visibles.
- **Murs fins traversés** : cloisons, murs de maison et meubles fins laissent passer une balle de fusil ou de pistolet, avec 50 % des dégâts (70 % pour les gros calibres). Béton épais, conteneurs, casiers et voitures arrêtent tout. Pas de traversée pour les fusils à pompe.
- **Respiration en lunette** : avec le Méridien 50, la Vigie 7 ou l'Isobar en visée, le réticule dérive au rythme du souffle. Clic du stick gauche pour retenir sa respiration quatre secondes, ensuite le tireur est essoufflé et ça tremble davantage. Accroupi ou allongé, la dérive diminue.
- **Chutes** : au-delà d'environ quatre mètres, la réception coûte de la vie.
- **Recul à l'impact** : une balle reçue fait bouger la visée.
- **Acoustique** : sous un toit, la détonation claque contre les murs et l'écho extérieur est étouffé.

![Impacts dans une cloison de la capitainerie](docs/qa/cartes/impacts.jpg)

## Vieux Port, quatrième carte • 0.4.3

Une ville portuaire disputée, 192 × 264 m, trois fois la surface du Quai 07, dans la lumière du matin. Grande avenue, place avec fontaine et monument, rues transversales et deux rues latérales, trottoirs, passages piétons, plaques d'égout et flaques. Onze maisons et boutiques et quatre entrepôts où l'on entre : portes, fenêtres à volets dont on peut sauter, deux pièces, meubles qui servent de couverts, plafonds en données. Des façades de deux et trois étages avec balcons et toits de tuiles ferment l'horizon. Voitures garées ou brûlées sur lesquelles on peut monter, arbres, lampadaires, poteaux électriques avec câbles, murets de jardin, bennes, barricades de sacs de sable et gravats.

On la choisit sur la ligne Carte de l'écran de réglages (droite deux fois depuis le Quai). Tous les modes y tournent : les apparitions, les caches de ravitaillement, les points de Domination et la zone de Mini Royale s'étalent à l'échelle de la carte.

![Vieux Port : l'avenue, la place, une rue latérale, une maison dehors et dedans, un entrepôt](docs/qa/cartes/vieux-port.jpg)

## Premier bâtiment où l'on entre • 0.4.2

La capitainerie du Quai 07, au sud-ouest près du Terminal Sud, est le premier bâtiment ouvert : 12 × 8 m, deux pièces reliées par une porte intérieure, une porte côté quai et une porte côté est, cinq fenêtres dont on peut sauter (stick en avant et A, le corps se replie pour passer). Bureau, casiers, armoire et table servent de couverts, deux tubes fluorescents éclairent l'intérieur. Les bots y entrent aussi : la grille de navigation passe par les portes.

Pour la suite, le moteur accepte maintenant 600 obstacles par carte (300 avant), des cartes jusqu'à 256 × 352 m (128 × 176 avant) avec 65 000 cellules de navigation, et les plafonds sont décrits dans les données de chaque carte.

![La capitainerie : dehors, porte, les deux pièces, sortie par la fenêtre](docs/qa/cartes/capitainerie.jpg)

## Arsenal • 0.4.1

Six nouvelles armes rejoignent les six d'origine, soit douze au choix sur la ligne Arme et en partie (gauche / droite ou Y).

| Arme | Catégorie | Cartouches | Particularité |
|---|---|---:|---|
| Méridien 50 | Fusil anti-matériel à verrou | 5 | Une balle au corps suffit, culasse à manœuvrer après chaque tir |
| Vigie 7 | Fusil de tireur d'élite semi-automatique | 10 | Lunette moyenne, 62 dégâts |
| Granit 20 | Fusil de combat 7,62 automatique | 20 | Viseur reflex, recul marqué |
| Aiguille 15 | Pistolet | 15 | Le plus maniable, visée rapide |
| Taureau 6 | Revolver | 6 | Tête à un coup de près, barillet rechargé au chargeur rapide |
| Tonnerre | Lance-roquettes | 1 | Roquette visible en vol, explosion de 7 m qui traverse mal les couverts et blesse aussi le tireur |

Les lunettes du Méridien et de la Vigie se regardent vraiment par le tube en visée : le verre n'est dessiné qu'à la hanche. Chaque arme a sa détonation et ses bruits de rechargement.

![Les nouvelles armes en main, visée et explosion de roquette](docs/qa/arsenal/armes.jpg)

**Ravitaillement** • en partie, les munitions de réserve sont comptées : trois chargeurs par arme au départ, affichés à côté du chargeur. La vie ne remonte seule que jusqu'à 60. Six caches fixes par carte (repères jaunes et verts sur le radar) reviennent 25 secondes après avoir été prises, et quatre adversaires éliminés sur cinq laissent quelque chose au sol pendant 30 secondes :
- **Caisse de munitions** : deux chargeurs pour l'arme en main, un pour les autres, une grenade à fragmentation.
- **Bandages** : +25 PV.
- **Trousse de soin** : +60 PV.

Il suffit de marcher dessus ; un objet inutile (vie pleine, réserves pleines) reste au sol. Exploration et stand gardent des munitions illimitées.

![Trousse de soin, caisse de munitions et bandages au sol](docs/qa/arsenal/ravitaillement.jpg)

**Musique** • un thème au salon, aux réglages et aux résultats (ré mineur, 70 bpm : nappes, cordes, piano clairsemé, toms graves), et une nappe de tension plus discrète pendant les parties (mi mineur, 100 bpm, ostinato étouffé et percussions). Les deux boucles se fondent l'une dans l'autre en deux secondes et s'effacent devant les détonations proches. Exploration, stand et inspection restent sans musique pour garder l'ambiance du lieu.

**Grenades** • croix haut pour une grenade à fragmentation, croix bas pour une grenade aveuglante (G et H sur PC). Deux de chaque par vie. Tant qu'on garde le bouton, la grenade à fragmentation est dégoupillée et le compte à rebours tourne : 3,5 secondes au total, au-delà elle explose dans la main. Elle rebondit sur les murs et roule au sol. La grenade aveuglante éblouit tout ce qui la voit dans un rayon de 15 m, surtout de face, avec un sifflement d'oreilles. Les bots ennemis lancent eux aussi une grenade par vie quand vous restez à couvert ; un repère rouge et l'alerte GRENADE indiquent celles qui tombent près de vous.

## Salon, Pouvoirs et mouvement • 0.4.0

Le jeu s'ouvre sur un **salon** : votre opérateur et son escouade sur le quai, au crépuscule. Haut / bas puis A : Jouer (écran des réglages habituel), Mode Pouvoirs, Mode Éléments, Équipement, Stand de tir, Inspection, Quitter. L'XP de session monte à chaque partie (100 par élimination, 10 par touche, 500 pour une victoire) et le niveau suit. Depuis l'écran des réglages, B revient au salon.

**Mode Pouvoirs** • six contre six, meilleur score au terme du temps choisi. En Express, la première équipe à 30 éliminations gagne, avec une limite de 120 s. LB et RB déclenchent les deux pouvoirs choisis dans Équipement. Un deuxième A en l'air donne un saut propulsé. Les ennemis esquivent parfois après une touche. Les pouvoirs marchent aussi en Exploration pour s'entraîner.

| Pouvoir | Effet | Recharge |
|---|---|---:|
| Ruée | 7 m en 0,2 s dans la direction du stick, aussi en plein saut | 4 s |
| Onde de choc | Au sol, impact immédiat. En l'air, piqué puis impact. 7 m, recul et jusqu'à 90 dégâts | 9 s |
| Temps mort | Le monde à 30 % pendant 4,5 s, vous gardez votre vitesse | 15 s |
| Thermique | Ennemis visibles à travers les murs et sur le radar pendant 6 s | 13 s |
| Bouclier | Dégâts reçus réduits de 70 % pendant 4 s | 12 s |

**Mouvement, dans tous les modes**

- Un appui bref sur B accroupit et on reste accroupi. Maintenir B allonge. Un nouvel appui relève. Sprinter ou sauter relève aussi.
- En sprint, B glisse. Sauter pendant la glissade garde la vitesse.
- Face à un obstacle, stick en avant et A : franchissement d'un muret (jusqu'à 1,2 m) ou escalade sur le dessus (jusqu'à 2,7 m, comme le toit des conteneurs).
- On tient debout sur les obstacles et on en tombe. L'élan se garde en l'air, la réception plie les genoux selon la hauteur. Sous la halle et dans les abris, la tête bute contre le toit.

Sur PC : E pour LB, T pour RB (ou les boutons latéraux de la souris).

![Pouvoirs, franchissement et escalade](docs/qa/salon/pouvoirs.jpg)

## Sons et maniement • 0.3.8

Les sons ont été refaits. Chaque événement dispose de deux à neuf prises, choisies sans répéter les trois dernières, avec une légère variation de hauteur et de niveau. Un pas combine un talon et une pointe, selon cinq sols : béton, ballast, boue, caillebotis et neige. Marcher accroupi réduit nettement le bruit. Les pas ennemis s'entendent jusqu'à 18 mètres et se situent à gauche ou à droite.

Les tirs superposent détonation, mécanique et écho propre à la carte. À distance, le claquement laisse place à une détonation sourde qui arrive en retard. S'y ajoutent balles qui frôlent, ricochets, impacts selon la matière, douilles, rechargements en plusieurs temps et fond sonore par carte.

**Maniement des armes**

- Le canon monte et dévie pendant une rafale. Tirer le stick vers le bas pour compenser. S'accroupir aide.
- Bouger, sauter ou vider le chargeur réduit la précision. Le réticule s'ouvre d'autant.
- Recharger avant d'être à vide garde une balle en chambre, soit 31 pour le Fracture 06. À vide, l'action de la culasse ajoute environ une demi-seconde. Le Ressac et le Bastion n'ont pas de balle en chambre.
- L'arme s'abaisse pendant le sprint. Tirer ou viser la relève avant le premier coup.
- Chaque arme a son temps de visée, son poids et sa portée efficace.

## Grand front • 0.3.7

Les tranchées et le quai doublent en largeur et en profondeur. Chaque enceinte couvre 22 528 m² avant déduction des obstacles. En exploration, chercher les fermes au sud et la seconde ligne au nord de Ligne de Cendre. Sur les flancs, cinq épaves de blindés servent de couvert. Sur le quai, longer les nouveaux marquages vers les docks nord et le terminal sud. Les véhicules restent immobiles.

Pour essayer directement le 6 contre 6 dans les tranchées depuis les réglages, faire **↑ → ↓ →**. Descendre sur Arme, choisir avec **← / →**, puis lancer avec **A**. Pour retrouver les onze autres armes en partie, utiliser **← / →** ou **Y**.

## Crête polaire • 96 × 132 m

Depuis les réglages, **↑ ←** sélectionne Crête polaire. **↓** revient à la ligne Mode. Depuis Mêlée, **← ← ← A** lance Domination et **← A** lance Exploration. Les laboratoires numérotés et leurs paraboles permettent de se repérer. Les deux galeries relient les passages de flanc. Les portes des bâtiments sont fermées. La carte est accessible dans tous les modes sauf le stand. L’inspection reste au quai.

En Domination, le joueur et cinq alliés bleus affrontent six bots rouges. Entrer dans le cercle de 3,5 m de rayon autour de A, B ou C avec une ligne de vue sur le centre. Tenir trois secondes pour prendre un point neutre, six secondes pour retourner un point adverse. La présence des deux camps suspend la capture et le décompte sur ce point. Chaque drapeau contrôlé et non contesté rapporte un point toutes les deux secondes. Les éliminations ne comptent pas dans le score d’équipe. Start affiche le plan avec les trois repères.

## Ligne de Cendre • 128 × 176 m

Depuis la ligne Mode, appuyer sur **↑** pour aller directement à **Carte**, puis sur **→** pour sélectionner **Ligne de Cendre**. Appuyer sur **↓** pour revenir à **Mode**. Depuis Mêlée, **trois fois →** donne 3 Duos, **quatre fois →** donne Mini Royale. Appuyer sur **A** pour jouer. Pour visiter les tranchées sans opposition, faire **←** depuis Mêlée puis **A**.

Suivre les planches dans la tranchée centrale pour rejoindre les abris. Les passages entre les talus rejoignent les deux flancs et leurs ruines. Les crêtes sont des obstacles. Le stand et l’inspection restent au quai.

En Mini Royale, le cercle orange sur le radar et le plan délimite la zone sûre. Des balises rouges indiquent sa limite sur le terrain. En dehors du cercle, un signe + doré indique la direction du centre. Le rayon initial de 116 m (87 m sur Crête polaire, 174 m au Vieux Port) commence à diminuer après dix secondes et atteint 1,5 m quinze secondes avant la fin. Hors zone, perte de 12 PV par seconde puis 25 dans les quinze dernières secondes. Les croix vertes signalent cinq caisses à usage unique. Passer au contact avec 100 PV ou moins pour gagner 40 PV. Les bots ont le même droit de ramassage.

## Quai 07 XL • 128 × 176 m

Pour visiter la carte au calme, depuis Mêlée, appuyer une fois sur **←** sur la ligne Mode puis sur **A**. Au départ, la halle est en face, les cuves à gauche, les trains à droite et le poste électrique derrière. **Start** affiche le plan avec votre position et la direction du regard en jaune. Le nord reste en haut. Start reprend le jeu. Les huit modes de combat utilisent cette même extension.

**Mise à jour USB** • Remplacer ensemble le dossier assets et default.xex. Les anciens fichiers field.bin sont incompatibles. Garder la sauvegarde de la version précédente hors du chemin scanné par Aurora.

## Choisir une partie

Utiliser la croix directionnelle de la manette ou les flèches du clavier. **Haut / bas** sélectionne une ligne. **Gauche / droite** change la valeur. Appuyer sur **A** ou Entrée pour lancer la partie depuis la ligne de son choix. Les six lignes correspondent au mode, à l’arme de départ, à la difficulté, à la langue, à la durée et à la carte. Au stand et en exploration, la sélection saute la difficulté et la durée. Le choix de l’arme ne change rien en Éléments.

| Mode hors ligne | Règles du réglage Express |
|---|---|
| Mêlée | Affronter onze bots. Premier à 15 éliminations ou meilleur total après 90 secondes. |
| Équipes 6 vs 6 | Joueur et cinq alliés bleus contre six bots rouges. Tir allié désactivé. Première équipe à 30 éliminations ou meilleur total après 120 secondes. |
| Élimination | Douze participants, une vie par personne. La partie se termine pour vous dès la mort ou quand vous restez seul en vie. Égalité entre survivants au bout de 90 secondes. |
| 3 Duos | Trois équipes de deux. Le joueur et son allié en bleu affrontent les rouges et les dorés. Sans tir allié. Vingt éliminations par équipe ou meilleur score à 120 s. |
| Mini Royale | Douze participants, une vie, cinq caisses, zone qui rétrécit. Dernier en vie, égalité entre survivants au bout de 105 s. |
| Domination | Six contre six, trois objectifs. Premier à 60 points ou meilleur score après 120 secondes. |
| Pouvoirs | Six contre six, 30 éliminations ou 120 secondes, pouvoirs sur LB et RB. |
| Éléments | Six contre six, 30 éliminations ou 120 secondes, feu, boule de feu, foudre et glace. |
| Exploration | Promenade sans adversaire ni chronomètre. |
| Stand de tir | Sept cibles, 60 secondes pour améliorer son score. |

Dans le menu de pause, sélectionner Reprendre ou Menu principal avec les flèches et confirmer avec A. Au classement, A rejoue et B revient aux réglages. Le bouton Back quitte le titre.

## Reprendre le développement

Une IA (ChatGPT, Codex, Claude) peut reprendre le jeu avec le [guide de reprise](docs/GUIDE-IA.md). Lire aussi le [guide des contributeurs et agents](AGENTS.md) et les [chantiers proposés](docs/REPRISE.md). Les [spécifications](SPEC.md), [décisions techniques](DECISIONS.md) et [contrôles J3](QA-J3.md) documentent la version 0.5.4.0. Le cahier des charges de cette version est dans [docs/CAHIER-0.4.md](docs/CAHIER-0.4.md).

**État de la cible Xbox** — Le lancement sous Aurora, le son et la fluidité restent à vérifier sur une Xbox physique. Le mode de test Xenia utilise une voie vidéo distincte, décrite dans [REPRISE.md](docs/REPRISE.md).

## Installer le ZIP

1. Télécharger le paquet Xbox de la version 0.4.8, fourni ici sous le nom BlackMeridian-0.4.8-Aurora.zip ou sous le nom BlackMeridian-J3-Temoin dans les artefacts du [workflow GitHub](https://github.com/julienots/BlackMeridian/actions/workflows/build.yml?query=branch%3Afeature%2Fblack-meridian-047). Extraire le ZIP du jeu sur PC. Garder ensemble `BlackMeridian/default.xex`, `BlackMeridian/assets/`, les notices et le manifeste.
2. Copier tout le dossier sur un support lisible par Aurora, par exemple `Usb0:\Games\BlackMeridian\` ou `Hdd1:\Games\BlackMeridian\`. En FTP sur le réseau local, quitter le titre avant de transférer en binaire dans `/Hdd1/Games/BlackMeridian/`. Ne pas écraser un dossier existant sans sauvegarde.
3. Dans les réglages de contenu d'Aurora, ajouter le chemin `Hdd1:\Games\` ou `Usb0:\Games\` en utilisant le nom réel du volume. Choisir une profondeur d'au moins 2, puis rescanner. On peut aussi lancer directement `default.xex` depuis le gestionnaire de fichiers d'Aurora.
4. Régler la Xbox sur **720p** si disponible et utiliser la manette du port 1. Le titre fonctionne hors ligne. Attendre « Chargement du Quai 07… » puis le salon. A ouvre les réglages et A confirme la partie.

Sur une clé FAT32 déjà reconnue par Aurora, conserver l’arborescence suivante, avec les autres fichiers du ZIP. Il est inutile de reformater une clé déjà lisible.

```text
Usb0:\Games\BlackMeridian\default.xex
Usb0:\Games\BlackMeridian\assets\field.bin
Usb0:\Games\BlackMeridian\assets\theme.bin
```

## Inspecter la scène témoin

Depuis le titre, cliquer sur le stick droit (RS) ou taper V sur PC. Marcher librement dans le périmètre balisé de 20 × 20 mètres. RS ou V masque et réaffiche le Fracture 06. Le soldat est immobile pour faciliter l’inspection. Start puis B revient au menu.

## Jouer à la mêlée

Au premier démarrage, A puis A lance la mêlée générale. Vous affrontez onze bots qui se combattent également entre eux. La durée par défaut est de dix minutes. En Express, la partie dure 90 secondes au maximum et le premier à 15 éliminations gagne. À la limite de temps, le meilleur total gagne, les ex æquo en tête partagent la première place. Les points supplémentaires pour les impacts ne changent pas le classement. Les adversaires proches apparaissent brièvement sur le radar lorsqu'ils tirent. Le marqueur rouge indique la direction du tir reçu. La vie remonte après un répit. La réapparition est automatique.

X au menu reste un raccourci vers le stand ou la mêlée. Au stand, les silhouettes rapportent 100 points au corps et 200 à la tête. Le meilleur score du stand est conservé pendant la session. Douze armes sont disponibles hors mode Éléments. En match, les réserves sont limitées et des caches permettent le ravitaillement. Le jeu ne contient pas encore la campagne ni le réseau.

| Arme | Catégorie | Cartouches | Cadence théorique |
|---|---|---:|---:|
| Fracture 06 | Fusil d’assaut | 30 | 600 coups/min |
| Silex 9 | Pistolet-mitrailleur | 40 | 900 coups/min |
| Isobar 12 | Fusil à lunette | 12 | 189 coups/min |
| Ressac 8 | Fusil à pompe, 9 plombs | 8 | 81 coups/min |
| Bastion 75 | Mitrailleuse à bande | 75 | 514 coups/min |
| Delta 3 | Fusil à rafales de trois | 27 | 720 coups/min dans la rafale |

Avec le Ressac, X recharge cartouche par cartouche. RT interrompt le rechargement dès qu’une cartouche est disponible. Avec le Delta, une pression brève déclenche trois coups si le chargeur le permet. Le changement d’arme conserve les munitions restantes et annule une rafale en cours.

| Manette | PC | Action |
|---|---|---|
| A | Entrée ou Espace | Démarrer, reprendre, rejouer ou sauter en partie |
| Sticks gauche et droit | WASD et souris | Se déplacer et regarder |
| LT, RT | Boutons droit, gauche de la souris | Viser, tirer |
| X | R | Recharger en jeu ou changer de mode au menu |
| Croix gauche / droite | Flèches gauche / droite | Arme précédente / suivante en jeu |
| Croix haut / bas | G / H | Grenade à fragmentation (maintenir pour la cuire) / grenade aveuglante |
| Y | F | Arme suivante en jeu |
| LB, RB | E, T (ou Page précédente, Page suivante) | Pouvoirs en mode Pouvoirs, difficulté des bots au menu |
| Clic gauche maintenu en avançant | Maj gauche | Sprinter |
| Clic stick gauche en lunette | Maj en visée | Retenir sa respiration (4 s) |
| B | Ctrl gauche | Appui : accroupi (reste). Maintien : allongé. En sprint : glissade. Au menu : retour au salon |
| A face à un obstacle | Espace en avançant | Franchir ou escalader |
| Start | P | Pause et reprise |
| Y | F | Langue au titre |
| Back | Échap | Quitter |

Voir les dix contrôles matériels dans QA-J3.md. Seul le propriétaire peut valider la Xbox.

## Version PC Linux x86-64

Extraire BlackMeridian-J3-Temoin-PC-Linux.zip. Sur un bureau Linux avec SDL2, OpenGL et un pilote graphique, entrer dans BlackMeridian puis lancer `sh jouer.sh`. Si le support ne permet pas l'exécution, recopier le dossier sur le disque Linux et utiliser `chmod +x meridian`. Le jeu utilise une fenêtre de 1280 × 720. Pour reproduire les captures sur Mesa dans un dossier accessible en écriture, lancer `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 sh jouer.sh --match`. Cette option écrit six fichiers match-*.bmp et trois fichiers battle-menu-*.bmp. Utiliser --replay pour le stand, --review pour la scène témoin, --modes pour les menus ou --tour pour six points de vue du quai et le plan. --front produit treize images des tranchées et des modes. --polar produit onze captures de la station et de Domination. --arsenal produit six vues en exploration et trois aperçus d’armurerie. --lobby produit quatorze vues du salon, de l'équipement, des pouvoirs et du mouvement. --weapons produit vingt-cinq vues des armes, grenades et du ravitaillement, --building six vues de la capitainerie, --town sept vues du Vieux Port.

## Recompiler depuis les sources

Sur Linux, utiliser les paquets de la section Dependencies de .github/workflows/build.yml. Depuis la racine d'un dépôt Git, lancer successivement `scripts/build.sh pc`, `python3 scripts/package_pc.py`, `scripts/build.sh toolchain` puis `scripts/build.sh xbox`. L'archive des sources contient aussi les scripts d'assets. En cas d'extraction sans historique Git, utiliser le bundle joint par la livraison ou initialiser un dépôt et créer un commit local pour le manifeste. La première compilation télécharge xsdk et les sources de la chaîne. Avec dosfstools et mtools, `scripts/check_usb.sh` copie et relit le contenu dans une image FAT32 temporaire. Le paquet Xbox contient le XEX2 produit par le convertisseur xsdk, les assets big-endian et les licences. Ne jamais mélanger les fichiers PC et Xbox.

## Dépannage

Si le jeu est absent de la bibliothèque, contrôler profondeur, volume et absence de double dossier. L'identifiant local est 424D3030. En cas de retour immédiat, lire `default.log` près du XEX sur un support inscriptible. Une erreur de palette indique un fichier manquant, modifié ou issu de la version PC. Recopier l'archive entière. En cas de blocage, conserver la dernière ligne et le code d'erreur avant de relancer. Une sortie normale par Back devrait se terminer par `exit: status 0`. La mention « first frame queued » indique une soumission à l'affichage, elle ne suffit pas à valider l'image.

Le jeu demande la sortie 720p. Si le système conserve un autre mode, le jeu adapte l’image au format de l’écran pour les tailles prises en charge, dont 640 × 480. Si le journal mentionne `unsupported output`, sélectionner 720p dans les paramètres de la console. L’indication `startup flips` compte les présentations signalées par le pilote, sans garantir l’image sur le téléviseur.

Vérifier la présence de assets/field.bin et assets/theme.bin. Une erreur xsdk_present_open indique que la présentation vidéo n'a pas démarré. Xenia peut échouer pendant l'initialisation de la LUT. En cas de retour au tableau de bord, relever le modèle, le mode vidéo et les dernières lignes du journal. Un rendu hors écran ne confirme pas le fonctionnement de la sortie vidéo.

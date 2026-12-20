# Contribuer à BLACK MERIDIAN

IA ou nouveau contributeur : commencer par le [guide de reprise](docs/GUIDE-IA.md), qui contient la carte du code, les règles, un prompt prêt à l'emploi et la feuille de route des grandes cartes.

La base de travail est le jalon J3, version 0.4.8.0. Le salon, les modes Pouvoirs et Éléments, la mêlée sur les quatre cartes, Domination, les trois duos, Mini Royale, le 6 contre 6, l’élimination, le stand, l’exploration et l'inspection de 20 × 20 m partagent le même moteur. Le propriétaire souhaite d'abord rendre le témoin plus propre. La décision de passer à J4 lui appartient.

Lire [SPEC.md](SPEC.md), [DECISIONS.md](DECISIONS.md) et [QA-J3.md](QA-J3.md) avant de choisir une tâche. Les limites connues et les chantiers indépendants figurent dans [docs/REPRISE.md](docs/REPRISE.md).

## Travailler à plusieurs

- Partir de la dernière version de main, utiliser une branche par sujet et préciser dans la PR les fichiers partagés touchés. Relire les modifications des autres contributeurs avant de résoudre un conflit.
- Distinguer une modification du modèle de données et une retouche de rendu. Coordonner les changements qui touchent à la fois le générateur et les lecteurs PC et Xbox.
- Expliquer les nouveaux choix dans DECISIONS.md et joindre les preuves correspondant au périmètre de la modification. Les captures doivent venir du moteur. Ne jamais présenter le framerate d'une vidéo encodée comme une mesure de la console.
- Garder le SDK, les outils installés, les exécutables et les ZIP dans les répertoires ignorés. Conserver les sources d'assets dans assets/ et leur provenance dans CREDITS.md. Uniquement des créations originales ou des ressources CC0. Aucun SDK Microsoft ni composant propriétaire ou divulgué.

## Développement

Le code commun est en C++17. PC utilise SDL2 et OpenGL. Xbox 360 utilise xsdk et les shaders Xenos. Consulter les headers et exemples de la révision épinglée dans versions.env avant d'utiliser une API. Le script scripts/sdk.sh récupère cette révision. Conserver le format big-endian Xbox, les allocations hors combat et les budgets de SPEC.md.

Sur Linux, installer les dépendances indiquées dans .github/workflows/build.yml. Exécuter depuis la racine du dépôt Git les commandes utiles à la modification.

```sh
sha256sum -c assets/SHA256SUMS
scripts/build.sh pc
python3 scripts/package_pc.py
scripts/build.sh toolchain
scripts/build.sh xbox
```

La commande PC exécute CTest. Pour rejouer une vue seule après compilation, entrer dans build/pc et lancer la commande suivante avec --duration, --match, --replay, --modes, --front, --polar, --arsenal, --patrol ou --review.

```sh
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 ./meridian --review
```

Les sons se trouvent dans assets/sound/bank, avec plusieurs prises par événement (`heel0_3.wav` est la quatrième prise du talon sur béton). Pour en remplacer une par un véritable enregistrement CC0, déposer un WAV mono 16 bits à 48 ou 24 kHz sous le même nom et noter la source dans CREDITS.md. `python3 scripts/audio/foley.py` régénère toute la banque et écrase ces fichiers.

En cas de modification des géométries, relire scripts/blender/bake_review.py puis régénérer assets/review.ao avec Blender avant de compiler. Actualiser les empreintes des seuls fichiers modifiés.

```sh
blender -b -t 2 -noaudio --factory-startup --python-exit-code 1 --python scripts/blender/bake_review.py
```

## Validation

Fournir la commande et la fin du journal pour chaque compilation ou test annoncé. Distinguer compilation PC, exécution PC, compilation XEX2, test Xenia et validation matérielle. Un fichier ELF renommé ne satisfait pas le contrôle XEX2. Seul le propriétaire valide Aurora sur console. En cas d'échec, noter l'erreur exacte et le dernier état observable. La sonde hors écran de Xenia conserve un code de sortie en erreur.

Pour les jalons visuels, joindre trois vues larges et trois rapprochées, décrire les défauts et les corrections, puis fournir au plus dix vérifications console. Conserver les limites restantes dans le compte rendu.

# Crédits et provenance • J3

Le titre, la composition de l'écran, la palette et les textes de diagnostic sont des créations pour BLACK MERIDIAN. Aucun modèle, logo, enregistrement ou décor d'un jeu existant. Les captures PC proviennent du rendu du jeu avec Mesa. La sonde Xenia est identifiée séparément.

| Élément | Origine et droits |
|---|---|
| Code console et affichage | [xsdk](https://github.com/xenosworks/xsdk/tree/9e6de98f6b5d737bce0fecd2864edae94bdd2637), Mena, MIT. Notices BSD de libxenon et Xenia jointes dans licenses/THIRD_PARTY_NOTICES.md du ZIP. |
| Glyphes intégrés du SDK | [X11 misc-fixed 10×20](https://github.com/xenosworks/xsdk/blob/9e6de98f6b5d737bce0fecd2864edae94bdd2637/assets/fonts/10x20.bdf), jeu ISO 10646 de Markus Kuhn, domaine public selon son champ COPYRIGHT. Composant technique du SDK utilisé sur les deux plateformes. |
| Bibliothèques d'exécution | GCC 15.3.0, exception d'exécution GCC, et newlib 4.6.0.20260123. Textes issus des archives vérifiées par le script xsdk dans licenses/. |
| PC uniquement | SDL2, licence zlib, bibliothèque dynamique système. |
| Référence de conception | [Revive360 devkit](https://github.com/revive360/devkit/tree/6e2cda595a3bb465fcd4a833ce3093ed178aab68), MIT. Aucun binaire de ce modèle distribué. |

Aucun scan ou son externe n'a été importé en J0. Pour les étapes artistiques, consigner individuellement URL de la fiche, auteur, licence, empreinte, date et transformations avant intégration.

## Décor J1

Géométrie originale générée par scripts/art. Photos et scans [Poly Haven, CC0](https://polyhaven.com/license), versions JPEG, normales OpenGL précalculées dans la couleur, mipmaps et conversion ARGB au build.

- Rob Tuytel — [asphalte](https://polyhaven.com/a/asphalt_02), [béton](https://polyhaven.com/a/concrete_layers_02), [tôle](https://polyhaven.com/a/metal_plate_02), [métal bleu](https://polyhaven.com/a/blue_metal_plate), [gravier](https://polyhaven.com/a/gravel_ground_01).
- Charlotte Baglioni, Dario Barresi et Rico Cilliers — [rideau métallique](https://polyhaven.com/a/painted_metal_shutter).
- Sergej Majboroda — [panorama industriel](https://polyhaven.com/a/industrial_sunset), version tonemapped réduite à 2048 × 1024.

## Stand J2

Modèles du fusil Fracture 06, viseur, gant, cibles et chiffres du HUD créés pour ce projet dans scripts/art/armory.py. Sources audio OpenGameArt sous CC0, extraits convertis en PCM mono 16 bits à 48 kHz, fondus de sortie et préparation dans l'ordre des octets de chaque machine.

- kurt — [Gunshots](https://opengameart.org/content/gunshots), extrait 0,229–0,879 s de 22 Magnum.wav pour report.wav.
- SpringySpringo — [Gun Reload Sounds](https://opengameart.org/content/gun-reload-sounds), assaultriflereload1_0.wav pour magazine.wav.
- Fantozzi — [Fantozzi's Footsteps](https://opengameart.org/content/fantozzis-footsteps-grasssand-stone), StoneL1 et StoneR1 pour left.wav et right.wav.
- Eldritch Grim — [Impacts/GunSFX](https://opengameart.org/content/impactsgunsfx), début de Impact Gun 3.wav pour impact.wav.

Les empreintes des fichiers utilisés au build figurent dans assets/SHA256SUMS dans les sources.

## Mêlée J3

Sentinelle, Silex 9, Isobar 12, texture de camouflage, carte de navigation et HUD du match sont des créations du projet. Les modèles des armes partagent des composants du Fracture 06. Les effets audio distants proviennent des mêmes prises CC0 que le stand. Aucune animation externe.

Scène témoin • Occlusion et ombre issues de la géométrie originale. Précalcul hors ligne via Blender 4.3.2, scripts/blender/bake_review.py, sans modèle externe.

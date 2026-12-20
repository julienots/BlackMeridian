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

## 0.3.3 • Quai étendu

- Prises CC0 de kurt, [Gunshots](https://opengameart.org/content/gunshots). Silex 9 utilise 22 Pistol.wav de 0,137 à 0,536 s. Isobar 12 utilise Black Powder.wav de 0,133 à 0,783 s. Fracture 06 utilise report.wav préparé en J2. Les trois tirs combinent une prise principale, une seconde couche plus grave et des réflexions retardées. Les noms des sources ne désignent pas les armes fictives du jeu.
- SpringySpringo, [Gun Reload Sounds](https://opengameart.org/content/gun-reload-sounds), CC0. Mécanique extraite de shotguncock_0.wav de 0,042 à 0,204 s. Sélecteur issu de magazine.wav de 1,014 à 1,144 s. Conversion PCM mono 48 kHz et fondus avant intégration.
- Tissage, métal rayé, lunettes et équipements générés dans scripts/art. L’anodisation utilise la photo de métal et les reflets réemploient le panorama CC0 déjà crédités en J1.

## 0.3.4 • Quai 07 XL

Géométrie originale des cuves, rails, wagons, portiques, transformateurs et de la halle générée par scripts/art/yard.py. Réutilisation des matériaux et du panorama crédités ci-dessus. Plan de pause généré à partir des obstacles du niveau.

## 0.3.5 • Ligne de Cendre

Géométrie des tranchées, abris, bois calcinés, obstacles, fortifications, caisses et ruines créée pour BLACK MERIDIAN dans scripts/art/front.py. Ciel de fumée et grain du bois procéduraux originaux. Les autres surfaces reprennent les textures CC0 déjà créditées. Aucun nouvel enregistrement audio.

## 0.3.6 • Crête polaire

- [Lago Disola](https://polyhaven.com/a/lago_disola), Andreas Mischok, Poly Haven, CC0. Panorama JPG réduit à 4 096 × 2 048 pour les sources puis 2 048 × 1 024 en jeu. Utilisé aussi pour les reflets des lunettes.
- [Snow 03](https://polyhaven.com/a/snow_03), Rob Tuytel, Poly Haven, CC0. Couleur et normales OpenGL en 1 024 × 1 024, ombrage précalculé.
- Station de recherche, paraboles, mâts, galeries, balises et neige en mouvement créés pour le jeu dans scripts/art/polar.py. Autres matériaux et sons repris du projet.

## Grand front • 0.3.7

Créations originales du projet dans scripts/art/armory.py, front.py et yard.py pour les trois armes supplémentaires, leurs pièces mobiles, les douilles, les fermes, les épaves et les extensions portuaires. Les surfaces réemploient les matériaux déjà crédités. Les trois nouveaux tirs sont des variations par superposition et rééchantillonnage des enregistrements existants à 48 kHz, préparées dans scripts/art/compile.py. Aucun nouvel enregistrement ni modèle tiers.

## 0.3.8 • Sons et maniement

Banque assets/sound/bank produite par scripts/audio/foley.py, création du projet. Elle découpe et superpose les prises CC0 déjà créditées (report.wav, magazine.wav, selector.wav, left.wav et right.wav) avec une synthèse originale : modes amortis pour le métal et le bois, grains pour le gravier et la neige, onde de souffle et réponses impulsionnelles calculées pour les détonations et leurs échos, vent et bruits lointains. Aucun nouvel enregistrement externe. Les fichiers impact.wav, rifle.wav, smg.wav et precision.wav restent dans les sources mais ne sont plus utilisés en jeu.

## 0.4.0 • Salon et Pouvoirs

Les sons dash, slam, warp, thermal, shield, thrust et ready de assets/sound/bank sont des synthèses originales du projet produites par scripts/audio/powers.py (bruit filtré, oscillateurs, réverbération calculée). Aucun enregistrement ni modèle tiers.

## 0.4.1 • Arsenal

Les six armes ajoutées, leurs pièces mobiles, les grenades, la roquette, la boule de feu et la fumée sont des créations originales du projet (scripts/art/arsenal.py). Les sons shot6 à shot11 et boom sont produits par scripts/audio/arsenal.py en superposant et rééchantillonnant les détonations du projet avec une synthèse originale. Aucune ressource tierce nouvelle.

Musique : music0 (thème du salon) et music1 (nappe de combat) sont des compositions originales du projet, entièrement synthétisées par scripts/audio/music.py (accords, mélodie et rythmes écrits dans le script). Aucun échantillon externe.

## 0.4.3 • Vieux Port

La ville, ses bâtiments, véhicules, arbres et mobilier sont générés par scripts/art/town.py, créations originales qui réutilisent les textures déjà listées.

Pluie et souffle (rain, breath) : synthèses originales de scripts/audio/weather.py.

Mode Éléments : éclat de glace et langues de feu (arsenal.py), sons flame, fireball, zap, ice et cast (scripts/audio/elements.py), créations originales.

## 0.4.8 • Décors

Créations originales du projet dans `scripts/art/surfaces.py` pour les lettres matricielles, les plaques, les fenêtres, les rideaux et les variations d’usure. Les intempéries s’appliquent aux scans CC0 déjà référencés ici. Géométrie supplémentaire dans `yard.py`, `front.py`, `polar.py` et `town.py`. Aucune police ni image supplémentaire téléchargée.

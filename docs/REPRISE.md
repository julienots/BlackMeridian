# Reprise de la version 0.3.2.0

Le commit `be735cd` est la référence visuelle de départ. Le menu propose la mêlée contre six bots avec trois armes et le stand de tir. Appuyer sur RS ou V au titre pour entrer dans le témoin. Une seconde pression masque l'arme. Start puis B revient au menu.

| Match sur PC | Inspection sur PC |
|---|---|
| ![Mêlée au Quai 07](qa/j3/match-04.png) | ![Équipement et arme de la Sentinelle](qa/j3/temoin-05.png) |

Ces images proviennent de la lecture du framebuffer PC par `--match` et `--review`. Le rendu du textile, de la visée, des gants et des contacts au sol reste à affiner. Voir les [observations de QA](../QA-J3.md).

## Sujets qui peuvent avancer en parallèle

| Sujet | Point de départ | Résultat à vérifier |
|---|---|---|
| Affichage Xbox | src/xbox.cpp, src/xenos.cpp, documentation xsdk | Sur console, relever le mode de sortie, les flips et la fluidité avec et sans le Guide. Conserver le journal. |
| Soldat et équipement | scripts/art/operator_mesh.py, scripts/art/review.py, scripts/blender/ | Améliorer plis, raccords, silhouette et prise en main. Comparer les six vues du témoin et mesurer les triangles soumis. |
| Arme à la première personne | scripts/art/armory.py, src/play.cpp | Corriger les contacts visuels et le mouvement du rechargement. Comparer les visées des six armes. |
| Mouvement et IA | src/match.cpp, scripts/art/navigation.py, tests/combat.cpp | Rejouer les scénarios de couverture et les 100 parties, vérifier les durées d'immobilité et la répétabilité à graine fixe. |
| Audio | src/sound.cpp, scripts/audio/foley.py, tests/range.cpp | Écouter sur console, régler le tableau level de src/sound.cpp, remplacer des prises de synthèse par des enregistrements CC0. |
| QA et compilation | tests/, scripts/build.sh, .github/workflows/build.yml | Conserver les journaux PC et Xbox. Traiter séparément l'endurance en temps réel et le temps simulé. |

Coordonner les retouches de l'arme et du soldat pour régénérer ensemble leur fichier d'occlusion. Les formats communs se trouvent dans scripts/art/compile.py, src/field.hpp et src/field.cpp. La configuration des armes se trouve dans assets/weapons.json.

## Vérifier le XEX sous Xenia Canary

Copier le dossier du jeu sur PC et placer dans cette copie uniquement un fichier vide nommé `xenia.txt` à côté de `default.xex`. Si le SDK échoue à initialiser la sortie matérielle avec STATUS_IO_TIMEOUT ou STATUS_NOT_SUPPORTED, ce fichier active la présentation de test via VdSwap. Pour exercer le redimensionnement vers 640 × 480, écrire `480` en première ligne du fichier. Garder ce fichier hors du paquet Aurora. La console utilise xsdk_present, y compris les interruptions et la gestion du Guide.

Exemple de commande depuis le dossier de cette copie sous Linux, avec un écran X11 et le binaire Canary installé. Le paramètre apu désactive le son pour ce test. Utiliser H pour A, E pour RT, X pour Start et Z pour Back. Entrer en mêlée, tirer, mettre en pause, reprendre puis sortir.

```sh
touch xenia.txt
xenia_canary --storage_root="$PWD/test" --gpu=vulkan --apu=nop --discord=false --headless=true --async_shader_compilation=false --readback_resolve=full --hid=keyboard --keyboard_mode=1 --keybind_a=H --fullscreen=true "$PWD/default.xex"
tail -n 12 test/cache/default.log
```

Le message `FAIL: xsdk_present_open 0xC00000B5` reste visible. La ligne `Xenia test: VdSwap only, no hardware scanout` identifie le chemin de test. L’écran 1 désigne la partie et 2 la pause. La fermeture du titre peut laisser la fenêtre de Xenia ouverte. Vérifier le code de sortie du titre dans le journal. Aucun résultat de ce chemin ne valide les interruptions vidéo physiques.

## Historique du blocage vidéo

Pour la version 0.3.1.0, l'essai Xenia Canary sous Vulkan logiciel a utilisé les options suivantes sur un hôte Linux avec écran virtuel.

```text
bash run.sh --storage_root="$dir/xenia" --log_file="$dir/xenia/xenia.log" --gpu=vulkan --apu=nop --discord=false --headless=true --async_shader_compilation=false --readback_resolve=full --hid=keyboard --keyboard_mode=1 "$dir/Usb0/Games/BlackMeridian/default.xex"
display: the LUT autofill didn't finish: 0xC00000B5
FAIL: xsdk_present_open 0xC00000B5
XamInputGetState port 1: 0x00000000
cache:/meridian-probe.ppm
Offscreen RGB-1280x720 7EADCE60
exit: status 1
```

Ici, run.sh est le lanceur local de Xenia. Les options après son nom sont à passer au binaire Canary de l'hôte. Le scanner xsdk signale aussi trois instructions ignorées par Xenia dans plan_values et _dtoa_r. L'image de diagnostic ne confirme ni la présentation vidéo ni les performances du jeu. Aurora et la Xbox physique attendent la validation du propriétaire.

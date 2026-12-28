# Reproduire les essais

Depuis la racine, avec CMake 3.24 ou supérieur et un compilateur C++20, le moteur seul se construit sans sous-modules.

```sh
cmake -S . -B build-engine -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-engine
ctest --test-dir build-engine --output-on-failure
build-engine/convect-bench
```

Pour les formats audio sur macOS Apple Silicon, utiliser un terminal arm64.

```sh
git submodule update --init --recursive
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCONVECT_BUILD_PLUGIN=ON
cmake --build build
ctest --test-dir build --output-on-failure
base="$PWD/build/Convect_artefacts/Release"
clap-validator validate "$base/CLAP/Convect.clap"
/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 5 --validate-in-process --timeout-ms 120000 "$base/VST3/Convect.vst3"
```

## Résultats locaux arm64

- Neuf tests CTest réussis en Release. EngineTest couvre 44,1 à 192 kHz sur les cinq fréquences prévues, blocs variables de 1 à 2 048, bypass, direct, entrées non finies, commutations et indépendance du ducking. StabilityTest applique une impulsion puis 30 s de silence à 48 kHz, Drive nul, Tone maximal, retour ±100 % pour chaque moteur. Dernières 10 ms sous −90 dBFS une seconde après mise à zéro du retour.
- Comparaison ponctuelle avec Confine sur 96 000 échantillons, écart maximal nul entre les gains. Le comparateur temporaire dépendait du projet voisin et reste hors du dépôt.
- Premier relevé de convect-bench sur 10 s par preset, stéréo 48 kHz par blocs de 128, temps écoulé entre 0,45 et 0,70 % de la durée audio. Hors hôte et interface. Le pire bloc de transition, les allocations et la mémoire restent à mesurer.
- VST3 réussi sous pluginval niveau 5. CLAP a nécessité un arrondi stable des libellés numériques. Le pont peut annoncer une restauration réussie même quand le processeur ignore les données aléatoires. Vérifier ce point à la prochaine évolution du pont.
- AU compilé et signé localement. Validation auval réussie sans avertissement. Voir les mesures REAPER ci-dessous.

Résultat CLAP final sur 44 cas — 32 réussites, 11 ignorés, un avertissement pour state-invalid-random, aucun échec. Les trois signatures locales passent codesign --verify.

## Phase 3 — Banc d’écoute

Utiliser Python 3, NumPy, SciPy et FFmpeg avec loudnorm. Versions locales de NumPy et SciPy respectivement 2.0.1 et 1.13.1. Après la compilation du moteur seul, exécuter depuis la racine les commandes suivantes.

```sh
python3 tools/compare.py
for mix in 15 50 100; do
  python3 tools/compare.py --mix "$mix" --out "build/listening/mix-$mix"
done
for factor in 2 4; do
  python3 tools/compare.py --factor "$factor" --out "build/listening/os-$factor"
done
python3 tools/compare.py --quality --seed 418 --out build/listening/quality
python3 -B tools/probe.py
```

Ouvrir build/listening/listen.html hors ligne dans un navigateur. Les WAV sont intégrés dans chaque lecteur et également fournis séparément. Choisir A, B ou C lance la lecture. Les trois sources du groupe partagent la même horloge. Les changements de lettre utilisent un fondu de 25 ms. La bascule mono fait la moyenne des canaux sans autre compensation. Pour une écoute indépendante, changer la graine avec --seed. Dans un même groupe, noter d’abord l’attaque, la densité et la fin de note avant de consulter key.csv. Les lettres sont mélangées par preset et restent cohérentes entre les Mix utilisant la même graine. Le groupe quality compare les facteurs avec Drive sur la somme.

Les trois signaux synthétiques originaux sont une nappe pour Thermal Bloom, des percussions à 120 BPM pour Jet Furnace et une note mono fixe à 110 Hz pour Molten Glass. Les sources durent six secondes suivies de deux secondes de silence. Les sorties sont stéréo PCM 16 bits à 48 kHz. FFmpeg ne sert qu’à mesurer. Le gain est constant après traitement et vise −20 LUFS intégrés, abaissé pour tout le trio si nécessaire pour laisser 2 dB de marge en crête vraie. Les fichiers quantifiés sont relus et contrôlés. L’écart maximal mesuré dans un trio est de 0,02 LU sur les presets natifs, 0,11 LU tous groupes confondus sur 63 rendus. Crête vraie maximale −2,00 dBTP. Les WAV et les lecteurs générés restent dans build, hors Git.

Le script probe.py écrit alias.csv, ring.csv et tuning.csv. Voir [l’analyse et les limites](adr/0002-saturation.md). Les mesures temporelles excluent les conversions et les entrées-sorties.

Les 11 tests Release passent. RoutingTest couvre notamment l’indépendance du direct et la conservation des états en saturation de sortie. StabilityTest couvre 24 configurations sur 30 secondes, aux deux polarités, avec Drive nul puis 20 dB pour les trois placements. Le lecteur a été testé automatiquement dans Chrome sans sortie sonore, avec neuf décodages, sélection des pistes, pause, reprise, mono et désactivation de boucle. VST3 validé à nouveau au niveau 5, CLAP inchangé avec un avertissement et aucun échec. Aucun verdict d’écoute à ce stade.

## Phase 3 — Temps réel

Le moteur et les outils utilisent les mêmes commandes de compilation que ci-dessus. Pour reproduire les mesures, arrêter les autres traitements lourds avant les trois passages.

```sh
mkdir -p build/realtime
for pass in 1 2 3; do
  build-engine/convect-bench > "build/realtime/bench-$pass.csv"
done
python3 tools/bench_summary.py build/realtime/bench-{1,2,3}.csv > build/realtime/summary.csv
python3 -B tools/probe.py --realtime
python3 -B tools/compare.py --quality --realtime --seed 418
```

Le lecteur autonome build/realtime/listening/listen.html compare les trois facteurs avec un gain externe constant par extrait. Les rendus antérieurs sous build/listening restent séparés. Le banc utilise CLOCK_THREAD_CPUTIME_ID sur macOS avec repli sur l’horloge CPU du processus si indisponible. Voir [mesures et protocole](adr/0003-surechantillonnage.md).

Pour les formats, configurer avec -DCONVECT_BUILD_PLUGIN=ON et -DCONVECT_OVERSAMPLING=2 (ou 1 ou 4). Sous macOS, les tests HostLatency chargent les bundles directement sans installation. La création locale de l’Audio Unit nécessite l’accès aux services audio système.

- 14 tests moteur et 3 tests de format réussis sur le build 2×. Contrôles de latence des trois formats réussis à 1×, 2× et 4×, à 48 kHz. Les impulsions vérifient séparément le direct, le bypass et la sortie retardée du flanger aux cinq fréquences. Le ducking et le bypass automatisé sont comparés au 1× décalé.
- RealtimeTest compare des blocs de 2 048 à des découpages irréguliers sous automation. Aucune allocation ou libération via les opérateurs C++ ordinaires instrumentés dans le moteur. Cette vérification exclut les allocations alignées, malloc direct, verrous et wrappers hôte.
- Pluginval niveau 5 affiche une latence de 0 dans sa fiche VST3. Le test direct de IAudioProcessor::getLatencySamples renvoie bien 48 avant et après activation en 2×. La compensation dans une station reste à vérifier.

## Interface native et ducking

La configuration plugin ajoute EditorTest. Le banc crée un éditeur JUCE en mémoire et lui fournit des blocs audio. Pour recréer les captures et mesurer uniquement le tracé du graphique, depuis la racine du dépôt en Release, utiliser deux exécutions séparées.

```sh
CONVECT_SNAPSHOTS="$PWD/build/screens" build/convect-editor-test
CONVECT_UI_BENCH=1 build/convect-editor-test
python3 -B tools/duck.py
```

- 19 tests CTest réussis dont 15 indépendants de JUCE. Les essais de la vue couvrent déplacement horizontal et vertical, Undo groupé, préservation de l’automation indépendante, A/B, Sync, Hold, restauration de session, bypass et bus auxiliaire mono ou stéréo avec signal à droite uniquement. Les images du graphique figé restent identiques sur plusieurs blocs, puis changent séparément en retirant Drive et Feedback.
- Les 16 points de référence de MetersTest proviennent de Confine 1b2580a à 48 kHz. Ils couvrent les deux branches pendant les rampes, l’attaque et le relâchement à 0,01 dB près. Le test vérifie les maxima et la consommation des mesures aux trois facteurs. RealtimeTest instrumente aussi la publication.
- Le script duck.py produit six WAV dans build/ducking avec la même atténuation globale. Une nappe Thermal Bloom reçoit un kick externe à 120 BPM de 1 à 5 s, Effect 85 %, Dry 20 %, seuil −18 dBFS, Release 150 ms. Les fichiers mix-before et mix-after ajoutent le kick après traitement. Les signaux flottants de piste sont identiques au témoin avec le bus déconnecté puis après relâchement à partir de 5 s. Le kick déclenche bien la réduction.
- Apple M4, moyenne de 20 captures du graphique seul à échelle normale et double, respectivement 0,67 et 1,89 ms en chorus, 2,30 et 6,47 ms en flanger, 1,18 et 3,46 ms en phaser. Ces mesures hors écran excluent la composition de la fenêtre dans une station.
- VST3 réussi sous pluginval niveaux 5 et 10. CLAP compte 32 réussites, 11 cas ignorés, un avertissement et aucun échec. Voir aussi le contrôle ergonomique ci-dessous.

## Installation et REAPER sur Mac M4

Après compilation Release des trois formats, fermer les hôtes qui utilisent Convect.
Le script vérifie les signatures, conserve les copies identiques et refuse de remplacer un bundle différent sous `~/Library/Audio/Plug-Ins`.

```sh
bash scripts/install-macos.sh
bash scripts/install-macos.sh --check
auval -v aufx Cvct Cnfp
python3 -B tools/duck.py
```

auval réussit sans avertissement. Rate conserve sa plage de 0,020 à 12 Hz et son défaut de 0,510 Hz. Avant correction, l’aller-retour de la valeur normalisée passait de 0,5062863827 à 0,5062863231 sur arm64. Les deux valeurs semblaient identiques à six décimales. Le calcul du rapport de logarithmes en double précision avant conversion en float élimine cet écart. ParametersTest vérifie l’égalité exacte après relecture de chaque défaut logarithmique.

Pour reproduire le test, utiliser un profil REAPER vierge et dédié. Y faire détecter Convect dans les trois formats, Confine et Contort en VST3. Le script crée 18 pistes dans un projet vide et écrit session.log et Convect.RPP dans le profil. Ne pas changer d’onglet pendant les 45 secondes de lecture. Fermer cette instance après sauvegarde puis lancer le rendu dans une nouvelle instance. Conserver les WAV de build/ducking.

```sh
host=/Applications/REAPER.app/Contents/MacOS/REAPER
dir="$PWD/build/validation/reaper"
mkdir -p "$dir"
test -f "$dir/reaper.ini" || printf '[REAPER]\n' > "$dir/reaper.ini"
"$host" -newinst -cfgfile "$dir/reaper.ini" -new "$PWD/scripts/reaper-validation.lua"
"$host" -newinst -cfgfile "$dir/reaper.ini" -renderproject "$dir/Convect.RPP"
python3 scripts/analyse-reaper.py "$dir/Convect-render.wav"
```

REAPER 7.86 arm64, 48 kHz, tampon de 512 échantillons. Le master du projet est à zéro pendant la mesure temps réel et retrouve son niveau avant sauvegarde. Aucune écoute subjective. Les trois fenêtres flottantes s’ouvrent. Les trois enveloppes donnent Chorus, Flanger, Phaser puis Chorus. Chaque piste de ducking annonce 48 échantillons de compensation en lecture, soit 1 ms. Confine et Contort sont chargés sur des pistes séparées hors master.

Le rendu stéréo 24 bits dure 120 secondes. AU, VST3 et CLAP occupent chacun 40 secondes, avec cinq segments de huit secondes dans l’ordre bypass, Mix nul, Chorus fixe, ducking externe et automation. Le kick arrive sur les canaux 3/4. Entre 1 et 5 secondes du segment, la variation RMS par rapport au Chorus vaut respectivement −1,093, −1,099 et −1,097 dB. Le niveau revient à la référence en fin de segment.

### Rappel du bypass CLAP

Le projet de régression Convect-native.RPP a été rouvert avec la correction, en modifiant uniquement le chemin de rendu. L’écart crête CLAP par rapport au pad passe de 0,221 à zéro. Le scénario de scripts/reaper-validation.lua vérifie désormais le bypass interne sur les trois formats, FX CLAP actif. Les anciennes sessions avec les deux bypass engagés exigent de désactiver les deux pour entendre l’effet. Voir [ADR 0005](adr/0005-bypass-clap.md).

### Ergonomie en lecture dans REAPER

Essais interactifs dans les fenêtres flottantes AU, VST3 et CLAP sur leurs pistes de ducking, master coupé, affichage Retina 2×. Contrôles effectués à la taille initiale et après réduction à environ 75 %.

- Parcours des six presets dans B. Undo revient de Soft Current à Molten Glass. A rappelle Thermal Bloom et son routage Sidechain. Le bouton Bypass passe de Off à On puis Off sans désactiver le FX hôte.
- Après libération de Hold, un glisser sur le graphique fait passer Center de 17 à 22,50 ms et Depth de 0 à 44,57 %. La flèche haut fait passer Mix de 48 à 49 %. Tab déplace le focus visible sur Output.
- Sync remplace Rate par Division. Negative inverse le feedback de +68 à −68 %. Les huit étages du Phaser, les graduations logarithmiques et le panneau de ducking restent visibles à taille réduite. Le témoin de réduction affiche notamment 2,3 dB pendant la boucle.
- L’essai a révélé un ancien nom de mode dans la banque après édition manuelle. L’éditeur indique désormais le mode actif suivi de « Edited » quand le mode diffère du preset de départ. Le test EditorTest couvre ce libellé et son annulation.

Pour AU et VST3, les pistes 5 et 10 ont été lues en boucle sur 24–32 s et 64–72 s. Les journaux de paramètres REAPER confirment les valeurs du glisser, le passage de Mix à 49 %, les huit étages et la commutation Sidechain → Input → Sidechain. Les deux fenêtres passent de 2 000 × 1 514 à 1 498 × 1 160 pixels, barre de l’hôte comprise. À cette taille, les boutons 6 et 8 stages ont été utilisés en AU et les commandes de modulation et de source en VST3. Ces essais interactifs précèdent la correction de précision de Rate. Le rendu de référence a ensuite été rejoué avec les trois versions réinstallées.

Comparaison des fichiers PCM Convect-validated.wav et Convect-rate.wav sur les trois formats. Bypass, Mix nul, Chorus fixe et ducking sont identiques échantillon par échantillon. Sur le segment automatisé, les écarts crête absolus sont de 0,0000395 en AU, 0,0000519 en VST3 et 0,0000878 en CLAP. Cette comparaison ne sépare pas les variations entre rendus de celles dues au changement de précision.

## Ableton Live 11 Suite 11.3.43 sur Apple Silicon

Essais avec les versions installées après correction de Rate. Live a détecté et chargé Convect AUv2 et VST3 0.1.0 sur deux pistes audio du même Set. Le journal de Live confirme la restauration des deux instances à la réouverture. Il indique aussi que la lecture d’un état séparé du contrôleur VST3 est non implémentée. Le Set contient bien ProcessorState. Ces essais ne vérifient pas le rappel de chaque réglage personnalisé.

Le Set de base a été enregistré dans Live. Les copies de test ont été préparées en éditant l’arrangement et les enveloppes du fichier ALS, puis ouvertes et rendues dans Live. En lecture temps réel à 48 kHz avec un tampon de 512 échantillons, le transport a avancé de 5.1.1 à 12.1.1 en passant par les deux pistes. Le master était à zéro dans cette copie. Aucune écoute subjective, mesure de décrochage ou mesure de latence propre à Live.

### Reproduction

1. Générer pad.wav avec `python3 -B tools/duck.py`. À 120 BPM, placer ce même fichier sans Warp sur trois pistes de l’arrangement aux mesures 1, 5 et 9. Laisser la première sans effet, puis charger Convect AU et VST3 sur les deux autres avec Thermal Bloom.
2. Enregistrer et rouvrir le Set. Exporter le master sans normalisation. Dans Comparison.als, les modulations démarrent à des instants différents. Les deux sorties sont stéréo et traitées. Ne pas exiger leur égalité.
3. Dans Automation.als, automatiser Depth à zéro sur les deux pistes traitées et Mix de 0 à 48 % entre les temps 4 et 4,1 après le début de chaque clip, soit de 2 à 2,05 secondes. Exporter à nouveau. Le rendu local AIFF stéréo 24 bits à 44,1 kHz utilise le dithering triangulaire de Live. Le script compare les trois premières tranches de huit secondes et ignore les huit secondes finales de silence.
4. Convertir en WAV flottant sans changer la fréquence puis analyser avec NumPy et SciPy.

```sh
cd build/validation/live
afconvert -f WAVE -d LEF32 Automation.aif auto.wav
python3 ../../../scripts/analyse-live.py auto.wav
```

| Mesure RMS en amplitude linéaire | AU | VST3 |
|---|---:|---:|
| Écart au signal sec pendant la première seconde | 8,41 × 10⁻⁸ | 8,45 × 10⁻⁸ |
| Écart au signal sec de 3 à 5 s | 0,0895 | 0,0895 |

Sur huit secondes, l’écart RMS AU/VST3 vaut 8,43 × 10⁻⁸. Le script rejette bien le rendu sans automation utilisé comme contrôle négatif. Mix à zéro ne teste pas le bypass interne. Le sidechain externe et les interactions détaillées avec les éditeurs restent à contrôler dans Live. Logic Pro est indisponible.

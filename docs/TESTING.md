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
- AU compilé et signé localement. auval après installation et essais en station restent à faire pour compléter la validation. Aucun test d’écoute effectué.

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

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

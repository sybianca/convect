# Convect

Convect est un effet de modulation stéréo pour macOS Apple Silicon. Il associe chorus, flanger et phaser à une boucle de feedback saturée et à un ducking commandé par l’entrée ou un sidechain externe.

![Vue Chorus de Convect](docs/ui/chorus.png)

La version 0.1.0 propose six presets, des mémoires A/B, une commande Undo et un graphique interactif. Faites glisser le graphique horizontalement pour régler Center et verticalement pour régler Depth.

## Compatibilité testée

| Hôte sur Apple Silicon | Formats |
| --- | --- |
| REAPER 7.86 | AU, VST3, CLAP |
| Ableton Live 11 Suite 11.3.43 | AU, VST3 |

Le [rapport de validation](docs/TESTING.md) précise les scénarios couverts et les limites des essais. Le traitement par défaut utilise un suréchantillonnage 2× et déclare 48 échantillons de latence.

## Compilation locale

Utiliser les outils de développement Xcode, CMake 3.24 ou supérieur et Ninja.

```sh
git clone --recurse-submodules https://github.com/sybianca/convect.git
cd convect
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCONVECT_BUILD_PLUGIN=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Les trois bundles signés localement se trouvent dans `build/Convect_artefacts/Release`. Pour les installer dans le compte courant, fermer les hôtes puis lancer `bash scripts/install-macos.sh`. Le script refuse de remplacer une version différente.

## Intégration continue

Les pushs sur main et les pull requests lancent les [contrôles rapides](.github/workflows/ci.yml) sous Linux, sans sous-modules : en-têtes et tous les tests du moteur. `bash tools/quick-check.sh` fait de même en local.

[Portability](.github/workflows/portability.yml) compile les plugins sur macOS arm64, passe tous les tests puis auval. Exécution chaque nuit à 02:17 UTC, sur les tags `v*`, ou à la demande depuis **Actions → Run workflow**.

## Documentation

- [Spécification](docs/SPEC.md) et [architecture](docs/ARCHITECTURE.md)
- [État du prototype](docs/IMPLEMENTATION.md) et [travaux à venir](docs/BACKLOG.md)
- [Licence AGPL-3.0-only](LICENSE) et [composants tiers](THIRD_PARTY.md)

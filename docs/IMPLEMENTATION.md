# Premier prototype audio 0.1.0

Astra a intégré le moteur stéréo, les transitions, la boucle, le mixage, JUCE, les formats et les tests d’ensemble. Trois agents Luna ont livré respectivement les paramètres et le chorus, la modulation et le flanger, le ducking et le phaser. La revue a séparé le direct du phaser et corrigé le nombre de lectures du chorus ainsi que ses excursions aux bornes.

## Ce qui fonctionne dans le code

- Le moteur reçoit des blocs flottants en place. Un pointeur droit nul désigne une piste mono. Le bus auxiliaire facultatif est lu avant écriture. L’adaptateur transmet le tempo, la signature et un instantané des 25 paramètres par bloc.
- Les six programmes usine alimentent les trois moteurs. Le premier chargement utilise Thermal Bloom. Le navigateur natif affiche les six programmes avec accès Classic et Extreme pour chaque moteur.
- ConvectState v1 contient le numéro de programme et les valeurs physiques par identifiant. Les champs absents retrouvent Init. Les autres versions sont ignorées.
- Les trois bundles arm64 sont produits sous build/Convect_artefacts/Release avec signature locale ad hoc. Installation utilisateur explicite avec scripts/install-macos.sh. Les trois formats ont été testés dans REAPER 7.86 sur Apple Silicon. AU et VST3 ont aussi été testés dans Live 11.3.43. Voir TESTING.md.

## Réutilisation

Confine fournit le modèle de rampe linéaire et le détecteur adapté aux deux branches. Contort fournit les conventions de séparation CMake, d’identification et de signature. Les deux utilisent une vue native et des validateurs hors hôte. Les contrôles ont été adaptés à la géométrie de Convect avec leur propre liaison aux paramètres. Les sources et licences sont recensées dans THIRD_PARTY.md à la racine.

## Phase 3 — Premier banc comparatif

Terra a extrait la non-linéarité et ses tests. Luna a préparé les signaux synthétiques et le lecteur. Astra a intégré les chemins, corrigé la continuité à Drive nul, stabilisé le signal de référence et synchronisé les trois lectures. Les 63 [rendus reproductibles](TESTING.md) comparent la position du Drive, le Mix et les facteurs de suréchantillonnage. Voir [les mesures](adr/0002-saturation.md).

## Phase 3 — Suréchantillonnage temps réel

Terra a adapté le filtre de Contort. Luna a préparé le banc CPU et les tests de latence. Astra a intégré la conversion, aligné les commandes et les signaux, complété les essais par impulsion, mesuré les trois formats et retenu le 2× provisoire. Les [résultats](adr/0003-surechantillonnage.md) distinguent le coût du moteur, la latence déclarée et les essais restant en station.

## Écoutes à l’aveugle

Les trois choix de la première écoute confirment le Drive sur la somme. La seconde écoute donne un choix en 2× et deux en 1× avec des écarts jugés faibles. Le prototype conserve le 2× commun. Voir les retours dans les ADR 0002 et 0003.

## Phases 4 et 5 — Ducking et éditeur JUCE

Luna a développé les potentiomètres et la rangée de ducking, Terra le graphique initial. Astra a intégré la publication, la barre de presets, les états, la vue et les tests, puis optimisé le dessin des lignes à haute densité. La [vue native](adr/0004-interface.md) est intégrée dans les trois formats. Les commandes de démonstration sont exclues.

## Suite

Vérifier la vue dans une station, notamment les gestes sur écran Retina et le redimensionnement. Tester en station le routage, les transitions, le rendu hors ligne et le rappel de session. La qualité musicale reste à évaluer.

# Convect

Lire docs/IMPLEMENTATION.md pour l’état réel, docs/SPEC.md pour le contrat et docs/ui/mockup.html pour la cible graphique. Documentation en français, contrôles en anglais. Conserver les ID publics et versionner l’état. Documenter les arbitrages dans docs/adr.

C++20 sans JUCE dans engine/. Réserver la mémoire dans prepare. Aucun verrou, accès disque, journal ou allocation dans process. Un seul direct et une seule enveloppe de détection. Tester en Release avec les commandes de docs/TESTING.md.

Suivre la répartition des rôles d’IMPLEMENTATION_PROMPT.md pour les travaux indépendants. Confine et Contort restent en lecture seule. Ne jamais référencer leurs chemins dans le build. Garder les notices et les révisions des sous-modules. Commits locaux ciblés, aucun push sans demande explicite.

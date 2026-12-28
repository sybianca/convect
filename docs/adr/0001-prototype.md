# 0001 — Boucle causale et compilation autonome

Décision provisoire. Retenir la fréquence native, une interpolation linéaire et zéro latence déclarée. Pour les deux moteurs à retard, lire avant de réinjecter évite de décaler le peigne d’un échantillon. Seul le phaser reprend la sortie précédente. Le filtre passe-tout utilise une récurrence du premier ordre avec précompensation. La saturation tanh intervient sur la somme et la protection douce reste active à Drive nul.

Le coût est un risque de repliement et de perte d’aigus. Comparer à 2× et 4× et à une saturation en sortie avant de retenir cette topologie pour diffusion. Le passage par zéro reste différé.

Le moteur et les tests sont autonomes. JUCE et CLAP sont optionnels et épinglés par Git. L’éditeur générique sert aux validations de format pendant le développement de la vue native.

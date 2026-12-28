# Convect — Ordre des essais

## Phase de conception réalisée

Maquette autonome de 1 000 × 746 px, captures des trois modes et documents de conception. Vérifications dans Chromium local avec Playwright sur la maquette muette. Les six rappels, le passage entre moteurs, le déplacement simultané de Center et Depth, Undo, A/B et la déconnexion du kick ont été exercés. À phase figée, des comparaisons du canevas ont vérifié que supprimer Feedback ou Drive change séparément l’image. Captures relues après ajustement de l’échelle Chorus.

## Suivi du prototype

Les trois moteurs, la boucle à fréquence native, le ducking et les six réglages sont intégrés. Voir [les essais réalisés](TESTING.md). Le banc de 63 rendus compensés est disponible. Restent les écoutes à l’aveugle, le kick isolé pour le sidechain, la validation en station du 2× et de la compensation de latence et les relevés pour la vue native.

## Critères de validation

1. **Banc d’écoute** — Préparer une note mono, une nappe, une boucle sèche et un kick séparé à 120 BPM. Comparer à l’aveugle en stéréo puis en mono, avec compensation externe à ±0,3 LU sur le même extrait. Consigner le niveau crête et les impressions à Mix 15 %, 50 % et 100 %. Retenir un réglage épais qui reste identifiable à faible Mix sans vibrato gênant.
2. **Moteurs propres**, après 1 — Vérifier les retards par impulsion, le nombre de creux du phaser et la fréquence du premier creux du flanger à Hold et Feedback nul. Cible à 48 kHz, écart inférieur à 2 % sous 5 kHz par rapport au modèle numérique. Comparer I, II, I+II en écoute mono. Tester le passage par zéro dans une branche isolée et mesurer son coût avant toute décision.
3. **Boucle**, après 2 — Comparer Drive interne et saturation de sortie à volume égal. Balayer les deux signes de Feedback et Tone, envoyer une impulsion puis 30 s de silence à ±100 %. Exiger des valeurs finies et des états bornés. Après retour de Feedback à zéro, viser moins de −90 dBFS après 1 s de silence. Documenter les zones qui entretiennent une note. Mesurer repliement sur sinus balayé, latence, dérive d’accord et CPU à 1×, 2×, 4×. Choisir la qualité la plus légère jugée acceptable.
4. **Ducking**, après 2 et en parallèle des écoutes de 3 — Comparer les gains des deux branches échantillon par échantillon à Confine sur les mêmes enveloppes de détection. Inclure seuil, double seuil, demi-réduction, bus mono, stéréo, silencieux ou absent, Dry seul et Bypass. Cibles de 0,01 dB et un échantillon sur les rampes à entrée identique. À quantités nulles stabilisées exiger l’identité binaire avec le chemin sans réduction. Après relâchement comparer les états de boucle à un rendu témoin sans ducking.
5. **Temps réel**, après 3 et 4 — Répéter à 44,1, 48, 88,2, 96 et 192 kHz, blocs de 1, 32, 64, 128, 512, 2048 et tailles variables. Automatiser rapidement centres, étages, moteur, Hold, Sync, Mix, feedback et bypass. Contrôler absence de clic à l’écoute, de rupture de phase du LFO et de données non finies. Instrumenter allocations et verrous, exiger zéro dans le callback. Relever le pire temps par bloc pendant les fondus.
6. **Intégration**, après 5 — Porter la vue native. Vérifier au clavier, sur écran Retina et à taille réduite le repérage des creux et du ducking. Tester les six presets, A/B, Undo, restauration de session, paramètres inconnus et coexistence avec Confine et Contort. Sur Mac arm64 valider AU dans Logic ou Live, VST3 dans Live ou REAPER et CLAP dans REAPER selon disponibilité. Vérifier routage auxiliaire et rendu hors ligne. Remplir ensuite la matrice des autres cibles avec version d’hôte, architecture et résultat, en distinguant compilation et essai réel.

**Décision à prendre en premier** — Comparer la saturation interne à la saturation de sortie sur Thermal Bloom et Jet Furnace. Si le retour enrichit clairement le son à niveau égal, conserver cette architecture et calibrer la zone proche de l’oscillation avant de multiplier les variantes.

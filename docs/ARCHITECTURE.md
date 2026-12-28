# Convect — Architecture proposée

Le prototype est décrit dans [IMPLEMENTATION.md](IMPLEMENTATION.md). Les trois moteurs partagent une façade et un seul est sélectionné à la fois. Le ducking et la priorité Apple Silicon sont acquis. Les réglages de boucle, la latence et les modèles ci-dessous sont des hypothèses à valider à l’écoute.

## Routage commun

    Piste → Input → x
    x → alignement → gain Dry → entrée sèche de Mix
    x + retour → Drive → moteur → protection → w
    w → coupe-DC → Tone → Feedback → retour
    w → Width → gain Effect → entrée humide de Mix
    Mix → Output
    x ou bus auxiliaire mono/stéréo → détecteur → gains Dry et Effect

Pour lever toute ambiguïté, seules les sorties Dry et Effect entrent dans Mix. w alimente le retour avant Width et avant toute réduction. Aucun direct ajouté dans le moteur. Le niveau d’entrée influence la saturation. Le réglage Output n’agit jamais sur la boucle. Un bus mono est dupliqué en interne, une sortie mono prend la moyenne L/R. Width multiplie le canal latéral du signal humide en M/S. Offset agit en amont sur les phases des modulateurs.

## Trois chemins humides

- **Chorus** — Somme saturée → lectures fractionnaires multiples → passe-bas doux autour de 8 kHz → moyenne normalisée par canal → w. Tester interpolation cubique contre linéaire à profondeur forte. I utilise une paire stéréo sinusoïdale, II accélère la paire à 1,57 × Rate, I+II superpose les deux paires avec un décalage initial de 0,31 cycle sur II. Retard en ms égal à Center + 4 × Depth normalisé × sinus. La moyenne limite l’accumulation de gain. Vérifier la tenue en mono des voix quasi opposées.
- **Flanger** — Somme saturée → retard fractionnaire unique par canal → w. Retard en ms égal à Center × (1 + 0,93 × Depth normalisé × sinus). À 0,25 ms au centre et profondeur maximale, borner la lecture à un échantillon interne minimum. Retour signé, indépendant de la polarité du mélange. À retard T en secondes, creux idéalisés à (k + ½)/T pour un mélange égal sans retour. Le signe du retour déplace les résonances. Mesurer la fréquence effective à l’impulsion.
- **Phaser** — Somme saturée → 4, 6 ou 8 passe-tout du premier ordre en série → w. Fréquence commune Center × 2^(2,3 × Depth normalisé × sinus), bornée entre 20 Hz et 0,45 Fs. Prototyper un intégrateur trapézoïdal avec précompensation de fréquence. Quatre étages donnent deux creux au mélange égal sans retour. Le chemin direct des passe-tout impose de rompre la boucle algébrique par un retard interne d’un échantillon. Tester ensuite une résolution implicite si le décalage est audible.

## Réinjection et protection

Point de départ à comparer au même moteur avec saturation uniquement après la boucle. Pour une commande signée b entre −1 et 1, tester un gain de retour de signe b et de module 1,02 × (1 − (1 − |b|)²). La pente faible en haut de course facilite le réglage de la résonance. Le seuil réel dépend des pertes de filtre. Ne pas promettre l’auto-oscillation sur chaque réglage.

Filtrer le retour par un passe-haut à 15 Hz puis un passe-bas à Tone. Saturer la somme x + retour avec tanh(G × somme)/G, G = 10^(Drive/20), en fondant depuis l’identité entre 0 et 3 dB. Compenser le niveau à l’écoute hors boucle. À Drive nul garder un limiteur doux indépendant au-delà de −3 dBFS internes, asymptote à ±1,5. Surveiller les états non finis et le continu, couper et réinitialiser la branche fautive, rétablir progressivement. Feedback à zéro coupe la réinjection avec une rampe de 10 ms. Prévoir un indicateur de surcharge de sortie, sans écrêter le direct.

Comparer 1×, 2× et 4× en suréchantillonnant toute la boucle humide. Les filtres de conversion restent hors retour. Chaque retard ajouté ΔT abaisse l’accord approximatif de 1/T à 1/(T+ΔT), auquel s’ajoute la phase de Tone. Éviter de compter deux fois le retard propre de la ligne. Aligner le direct sur le retard fixe de conversion, jamais sur le retard musical. Choisir une qualité fixe commune après mesure, déclarer la latence entière à l’hôte et aligner le bypass.

**Passage par zéro différé.** Pour une avance relative maximale de 4 ms, retarder le direct de 192 échantillons à 48 kHz, 384 à 96 kHz, en plus de la conversion. Balayer le retard humide de 0 à 8 ms avec marge causale pour l’interpolation. Cette latence affecterait tous les modes pour une commutation transparente. Garder la V1 causale à retard positif tant que l’intérêt musical de cette option n’est pas établi.

## Transitions et temps réel

Préallouer deux chaînes à la préparation. Lors d’un changement de moteur ou d’étages, amorcer la seconde à retour nul, augmenter son retour puis fondre linéairement les deux sorties humides sur 40 ms. Garder un seul direct et une seule enveloppe de ducking. Conserver la phase, mettre en attente uniquement la dernière destination si les changements se chevauchent. Effacer les longues lignes par invalidation des lectures anciennes. Mesurer le pic CPU des transitions. Bypass passe en 10 ms au signal original aligné, sans gain ni ducking. Continuer les états pendant le bypass logiciel.

Moteur C++ sans JUCE, adaptateur JUCE pour bus, tempo, paramètres et état, vue alimentée par instantanés atomiques. Préparer les tampons hors traitement, découper les blocs trop grands, aucune allocation, attente, opération disque ou création graphique dans le callback. Traiter les paramètres à leurs offsets si disponibles. Réduction maximale publiée par échange atomique comme dans Confine. Voir [éditeur et mesures](adr/0004-interface.md) pour le protocole de lecture et les approximations de la vue.

## Projet autonome et portage

Proposition d’identifiants à vérifier avant publication — code produit Cvct, CLAP et bundle org.convect.audio.modulation, état ConvectState v1, banque utilisateur Convect/Presets dans le dossier de données de l’utilisateur. Aucun accès aux répertoires voisins au lancement.

D’après THIRD_PARTY.md de Confine, évaluer JUCE 9.0.7 sous AGPL-3.0 et le code familial AGPL-3.0-only en conservant les notices. Reprendre le découpage des cibles CMake et les tests moteur indépendants, figer les révisions dans le nouveau projet. Pont clap-juce-extensions cacbc07, CLAP 1.2.10, helpers et SDK VST3 3.8.0 sous MIT selon cet inventaire. Tester spécifiquement le bus auxiliaire et la restauration des identifiants par format. La maquette embarque IBM Plex Sans sous OFL-1.1 avec sa notice. Les révisions intégrées figurent dans les sous-modules Git.

| Priorité | Système | Architecture | Formats prévus | Compilé | Validé en hôte |
|---|---|---|---|---|---|
| 1 | macOS | arm64 | AU, VST3, CLAP | Oui, Release | REAPER 7.86 (trois formats) et Live 11.3.43 (AU et VST3), voir TESTING.md |
| 2 | macOS | x86-64 | AU, VST3, CLAP | Non | Non |
| 2 | Windows et Linux | x86-64 | VST3, CLAP | Non | Non |
| 3 | Windows et Linux | arm64 | VST3, CLAP selon hôtes et SDK | Non | Non |

Le [banc de saturation](adr/0002-saturation.md) sélectionne le placement de Drive à la préparation du moteur. Les formats actuels saturent la somme et suréchantillonnent la branche humide en 2× par défaut. Le direct et le bypass sont alignés sur les 48 échantillons déclarés. Voir [ADR 0003](adr/0003-surechantillonnage.md).

# Convect — Spécification de conception v1

## Contrat et hypothèses

Acquis — trois moteurs, commandes communes, direct propre, réduction indépendante des branches, interface anglaise. Les valeurs musicales et les lois de modulation sont proposées pour le premier prototype. Init correspond à Thermal Bloom, également chargé à l’ouverture de la maquette. La case B de démonstration contient Soft Current.

| Identifiant | Commande et domaine | Init | Loi |
|---|---|---|---|
| mode | Chorus, Flanger, Phaser | Chorus | choix |
| chorus_style | I, II, I+II | I+II | choix |
| stages | 4, 6, 8 | 4 | choix |
| rate | 0,02–12 Hz | 0,51 | log |
| sync | libre ou tempo | libre | booléen |
| division | 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8, 1/16 | 1 bar | choix |
| hold | mouvement arrêté | non | booléen |
| depth | 0–100 % | 54 | linéaire |
| chorus_center | 6–28 ms | 17 | linéaire |
| flanger_center | 0,25–8 ms | 3 | log |
| phaser_center | 100–3 600 Hz | 740 | log |
| feedback | −100 à +100 % | +68 | bipolaire, gain décrit dans Architecture |
| drive | 0–30 dB | 14 | linéaire en dB |
| tone | 300–16 000 Hz | 3 800 | log |
| offset | 0–180° entre L et R | 112 | linéaire |
| width | 0–160 % du canal latéral | 126 | linéaire |
| input, output | −18 à +18 dB chacun | 0 | linéaire en dB |
| mix | 0–100 % | 48 | linéaire |
| duck, duck_dry | Effect, Dry de 0 à 100 % chacun | 0 | linéaire |
| duck_source | Input ou Sidechain | Input | choix |
| duck_threshold | −60 à 0 dBFS | −18 | linéaire en dB |
| duck_release | 10–1 000 ms | 150 | log |
| bypass | contournement | non | booléen |

Tous ces paramètres sont automatisables. Les boutons Positive et Negative modifient le signe de Feedback, sans paramètre redondant. À zéro le prochain déplacement signé décide. Utiliser une rampe de 20 ms pour les continus, en domaine logarithmique pour fréquences et durées log, 10 ms pour Feedback. Interpoler la fréquence du LFO sans réinitialiser sa phase. Sync conserve Rate libre en mémoire. Les mesures suivent le tempo et la signature, repli à 120 BPM en 4/4. Hold fige les phases mais laisse Center, Depth et la boucle actifs. Les changements discrets suivent les fondus de l’architecture.

En session, mémoriser les deux états A/B, la sélection, les centres et variantes par moteur, la phase figée si Hold, le nom de preset et la version. Exclure les tampons audio, le détecteur, Undo et la démo. À la restauration borner les valeurs, remplacer les champs absents par Init et préserver les identifiants. Undo regroupe un glissement en une action. Les presets rappellent un état musical entier avec ducking nul. Les actions de l’éditeur notifient l’hôte en début et fin de geste. Les commandes de banque, A/B et Undo ne sont pas des paramètres audio.

## Mélange

Pour m = Mix/100, sortie avant Output = (1−m) × gain Dry × direct aligné + m × gain Effect × humide élargi. À 0 % seul le direct reste, éventuellement réduit par Dry. À 100 % seul l’effet reste, éventuellement réduit par Effect. Aucun mélange caché.

| Moteur | 50 % | 100 % |
|---|---|---|
| Chorus | assise centrale et voix mobiles | ensemble mobile, hauteur plus perceptible |
| Flanger | peigne profond si niveaux égaux | retard modulé et résonances de boucle, disparition du peigne dû au mélange |
| Phaser | creux mobiles par opposition de phase | rotation de phase, amplitude plate dans le cas idéal linéaire sans retour à réglage fixe |

Une réduction asymétrique comble les creux et déplace l’équilibre perçu. Deux réductions égales préservent leur contraste. Le témoin montre la plus grande atténuation des branches, même si celle-ci contribue peu au mélange.

## Ducking de référence

Priorité au code actuel de Confine (engine/Ducker.h, engine/ParamTable.h, ui/MainView.cpp et ADR 0019 corrigé). Prendre le maximum absolu L/R de la source, sur la fenêtre courante de 7 ms et la précédente. Le bus externe absent vaut zéro, sans repli. Pour un seuil linéaire S, cible = clamp(crête/S − 1, 0, 1). Le double du seuil correspond à +6,02 dB. Monter de 0 à 1 en 10 ms et descendre de 1 à 0 en Release, à pente constante. Pour chaque branche multiplier par la quantité normalisée lissée sur 20 ms, arrondir les angles avec une constante de 1,5 ms puis appliquer −24 dB fois cette profondeur. À zéro stabilisé, gain exactement unitaire. Continuer le détecteur au repos. Les commandes grisées restent accessibles.

## Six points de départ à écouter

Colonnes dans l’ordre du panneau. Center est en ms sauf Phaser en Hz. Offset en degrés, Tone en Hz, Drive en dB, autres quantités en %. Gains à zéro dB, Rate libre, Hold et Bypass désactivés, ducking initial inactif.

| Nom | Moteur | Rate Hz | Depth | Center | Feedback | Drive | Tone | Offset | Width | Mix |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Soft Current | Chorus I | 0,32 | 24 | 15 | 8 | 2 | 5200 | 145 | 100 | 42 |
| Thermal Bloom | Chorus I+II | 0,51 | 54 | 17 | 68 | 14 | 3800 | 112 | 126 | 48 |
| Tape Tide | Flanger + | 0,09 | 84 | 3 | 52 | 3 | 6800 | 12 | 100 | 50 |
| Jet Furnace | Flanger − | 0,18 | 71 | 1,4 | −94 | 20 | 9400 | 65 | 112 | 50 |
| Amber Sweep | Phaser 4 | 0,45 | 72 | 740 | 12 | 1 | 6400 | 0 | 100 | 50 |
| Molten Glass | Phaser 8 | 0,23 | 87 | 1200 | 91 | 18 | 4300 | 92 | 118 | 46 |

- **Soft Current** — Tenir une note mono et chercher le point où le doublage devient un vibrato.
- **Thermal Bloom** — Faire passer une nappe sous le kick. Vérifier si le grain revient entre les frappes sans masquer le centre.
- **Tape Tide** — Sur des cymbales, suivre le balayage sur un cycle complet puis réduire Mix à 15 %.
- **Jet Furnace** — Figer le peigne sur une caisse claire, accorder Center puis inverser le retour à niveau compensé.
- **Amber Sweep** — Sur une guitare sèche, ne toucher qu’à Rate et écouter la régularité des deux creux.
- **Molten Glass** — Tenir un accord, ramener Depth presque à zéro puis ouvrir Tone pour isoler les harmoniques entretenues.

## Maquette hors ligne

Ouvrir ui/mockup.html. Glisser les potentiomètres verticalement ou utiliser les flèches. Dans le graphique, déplacer horizontalement le centre et verticalement la profondeur. Les points clairs indiquent l’instant présent, les plages ombrées l’excursion. Le temps du chorus est exprimé en cycles relatifs avec échelle verticale recentrée. Les deux autres vues affichent des fréquences logarithmiques et une trace verticale. Les stries figurent Drive, la persistance dépend de |Feedback|.

Classic et Extreme rappellent les presets du moteur. Try ducking règle Effect à 85 %, Dry à 20 % et choisit Sidechain. Couper Kick routed pour observer le retour à zéro. Réactiver puis choisir Input pour comparer.

Simulation muette. Les niveaux, la détection à la cadence d’affichage et les trajectoires idéalisées ne mesurent aucun son. Le peigne est limité à 16 traces par canal. Les creux ignorent la saturation, Tone, la balance et la phase de retour. A/B et Undo restent en mémoire volatile. La maquette réinitialise Center et la variante lors du changement de moteur et conserve les autres commandes, le sélecteur indique le preset de base. La version audio devra mémoriser chaque centre. Le tempo de démonstration reste fixe.

## Portée du prototype 0.1.0

Les choix sont stockés à partir de zéro, notamment Stages (0, 1, 2 pour 4, 6, 8). La vue JUCE et le rappel des deux côtés A/B, du programme et des phases figées sont intégrés. Undo reste local. Glisser les potentiomètres verticalement, maintenir Maj pour le réglage fin, utiliser les flèches au clavier ou double-cliquer pour retrouver Init. Sync remplace Rate par Division. La rangée de ducking reste visible. L’automation est lue en début de bloc.

Le plugin sature la somme de l’entrée humide et du retour filtré. Le facteur de suréchantillonnage est fixé à la compilation du plugin (1×, 2× par défaut ou 4×). Les latences correspondantes sont de 0, 48 ou 72 échantillons. Le facteur ne fait pas partie des sessions. Les 25 paramètres, les six programmes et le format de session restent inchangés.

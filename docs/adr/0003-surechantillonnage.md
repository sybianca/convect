# 0003 — Suréchantillonnage temps réel de la branche humide

## Décision provisoire

Compiler le plugin en 2× par défaut avec 48 échantillons de latence. Conserver 1× et 4× comme variantes de compilation. Cette décision remplace le choix de fréquence native des ADR 0001 et 0002. Aucun réglage automatisable supplémentaire. Le moteur autonome conserve 1× par défaut pour reproduire les premiers rendus. Le placement du Drive sur la somme reste inchangé pendant les écoutes.

Le 2× réduit le résidu de 13 à 19 dB sur les trois sondes et demande environ 1 % du temps d’un cœur à 48 kHz en régime établi. Le 4× apporte jusqu’à 24 dB supplémentaires sur ces sondes, avec une latence supérieure de 24 échantillons et un coût presque doublé. Le bénéfice audible reste à établir. Pour reproduire à l’identique les sessions 1×, recompiler avec le facteur 1.

## Routage et temps

Les étages FIR demi-bande symétriques à 97 coefficients sont adaptés de Contort. Un aller-retour à 2× retarde de 48 échantillons hôte. L’étage suivant ajoute 24 échantillons hôte. Les convertisseurs restent en dehors de la réinjection et sont partagés par les deux chaînes pendant une transition. Les retards musicaux et le LFO utilisent la fréquence interne. Le phaser garde un retard de boucle d’un échantillon interne.

Un historique fixe aligne les paramètres de la boucle sur le retard d’interpolation. Le direct, le bypass, les deux gains du ducking et les contrôles de sortie suivent le retard total. L’enveloppe, le lissage et les fondus de 40 ms conservent leur horloge hôte. Le premier pic humide du flanger à profondeur nulle suit le retard de conversion plus le retard musical. Seul le retard de conversion est déclaré à l’hôte.

## Mesures sur Apple M4 arm64, Release

[Tableau complet](../measurements/m4-realtime.csv). Trois passages, cinq fréquences, blocs de 32, 128 et 512, trois facteurs. Chaque cas comporte un préchauffage d’au moins 100 ms et au moins 300 ms de signal ou 100 blocs. Les presets stables sont Thermal Bloom, Jet Furnace et Molten Glass. En transition, une nouvelle destination est demandée toutes les 20 ms au prochain bloc.

À 48 kHz et 128 échantillons, le budget est de 2 667 µs. Les pourcentages sont les médianes des temps CPU moyens du thread rapportés à la durée audio. Le maximum est le pire temps écoulé observé en transition, interruptions comprises.

| Facteur | Retard | CPU stable | CPU transition | Pire bloc en transition |
|---|---:|---:|---:|---:|
| 1× | 0 ms | 0,557 % | 0,867 % | 39,79 µs |
| 2× | 1 ms | 1,005 % | 1,488 % | 60,25 µs |
| 4× | 1,5 ms | 1,802 % | 2,786 % | 103,38 µs |

Aucun dépassement sur 216 108 blocs. Le pire bloc occupe 32,73 % de son échéance tous cas confondus. À 192 kHz et 128 échantillons, les médianes en transition montent à 5,56 % en 2× et 10,37 % en 4×. Mesures du moteur avec conversion, sans enveloppe JUCE, interface, station ni périphérique. Elles ne garantissent pas le comportement d’une session chargée.

## Repliement et accordage

Même protocole sinusoïdal que l’ADR 0002. Le rendu utilise cette fois les convertisseurs causaux du moteur. Résidu relatif à la fondamentale en dBc, après retrait de la latence déclarée.

| Entrée | 1× | 2× | 4× |
|---|---:|---:|---:|
| 8 303 Hz | −9,93 | −25,37 | −27,86 |
| 9 973 Hz | −9,93 | −29,16 | −52,97 |
| 13 007 Hz | −9,93 | −23,10 | −41,80 |

La troisième harmonique de 8 303 Hz tombe à 24 909 Hz dans la zone de transition du dernier demi-bande à 48 kHz. Le 4× temps réel y reste très éloigné du FIR hors ligne de référence (−64,67 dBc). Examiner une pente plus forte si ce défaut est audible.

Le premier creux du flanger reste à moins de 0,021 % de la cible. Sur 63 points entre 100 Hz et 18 kHz, le phaser fixe sans retour s’écarte de son modèle numérique à chaque fréquence interne de moins de 0,001° et de 0,003 dB après compensation. Le modèle dépend de la fréquence interne. À +94 % de retour et Tone 9 400 Hz, le pic dominant du phaser Molten Glass figé passe de 493 à 494 Hz entre 1× et 2×. Pour Jet Furnace à −94 %, le pic passe de 360 à 359 Hz.

## Retour de la seconde écoute

Selon la clé de build/realtime/listening/key.csv, Thermal Bloom A correspond au 2×, Jet Furnace B et Molten Glass B au 1×. Les rendus sont jugés très proches. Ce passage unique ne permet pas de conclure à une préférence reproductible par moteur. On conserve le 2× commun pour le prototype au vu de la réduction du repliement mesurée et de la latence fixe de 48 échantillons. Aucun changement de facteur au rappel des presets. Le 4× reste disponible pour comparaison.

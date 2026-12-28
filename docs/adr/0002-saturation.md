# 0002 — Comparaison du Drive à niveau compensé

Décision provisoire. Conserver la saturation de la somme à fréquence native dans le plugin. Utiliser le rendu 4× comme référence hors ligne, avant de choisir le compromis temps réel. Aucun nouvel identifiant public, aucune migration de session. Les variantes sont sélectionnées dans prepare, jamais au milieu d’un bloc.

## Ce qui varie

- Somme — Drive transforme ensemble le signal entrant et la réinjection filtrée. Même sans retour, le signal humide est coloré.
- Retour — Drive transforme uniquement la réinjection après Tone et le gain signé. À Feedback nul cette commande ne produit plus de grain.
- Sortie — Drive agit sur le signal humide après prélèvement du retour et avant Width. La saturation audible ne régule donc pas la boucle. La protection douce de la somme reste commune aux versions Retour et Sortie.

La loi de Drive reste tanh(Gx)/G avec G = 10^(Drive/20). La dérivée en zéro vaut un. Sur les trois premiers dB, le fondu part de la somme protégée ou de l’identité pour les étages isolés. À zéro les trois chemins sont identiques. La comparaison conserve un direct propre et la dynamique de chaque variante.

## Mesures et interprétation

Avec Jet Furnace à 100 % humide, l’écart brut entre les extrêmes atteint 12,69 LU. Le gain externe constant l’abaisse à 0,01 LU. Les deux dernières secondes de chaque extrait sont réservées au retour après arrêt de la source. À réglage d’usine, le signal de Jet Furnace traité par la saturation de sortie perd 2,67 LU au repli mono, contre 0,19 LU pour la somme. Le lecteur ne compense pas une seconde fois en mono afin de rendre cette perte perceptible.

Sur une impulsion de 0,5 suivie de silence, Hold actif et Offset nul, la troisième seconde du flanger à −94 % de retour et Tone 9 400 Hz atteint −35,74 dBFS RMS avec Drive sur la somme, contre −20,23 dBFS en sortie. À 800 Hz les deux passent sous le plancher du relevé de −200 dBFS. Sur le phaser à +94 % et 9 400 Hz, les pics dominants sont respectivement à 493 et 1 170 Hz. Ce sont des observations de résonance sur trois secondes, sans conclusion sur une oscillation permanente.

Le test de repliement isole le flanger à retard entier de 2 ms, Drive 20 dB, Mix 100 %, retour et profondeur nuls. Trois sinusoïdes cohérentes d’amplitude 0,45 placent toutes les harmoniques impaires supérieures au-delà de 24 kHz. La mesure porte sur l’énergie résiduelle hors continu et fondamentale, rapportée à la fondamentale, sur la seconde centrale.

| Entrée | 1× | 2× | 4× |
|---|---:|---:|---:|
| 8 303 Hz | −9,93 dBc | −29,11 dBc | −64,67 dBc |
| 9 973 Hz | −9,93 dBc | −29,17 dBc | −58,78 dBc |
| 13 007 Hz | −9,93 dBc | −23,15 dBc | −48,03 dBc |

À 9 973 Hz, les deux secondes audio demandent environ 8, 15 et 30 ms de calcul moteur seul. Le FIR symétrique hors ligne de 128 × facteur + 1 coefficients est centré par SciPy. En réalisation causale équivalente, les deux conversions coûteraient ensemble 128 échantillons de base, soit 2,67 ms à 48 kHz. Le banc traite tout le moteur à la fréquence supérieure, y compris le direct. Le retard interne du phaser change donc aussi. Pour les trois facteurs, l’écart du premier creux du flanger à 0,25, 1,4 et 3 ms reste au plus de 0,02 %.

Le choix de la somme maintient du grain à retour nul et limite davantage certaines résonances. Les mesures ne départagent ni la préférence musicale ni le bénéfice perceptible de 4×. Prochaine comparaison technique avec un convertisseur temps réel limité à la branche humide, en mesurant le coût des conversions, le retard du bypass et la phase du phaser.

## Retour de la première écoute

Selon la clé de build/listening/key.csv, Thermal Bloom B, Jet Furnace C et Molten Glass A correspondent tous à la somme entrée humide + retour filtré. On retient donc ce placement commun pour les trois moteurs. Cette préférence porte sur les trois extraits testés aux réglages d’usine.

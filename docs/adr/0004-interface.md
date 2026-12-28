# 0004 — Éditeur natif et mesures

La vue reprend la surface de 1 000 × 704 points de la maquette après retrait des 42 points réservés à la démonstration. La fenêtre redimensionnable garde les proportions entre 750 × 528 et 1 500 × 1 056. IBM Plex Sans est intégrée au binaire sous OFL. Le sélecteur conserve le nom du programme de départ tant que le mode correspond. Sinon il indique le mode actif suivi de « Edited ». Les flèches continuent de parcourir la banque depuis le programme de départ.

## Séparation des horloges

Le moteur fournit les deux phases en radians au début du dernier échantillon hôte traité, les commandes lissées alignées sur la branche humide et sa fréquence interne. Les crêtes post-Input et de sortie et la plus forte réduction des deux branches sont accumulées sur le bloc. Le processeur publie ces données par atomiques sans attendre le lecteur. À 30 Hz, l’éditeur conserve la trame précédente si une publication est en cours et consomme les maxima. Les indicateurs ont une retombée visuelle indépendante du son.

Les points clairs représentent les positions déduites des phases du moteur. Les voix de chorus emploient les retards, le déphasage stéréo et le décalage de 0,31 cycle de la voix II. Le flanger trace au plus seize creux par canal. Le phaser utilise le modèle passe-tout avec précompensation à la fréquence interne. Ces deux réponses sont des estimations linéaires à mélange égal. Les traînées projettent les trajectoires autour des phases courantes avec les réglages actuels. Elles ne mémorisent pas les positions passées sous automation. Feedback détermine leur longueur et Drive leur dispersion. La vue ne mesure pas un spectre de sortie. Pendant un fondu, elle représente la destination. À l’arrêt du traitement, les phases restent fixes et les commandes continuent à agir.

Pour tenir le budget d’affichage, la vue compose les lignes dans une image ARGB réutilisée par le thread graphique. Le tracé vectoriel indépendant de chaque strie prenait jusqu’à 122 ms en moyenne à échelle double sur le flanger. Le nouveau dessin conserve une grille vectorielle et un texte natif.

## États et gestes

La représentation ConvectState v1 garde les paramètres actifs à la racine pour accepter les anciennes sessions. Un enfant Alternate garde l’autre état, le drapeau slotB identifie le côté actif. Chaque côté mémorise le programme, les réglages et les deux phases si Hold est activé. Une requête atomique transmet ces phases au moteur en début de bloc. Elles restent figées pendant le retard d’interpolation avant que Hold ne parvienne à la boucle.

Undo est limité à 64 actions, hors session, et réinitialisé au changement de côté. Le déplacement dans le graphique encadre Center et Depth par des gestes hôte séparés mais les regroupe en une action locale. L’annulation d’un geste individuel laisse intacte l’automation des autres paramètres.

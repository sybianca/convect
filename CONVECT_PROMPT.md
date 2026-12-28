# CONVECT — Creative Modulation

Conçois Convect, troisième plugin de la famille Confine et Contort. Tu es responsable de la conception sonore, de l’interface et de l’architecture logicielle. Rédige les documents en français et les libellés de l’interface en anglais. Commence par la mission de conception décrite à la fin.

## Le geste musical

Pars d’une note de synthé mono tenue sous un kick. Je veux d’abord lui donner du corps sans entendre de vibrato évident. Puis je veux pouvoir resserrer le mouvement, faire ressortir une résonance, la faire gronder et la laisser chanter entre les frappes. Au passage du kick, la texture s’efface puis revient à l’endroit où elle aurait été si elle avait continué à jouer.

**Le critère décisif est l’épaisseur à niveau perçu comparable.** Vérifie aussi ce qui reste en mono et à faible Mix. Sur une boucle de batterie, je veux pouvoir salir le prolongement des coups en gardant l’attaque lisible. Sur une nappe, je veux pouvoir entendre les harmoniques évoluer même quand le balayage est presque immobile.

## Trois points de départ

Propose une interface commune avec un moteur actif à la fois pour la première maquette. Garde les commandes communes en place quand on change de moteur. Les références historiques servent de repères d’écoute. Privilégie la liberté de transformation dès qu’elle entre en conflit avec la fidélité au circuit.

- **Chorus** — Retrouve l’ampleur stéréo des Juno avec deux allures immédiatement accessibles, I et II, et une combinaison I+II plus agitée. Travaille les retards courts, le mouvement relatif des voix et la douceur des aigus. Permets de passer d’un doublage discret à un ensemble dense, désaccordé et granuleux.
- **Flanger** — Vise le balayage lent et profond des flangers des années 70. Permets de placer le peigne à la main, d’immobiliser le balayage et de jouer sur la polarité du feedback. Pousse le souffle de réacteur jusqu’à une résonance métallique accordable. Étudie le passage par zéro et chiffre son coût en latence avant de le retenir.
- **Phaser** — Propose un point de départ à quatre étages passe-tout dans l’esprit du Phase 90. Le seul geste sur Rate doit déjà être musical. Ouvre ensuite l’accès au centre du balayage, à sa profondeur, au nombre d’étages et à la réinjection pour aller du creux souple et vocal à une pulsation très colorée.

## La signature sonore

Donne autant de place à **Feedback et Drive** qu’à Rate et Depth. Explore en priorité une saturation dans la boucle. Chaque passage doit pouvoir transformer les harmoniques qui alimentent le suivant. Prévois aussi du grain à feedback nul, par exemple en saturant la somme de l’entrée humide et du retour avant le moteur. Garde le direct propre.

Propose un réglage Tone dans le retour pour choisir ce qui s’accumule. Fais entendre la différence entre une boucle sombre et épaisse et une boucle mordante. Préserve une zone propre, une longue plage expressive près de l’auto-oscillation et un retour rapide au calme quand on réduit Feedback. Explique comment tu maîtrises les crêtes, le continu, le repliement spectral et l’effet du délai de boucle sur l’accordage. Compare à niveau égal avec une saturation placée uniquement en sortie.

Prévois Rate libre ou synchronisé à l’hôte, Depth, décalage stéréo de la modulation, Width, Mix et gains d’entrée et de sortie. Distingue la vitesse, l’excursion et la position manuelle du balayage. Permets d’arrêter le mouvement sans perdre la couleur. Justifie chaque commande supplémentaire par un geste audible.

Décris la loi de Mix par moteur. Montre notamment où le direct se combine au signal déphasé ou retardé pour créer les creux. Évite de compter deux fois le direct. Documente ce qu’on entend à 0, 50 et 100 %, y compris lorsque le ducking modifie cet équilibre.

## Ducking de Confine

Reprends presque à l’identique la rangée inférieure de Confine, dans cet ordre et avec ses interactions.

**Effect · Dry · Source [Input | Sidechain] · Threshold · Release · Reduction**

- Effect et Dry règlent indépendamment les deux atténuations de 0 à 100 %, initialement à zéro. Le détecteur est commun. Applique les réductions aux branches avant Mix, en dehors de la boucle. Le LFO et la réinjection continuent de tourner. Bypass annule les deux réductions.
- Affiche les deux sources en permanence. Input écoute l’entrée de piste. Sidechain écoute exclusivement le bus auxiliaire mono ou stéréo. Si ce bus est absent ou silencieux, la réduction revient à zéro sans basculer sur Input.
- Reprends la détection de crête sur le canal le plus fort, la retenue de 7 à 14 ms et l’attaque fixe de 10 ms. Threshold va de −60 à 0 dB, avec −18 dB par défaut. La réduction commence au seuil et atteint 24 dB multipliés par la quantité de chaque branche à 6 dB au-dessus du seuil.
- Release va de 10 à 1 000 ms, avec 150 ms par défaut pour un retour complet. Le retour partiel est proportionnel. Reduction montre la plus forte des deux atténuations. À Effect et Dry nuls, atténue visuellement les réglages secondaires tout en les laissant manipulables. Vérifie la transparence du ducking désactivé.

## Maquette et filiation

Consulte en lecture seule les projets dans ../confine et ../contort. Ouvre docs/ui/mockup.html de Confine et docs/ui/studio.html de Contort. Pour le ducking, confronte docs/adr/0019-ducking.md, engine/Ducker.h, engine/ParamTable.h et la vue actuelle de Confine. En cas d’accès impossible, indique ce qui reste à vérifier et poursuis à partir de ce brief.

Reprends le fond graphite, IBM Plex Sans, les chiffres tabulaires, les courbes bleues, l’orange de la réduction, les potentiomètres et la barre de presets de 48 px. Pars d’une largeur de 1 000 px. Garde les repères A/B, Undo, Bypass et les niveaux. La rangée Ducking doit rester visible sans défilement dans les trois modes.

### Les lignes de flux de Convect

Inspire-toi des courants de convection pour dessiner le graphique central. Sur le fond graphite, de fines lignes bleues s’incurvent, se croisent et se resserrent. À faible intensité, on distingue chaque trajectoire. À mesure que le son s’épaissit, les lignes forment des faisceaux plus denses. La silhouette doit rester reconnaissable sur une capture fixe.

- En **Chorus**, trace le retard de chaque voix au fil du temps. Les lignes se rapprochent, se croisent puis s’écartent au rythme de la modulation.
- En **Flanger**, suis les creux du peigne sur un axe horizontal de fréquence. Laisse une courte trace des positions précédentes pour rendre le sens du balayage visible.
- En **Phaser**, utilise le même repère. Dessine des trajectoires plus espacées dont le nombre reflète les creux produits par les étages actifs.

Rate règle la vitesse du mouvement et Depth son amplitude. Quand la valeur absolue de Feedback augmente, prolonge les traces pour évoquer la recirculation. À mesure que Drive augmente, épaissis les traits par de fines stries qui évoquent la turbulence. Garde la position réelle des voix ou des creux lisible au premier plan. Quand le balayage s’arrête, les lignes se stabilisent.

Fais du graphique une surface de jeu. Permets de déplacer le centre horizontalement et de régler l’excursion verticalement, avec retour chiffré et commandes physiques équivalentes. Distingue la plage balayée de la position instantanée. Indique les approximations lorsque la saturation rend une réponse linéaire insuffisante.

Ouvre la maquette sur un chorus déjà épais. Donne accès en un clic à un réglage classique et à un réglage extrême par moteur. Ajoute une démonstration de kick simulé que l’on peut déconnecter pour tester le ducking. Distingue les commandes de démonstration de celles du produit.

## Architecture et cibles

Prévois un projet autonome dans un répertoire distinct, avec ses propres identifiants, presets et états de session. Évalue la réutilisation des composants JUCE, CMake et CLAP de la famille, leurs licences et leurs tests. Évite toute dépendance aux chemins locaux. Sépare le DSP de l’hôte et de la vue. Aucune allocation ni attente de verrou sur le thread audio.

Priorité absolue à macOS Apple Silicon arm64 en AU, VST3 et CLAP. Prévois également macOS Intel et Windows et Linux en x86-64 et arm64 lorsque les outils et hôtes le permettent. Sur Windows et Linux, cible VST3 et CLAP. Distingue les cibles prévues, compilées et validées en hôte.

## Première mission

Livre dans le nouveau projet les éléments suivants.

1. Un fichier docs/ui/mockup.html autonome et interactif, utilisable hors ligne, accompagné de captures des trois modes. Vérifie que Feedback et Drive ont des effets visuels distincts, y compris sur une capture fixe. Teste le changement de moteur, les gestes sur le graphique, les presets et la déconnexion du kick. Signale clairement les simulations.
2. Un fichier docs/ARCHITECTURE.md avec les schémas de signal par moteur, les points de réinjection et de détection, les stratégies de stabilité, de latence et de changement de mode sans clic.
3. Un fichier docs/SPEC.md avec les paramètres, unités, plages, valeurs initiales, lois, automation, rappel de session et les six réglages d’écoute commentés.
4. Un fichier docs/BACKLOG.md avec les prototypes sonores prioritaires et les critères de validation. Inclus les essais à volume égal, en mono, à feedback extrême suivi de silence, sous automation rapide, à plusieurs fréquences et tailles de bloc, ainsi que la comparaison du ducking avec Confine.

Sépare les décisions acquises des hypothèses à écouter. Termine par une recommandation courte sur les choix qui changent réellement le son ou l’ergonomie. **Arrête cette première mission après la conception et la vérification de la maquette, avant l’implémentation du plugin.**

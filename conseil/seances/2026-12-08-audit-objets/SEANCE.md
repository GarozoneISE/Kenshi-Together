# Séance du 2026-12-08 : objets perdus ou doublés, et autres bugs

*Compte rendu pour l'utilisateur. Le détail (cause, preuve, correctif, garde de chaque défaut) est dans `projet.md` ; les avis des neuf sièges sont dans `positions/`. Personne n'a compilé, testé ni joué quoi que ce soit pour cet audit : tout vient de la lecture du code et du journal de l'hôte. Le journal de l'ami de ce jour manque.*

## La demande
Tu pensais les disparitions d'objets réglées. Tu as demandé un vrai tour de toutes les façons dont un objet peut disparaître ou se doubler entre les deux jeux, pour les trouver avant les joueurs, plus les autres bugs probables.

## Ce que le conseil a trouvé
**73 défauts** : **33 graves** (un objet ou une personne peut disparaître ou se doubler), **28 moyens** (geste impossible, écrans différents, ou perte impossible à prouver), **12 gênes**.

Les 10 plus graves, en mots de joueur :
1. Tu prends 10 viandes dans le coffre de ton ami, tu en vois 6 : les 4 ont disparu **après** être arrivées dans ton sac, et on ne sait pas encore pourquoi (D01, vu aujourd'hui).
2. Tu prends une viande sur une pile chez ton ami : elle reste 10 secondes nulle part, ni dans le coffre ni dans ton sac ; si tu recliques, risque de double ou de perte (D02, vu 15 fois).
3. Tu achètes ou ranges dans un coffre de ville et tu pars vite : au retour, les objets pris sont revenus ou ceux déposés ont disparu (D03, vu des centaines de fois, part réelle due aux joueurs pas encore mesurée).
4. Ton ami vend au marchand chez toi : la vente est notée au mauvais endroit, le comptoir peut revenir vide au rechargement (D04, vu).
5. Des bandits tués reviennent vivants une heure et demie plus tard, avec leur équipement, donc du butin en double (D05, vu).
6. Une zone sauvée « vide » par un jeu écrase la bonne sauvegarde : la mine prise redevient à personne, le travail est perdu (D06, vu).
7. Tu donnes 3 viandes au feu de camp de ton ami, chaque don est déclaré réussi en un dixième de seconde, mais il n'en arrive que 2 (D07, vu ; la cuisson peut expliquer une).
8. Tu vides vite un coffre de ton ami : certains retraits sont jetés sans être envoyés, l'objet peut se doubler ou se perdre (D08, vu).
9. Tu lâches des objets, tu reviens plus de 10 minutes après : ton ami les ramasse, mais le lien entre vos deux copies est oublié (D09, vu).
10. Vente refusée ou achat avec sac plein : l'objet finit au sol aux pieds, ramassable sans payer ; c'est sans doute tes « objets vendus qui réapparaissent au sol » (D10, lu dans le code).

Aussi vus aujourd'hui : les matériaux qui refusent d'entrer dans le stockage de ton ami (la cause est trouvée au bon endroit du code, il manque une ligne de mesure pour trancher) ; la posture accroupie qui ne passe pas ; la tâche perdue quand une zone est rebâtie vide.

## Pourquoi les pertes reviennent
Trois raisons communes, d'accord entre les sièges :
- **On dit « c'est bon » sur une réponse, pas sur un compte.** Chaque chemin (prise, don, vente, achat, remise) a sa propre façon de conclure, avec ses délais, et détruit sa copie de secours dès qu'on lui répond « oui », sans recompter ce qui est vraiment arrivé. Il y a sept couches de secours empilées et 99 endroits qui détruisent un objet directement. Chaque correction bouche un chemin, le suivant fuit.
- **Le journal se tait au mauvais moment.** Les lignes sont plafonnées, le milieu du fichier est coupé, la rotation a même effacé des preuves pendant l'audit. Une fausse cause est entrée au registre comme ça : on avait cru l'incident des 10 viandes réglé.
- **Les gardes n'ont jamais été vues échouer.** Les tests qui devaient protéger restaient verts pendant la perte. Un test qui n'a jamais été rouge ne prouve rien.

## Les lots de correction, dans l'ordre
*Personne ne touche au fichier des objets avant la fin du chantier en cours.*
- **Tout de suite, sans gêner le chantier en cours :**
  - A, un journal qui garde les preuves ;
  - B, un banc d'essai à deux jeux hors ligne, et voir rouge chaque garde existante ;
  - C, les bandits ressuscités et les personnes en double.
- **Après le chantier en cours, l'un après l'autre :**
  - D, **mesurer d'abord**, sans changer aucune règle : une ligne non plafonnée « demandés, posés, présents, perdus » par geste, et un guet sur le sac ; puis un essai à deux compté ;
  - E, les coffres de joueur (attente de 10 s, objet fantôme, don partiel) ;
  - F, les remises et les plantages ;
  - G, les boutiques et les coffres de ville ;
  - H, la file des mouvements et la production en double.
- **Ensuite :** I, les zones vides ; J, le serveur et le réseau ; K, la posture accroupie et le combat ; L, les prisonniers ; M, les bâtiments.

## Désaccords restants
1. **Les 10 viandes** : trois sièges suivent le registre (trois ajouts ratés, la correction en cours suffit). Trois autres disent que le journal montre les 10 viandes posées, puis 4 parties après : cause inconnue, pas question d'annoncer « réglé ». Le journal de l'hôte montre bien 10 arrivées notées.
2. **La viande du feu de camp** apparue puis disparue : une vieille copie du coffre posée trop tard, selon un siège ; un repas ou le rangement automatique du jeu, selon un autre ; d'autres pistes encore. Tous veulent mesurer d'abord.
3. **L'attente de 10 s** : le message attendu n'existe pas pour un coffre de joueur, selon un siège ; il part par une autre route et le serveur le perd, selon un autre. Gravité aussi disputée.
4. **Les matériaux refusés** : quatre explications ; une seule partie avec la ligne de mesure tranchera.
5. **Ce qui compte comme garde** : un test qui lit le code suffit-il, ou faut-il un test qui joue le geste ?

Le journal de ton ami de ce matin (vers 10 200 à 10 730 s, heure de l'hôte), s'il n'a pas encore relancé le jeu, tranche les désaccords 2 et 3.

## Questions de direction
1. **Maj + clic droit vers un sac porté reste ouvert pendant qu'on mesure ?** (Le conseil penche pour oui ; l'autre choix est un refus gris temporaire, que tu as dit ne pas vouloir.)
2. **Dans le doute après un plantage : un objet en double ou un objet perdu ?** Aujourd'hui le code choisit le double. Proposition : garder, mais compter et dire chaque cas.
3. **Une phrase en jeu, en français, quand un échange tombe mal** (refus, attente, partiel), ou seulement le journal ? Le conseil recommande la phrase.
4. **Verrouiller un coffre pendant que l'autre l'a ouvert ?** Recommandé : non, le premier arrivé gagne, le second est prévenu.
5. **Quand l'autre jeu charge (jusqu'à 90 s)** : refus tout de suite avec « l'autre jeu charge », ou attendre et faire le geste sans rien dire ?
6. **Exiger les mêmes mods des deux côtés** à la connexion ?
7. **Un gérant enlevé mais vivant** : son marchand revient-il ? Recommandé : non, seulement s'il est mort.
8. **Ton ami accepte-t-il un essai de 15 minutes et l'envoi de son journal** après chaque publication qui touche aux objets ?

## Décision
**RIEN N'EST APPLIQUÉ.** Aucun code n'a été touché. En attente de ton oui sur l'ordre des lots et de tes réponses aux questions ci-dessus.

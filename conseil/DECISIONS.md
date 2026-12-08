# Les décisions de l'utilisateur

*Elles priment sur toute recommandation du conseil. Une entrée par décision, datée, avec ses mots quand c'est possible. On les relit avant chaque séance.*

## 2026-12-06 : le nom et le dépôt
**Décision :** le fork s'appelle **Kenshi Together**. Le fichier du mod reste « Shared Wastelands.mod » pour que les sauvegardes continuent de marcher. Dépôt GitHub : GarozoneISE/Kenshi-Together (`main` pour les sources, `dist` pour les versions publiées).
Les rapports de bug passent par notre propre relais vers le Discord de l'utilisateur.

## 2026-12-06 : pas d'assistant en collaborateur
**Décision :** « je ne veux pas te voir en collaborateur ». Aucune ligne de co-auteur, aucune mention d'assistant dans les commits, les fichiers ou les réglages du dépôt ; commits au nom de l'utilisateur.
Les traces héritées de l'amont ont été retirées de l'historique le 2026-12-07. Avant de pousser une fusion de l'amont, revérifier les messages.

## 2026-12-07 : maj + clic droit partout
**Décision :** la prise clic droit du coffre de l'autre joueur vers un sac à dos marche (vue en jeu). L'utilisateur veut que maj + clic droit marche partout, y compris depuis le sac à dos, plutôt que des refus.
Le refus d'origine (d26c230) est dépassé.

## 2026-12-07 : les marchands dont le gérant est mort
**Décision :** règle non vanilla, approuvée : un groupe de marchands dont le gérant est mort est reconstruit en entier au passage de la ville (tous les 5 jours).
Précisée le 2026-12-08, voir plus bas.

## 2026-12-07 : bouton de verrou de cage
**Décision :** une fenêtre pour verrouiller ou déverrouiller la cage d'un coéquipier (cagebutton.cpp).

## 2026-12-07 : qui compile
**Décision :** les agents écrivent seulement ; le chef de projet compile, une compilation à la fois.

## 2026-12-08 : les marchands morts reviennent vite
**Décision :** un marchand mort revient environ **un jour de jeu** après sa mort, même si des joueurs sont en ville, tant qu'aucun joueur n'est dans la boutique ou juste devant.
Remplace le délai de 5 jours de la règle du 2026-12-07. Chantier en cours (towngen.cpp, gzrespawn.h).

## 2026-12-08 : maj + clic droit du sac vers le coffre de l'autre joueur
**Décision :** maj + clic droit depuis son sac à dos vers le coffre d'un autre joueur est permis.

## 2026-12-08 : les agents
**Décision :** agents Opus seulement, effort « high » au plus, jamais « max ».

## 2026-12-08 : le conseil
**Décision :** neuf sièges : Vision, Expérience, Technique, Preuve, Mémoire, Conservation des objets, Autorité et réseau, Monde persistant, Villes et PNJ (voir CONSEIL.md). Les trois premiers skills de siège : Conservation des objets, Autorité et réseau, Monde persistant.

## 2026-12-08 : audit des objets
**Décision :** une séance d'audit de toutes les pertes et duplications d'objets possibles, et d'autres bugs possibles. Ses mots : « j'veux que tu fasses sincèrement un tour de toutes les possibilités ».

## 2026-12-08 : réponses aux questions de la séance d'audit
- Maj + clic droit vers et depuis un sac porté **reste ouvert**, surveillé et compté, pendant qu'on cherche la cause.
- Dans le doute après un plantage ou un chargement : **un objet en double** plutôt qu'un objet perdu ; chaque cas compté et écrit au journal.
- **Une phrase courte en jeu**, en français, quand un échange tombe mal (refus, attente longue, partiel, objet rendu).
- Quand l'autre jeu charge : **refus immédiat avec un message** (« l'autre jeu charge, réessaie dans un instant »).
- Coffre ou comptoir ouvert par les deux : **premier arrivé gagne**, pas de verrou ; le second geste annulé avec une phrase.
- Mods différents à la connexion : **avertissement fort**, pas de refus.
- Patron de boutique enlevé ou vendu mais vivant : **son marchand ne revient pas** ; la règle du retour ne vaut que pour une mort.
- Lots A, B et C du conseil : **lancés**.
- Remboursement : 60 viandes séchées et 55 livres perdus, donnés sur les persos de l'utilisateur (pas sur Yosuke, le perso de l'ami).

## 2026-12-08 (soir)
- Vente d'animaux aux marchands qui en vendent (règle non vanilla) : **oui**. Prix de base : « la moitié du prix, à l'âge + stats » (moitié du prix d'achat chez ce marchand, modulée par l'âge et les stats de l'animal). Le détail de la formule passe par le conseil si besoin, avec mesure avant/après.
- Vente d'animaux, réponses du 2026-12-08 : le marchand **paie toujours** (sa caisse ne bouge pas) ; revendre un animal élevé avec bénéfice : **on laisse faire** ; une espèce que ce marchand ne vend pas : **refusée**. L'animal vendu : « voit pour les deux, préférence pour le stock » (rejoint le stock du marchand, rachetable), coûts et risques à étudier avant de trancher.
- Vente d'animaux : si le stock n'est pas faisable sans risque (lot B0), **disparition** sans revenir vers lui ; si stock, **plafond par espèce** = maximum normal du marchand.
- Donner un perso à l'autre joueur : le bouton GIVE existant (T-1135) suffit ; essai en jeu à faire.

## Règles permanentes (des instructions de l'utilisateur)
- Parité avec Kenshi solo par défaut ; toute règle non vanilla demande son accord.
- Aucun prix, aucune fréquence ni règle d'économie ne change sans mesure avant/après et sans son accord.
- On ne détruit jamais une sauvegarde, un monde ou un fichier de travail. Aucun mot de passe.
- Publication et `git push` : seulement avec son accord.

## Encore ouvert
- Le pillage d'un sac posé au sol reste refusé (il faut d'abord le ramasser) : à revoir si l'utilisateur veut que ça marche aussi.
- Les sujets qui attendent un rapport de l'ami (voir CARTE.md, section 6).

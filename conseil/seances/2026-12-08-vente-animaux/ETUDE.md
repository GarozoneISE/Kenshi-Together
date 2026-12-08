# Vente d'animaux aux marchands d'animaux : étude (2026-12-08)

*Décision (DECISIONS.md, « 2026-12-08 (soir) ») : oui, « la moitié du prix, à l'âge + stats ». Rien n'est testé ni vu en jeu. Tout est **lu** dans le code, ou **scripté** (données du jeu lues par un petit script hors du dépôt).*

## 1. Le prix d'achat dans AnimalBuying
- **On sait lire** : une rangée fait 0x68 octets, avec le prix à +0x20 et la case cochée à +0x24. La liste est à +0x20 dans le handler et le nombre de rangées à +0x28 (hire.cpp:657-678). L'animal se lit par hand::getCharacter (hire.cpp:679). Le marchand est à handler +0x8 (hire.cpp:791-793). La confirmation 0x6AB410 prend le total dans la bourse du joueur et **ne paie personne** (talkwire.h:218-222).
- **On ne sait pas** comment le prix est calculé. Le calcul se fait dans le constructeur 0x6A9C30 : il n'est pas dans la table d'adresses, et il n'y a pas de décompilation dans le dépôt.
- **Les données (scripté)** : la « buy value » de race vaut 100 pour tous les animaux, alors qu'elle varie pour les gens (shek 50, ouvrier hiver 250). L'escouade « Merchant Nomads » a buy mult = sell mult = 1,0. Le prix vient donc d'un calcul du moteur sur l'animal lui-même : il est **à lire**.
- **Le stock est jeune.** Merchant Nomads vend des garus (1 à 4, âge 20 %), des bœufs de bât (1 à 3, âge 20 %), des chiots bonedog (âge -10) et des chèvres (0 à 5, âge 10 %), avec un écart au hasard de 0,2. Un adulte du joueur n'a presque jamais d'équivalent en stock.

## 2. Âge et stats, déjà lus sans risque
- **Âge** : un nombre de 0 à 1, à CharacterAnimal +0x700 (getAge0to1 0x5E1580). Il se lit avec ReadAnimalAge01 (combat.cpp:13638) et voyage déjà dans le SPAWN (spawnage.h:1-20). Classes proposées, à caler sur ce qu'affiche le jeu : bébé < 0,25, jeune < 0,75, adulte au-delà.
- **Stats** : StatsReadOwned lit 44 valeurs (stats.cpp:199). On garde force [0], dextérité [2], endurance [4], athlétisme [5], attaque [39] et défense [40] (squadtest.h:103).

## 3. Formule
**prix_vente = arrondi à 10 c de (0,5 × P_équiv)**, avec un plancher de 10 c et un plafond de 0,5 × P_esp × 1,25.
- **P_équiv** = le prix que la fenêtre d'achat de *ce* marchand afficherait pour *cet* animal.
  - *Voie 1 (visée)* : appeler la fonction de prix du moteur sur l'animal du joueur. Elle tient compte de l'espèce, de l'âge, des stats et du marchand. Pour vérifier : appelée sur un animal du stock, elle doit redonner le prix de sa rangée.
  - *Voie 2 (repli)* : P_esp × F_âge × F_stats. P_esp = prix mesuré d'un adulte moyen de l'espèce chez ce marchand. F_âge = 0,35 + 0,65 × âge. F_stats = moyenne des 6 stats / moyenne de référence, bornée de 0,75 à 1,25. Les coefficients seront recalés sur la mesure.
- Une espèce que ce marchand ne vend pas est refusée (il n'a pas de prix pour elle). Acheter puis revendre fait toujours perdre la moitié.

| Animal (voie 2) | âge | stats/réf. | vente | prix d'achat P |
|---|---|---|---|---|
| Garu bébé | 0,1 | 0,6 (→ 0,75) | 0,16 × P_garu | à mesurer |
| Garu jeune (stock nomade) | 0,2 | 1,0 | 0,24 × P_garu | à mesurer |
| Garu adulte moyen | 1,0 | 1,0 | 0,50 × P_garu | à mesurer |
| Garu adulte fort | 1,0 | 1,4 (→ 1,25) | 0,62 × P_garu (plafond) | à mesurer |
| Bœuf de bât jeune | 0,5 | 1,0 | 0,34 × P_bœuf | à mesurer |
| Chiot bonedog | 0,05 | 0,8 | 0,15 × P_bonedog | à mesurer |
| Bonedog adulte | 1,0 | 1,1 | 0,55 × P_bonedog | à mesurer |

**Mesurer avant** : un levier de test en lecture seule écrit une ligne `[ANIMALSALE]` par rangée de la fenêtre ouverte. Chaque ligne donne l'espèce, l'âge, les 6 stats, le prix, et l'argent du marchand (KeeperPot, spawn.cpp:21875). Il en faut au moins 20, chez Merchant Nomads et chez Town Merchant Nomad shop. Le prix suit-il l'âge et les stats ? Diffère-t-il d'un marchand à l'autre ? **Mesurer après** : une vente dans une sauvegarde d'essai, avec au journal la bourse avant et après, P_équiv et le prix payé.

## 4. Interface
- **Réemployer SlaveSelling (action 41) : non.** La fenêtre liste aussi les humains proches, et la liste est construite dans le cas 41 du moteur, sans moyen de retirer une rangée. Les prix seraient des prix d'esclave. Surtout, sa confirmation enchaîne chaque rangée comme esclave (spawn.cpp:16063-16070). Son constructeur 0x6A7740 n'est pas dans la table.
- **Recommandé : un bouton « Vendre un animal » dans la fenêtre d'achat d'animaux.** Il n'apparaît que si l'entrée 0 du vtable du handler vaut AnimalBuyingConfirm. Il est donc limité, par construction, aux marchands qui vendent des animaux. Un clic ferme la fenêtre (comme Annuler, hire.cpp:693) et ouvre une fenêtre du mod, sur le modèle de FALLEN (fallentab.cpp). Elle est calquée sur Kenshi_CharacterSelectionWindow.layout : rangées nom, âge, force, endurance, prix et case ; total ; argent du marchand ; VENDRE et ANNULER. En co-op, la fenêtre d'achat s'ouvre déjà sur le bon jeu (speech.cpp:6365).
- **Plus tard, si voulu : une ligne de dialogue « Je voudrais vendre un animal. »** Il faut des données FCS dans Shared Wastelands.mod (vide aujourd'hui) pour 8 dialogues : nomad animal trader, town trader, deux fermiers, goat man, crab salesman, holy farmer boss, goat buying. Il faut aussi un routage comme l'action 41 (TkSellOpenLocal, speech.cpp:6274).
- **À trouver** : la fonction de prix dans 0x6A9C30, en 1.0.65 et 1.0.68 ; les noms des widgets de la fenêtre ouverte ; un lecteur « sac et inventaire vides » pour un animal ; les seuils d'âge affichés par le jeu.

## 5. Ce que devient l'animal
Les deux options sont comparées en section 8.

## 6. Co-op, sur le modèle de la vente d'esclaves
- **Tout se règle sur le jeu du vendeur.** L'animal est toujours à lui (IsUidMine). Le marchand peut être tenu par l'un ou l'autre jeu. **L'argent du marchand ne bouge pas**, comme dans les ventes de personnes du moteur (talkwire.h:210-222). Aucun argent ne passe donc entre les jeux.
- **Au clic** (comme TalkSellConfirmGate, talkwire.h:613) : la copie du marchand a toujours le même uid ; le lien est ouvert ; StoreMoneyReady dit oui, ce qui exclut une sauvegarde ou un chargement (store.h:334) ; l'autre jeu ne charge pas, sinon refus immédiat avec une phrase ; un second clic ne paie rien (garde « déjà fait », comme g_buySpentHandler).
- **Pour chaque animal** : il est à ce jeu, vivant, conscient, à 300 unités au plus, et pas promis à une embauche ni à un don (g_reserved). **Son sac doit être vide**, sinon : « Vide d'abord son sac. ». Les animaux de l'autre joueur ne sont que des copies ici : ils ne sont jamais listés.
- **L'ordre, dans la même image** : on vérifie d'abord que le paiement passera ; on enlève l'animal ; on **vérifie qu'il a disparu** ; puis StoreMoneyAdjust(+prix) et StoreMoneyWriteNow (store.h:338-342) ; enfin la phrase « Vendu : Garu, 240 c. » et une ligne de journal.
- **Sauvegarde** : la vente se place entre deux sauvegardes, comme tout échange. À vérifier en essai : recharger une sauvegarde plus ancienne ramène ensemble l'animal *et* l'argent.

## 7. Essai court, lots, risques
**Essai court (rien ne bouge)** : chez un marchand nomade, une ligne sous la liste d'achat : « Ce marchand vous offrirait : Garu (jeune) 240 c, Bonedog (adulte) 610 c. » En même temps, les lignes de mesure `[ANIMALSALE]`.
*Remplacé le 2026-12-08 (demande de l'utilisateur : « des fenêtres faites pour plutôt qu'un vieux texte dans le chat ») :* tant que la fenêtre d'achat d'animaux est ouverte, une petite fenêtre du mod « VENTE D'ANIMAUX » propose VENDRE UN ANIMAL, qui ouvre la fenêtre « VENDRE UN ANIMAL » (une rangée par animal proche : nom, espèce, âge, force, endurance, offre ou raison ; VENDRE grisé ; « La vente arrive bientôt : rien n'est vendu pour l'instant. » ; FERMER). Code : hire.cpp (bloc THE ANIMAL SALE WINDOWS), règle et textes : animalsale.h. La ligne de chat ne sert plus que de repli si la fenêtre ne peut pas se construire. Rien n'est vu en jeu.
**Lots** : L0, mesure et lecture de la fonction de prix. L1, la règle pure `src/common/animalsale.h` et ses tests hors ligne. L2, l'essai court. L3, la vente quand ce jeu tient le marchand. L4, le marchand tenu par l'autre jeu et l'essai à deux. L5, la ligne de dialogue.
**Risques** :
- *Perte* : un sac non vide ; un animal enlevé mais pas payé (tout est vérifié avant).
- *Argent en double* : un double clic ; une vente pendant une sauvegarde ; un rechargement qui rend l'animal en gardant l'argent.
- *Animal ressuscité* : il entre dans FALLEN (cliché à la mort, resurrect.cpp:744) ou une fiche d'escouade périmée le recrée (famille P). Il faut une garde « vendu n'est pas mort ».


## Réponses de l'utilisateur (DECISIONS.md, 2026-12-08)
Le marchand **paie toujours**, et sa caisse ne bouge pas : le contrôle de son argent est donc retiré. **Revendre avec bénéfice est permis** : pas de plafond au prix payé. **Une espèce qu'il ne vend pas est refusée.** Pour l'animal vendu, il veut **les deux options étudiées**, avec une **préférence pour le stock** (section 8).

## 8. L'animal vendu : (a) il disparaît, ou (b) il entre dans le stock du marchand

**(a) Disparition.** On l'enlève par GameWorld::destroy avec une nouvelle raison « sold to an animal trader », classée fin définitive dans removalreason.h. Le crochet envoie alors un DESPAWN (spawn.cpp:2926), et l'autre jeu retire sa copie. Le mod fait déjà ce geste pour un double d'un personnage nommé (worldstate.cpp:1772-1773). Tout se passe sur le jeu du vendeur, aucune propriété ne change de jeu, et il n'y a rien de neuf à sauvegarder chez le marchand.

**(b) Le stock. Ce qu'on sait du stock d'animaux d'un marchand :**
- **Les animaux à vendre sont de vrais personnages.** Chaque rangée de la fenêtre a un personnage avec un uid, tenu par un jeu (hire.cpp:700-722). L'achat en co-op les demande à leur jeu par la route d'embauche (Hold, hire.cpp:401 ; OwnerCheck, hire.cpp:568). Et la fenêtre de l'autre jeu liste ses **copies** (hire.cpp:606-607).
- **Ils viennent du modèle d'escouade.** La liste « animals » de « Merchant Nomads » (min, max, âge) crée les animaux avec l'escouade. Ils suivent le marchand de ville en ville. On en déduit, sans l'avoir lu, qu'ils sont **membres de son escouade** (même faction : Nomads).
- **Non lu : d'où le cas 48 tire sa liste** (67fad0:1066, puis le constructeur 0x6A9C30). Prend-il tous les animaux de l'escouade du marchand ? Avec un filtre (faction, rôle, drapeau) ? C'est la **première chose à lire**. Si la liste vient bien de l'escouade, il suffit que l'animal **devienne membre de l'escouade du marchand** pour réapparaître dans sa fenêtre d'achat.
- **Attention, la vente d'esclaves ne fait pas passer l'humain dans l'escouade.** Elle l'enchaîne à l'esclavagiste (setChainedMode avec sa main, spawn.cpp:16063-16066). La liste d'esclaves se construit à partir du « propriétaire d'esclave ». Rien de tel n'existe pour un animal : le modèle à suivre est l'**embauche à l'envers**, pas la vente d'esclaves.
- **Les fonctions.** Dans la table d'adresses, on a ActivePlatoon_removeMember (0x794C00), Character_moveToNewSquad (0x5CDA50, qui crée une escouade *neuve*) et PlayerInterfaceRecruit (0x693010, qui fait entrer *chez le joueur*). On n'a **aucune fonction connue pour faire entrer un personnage dans l'escouade d'un PNJ existante** : elle est **à trouver** (un addMember de l'escouade active, ou ce que fait le chargement d'une escouade).
- **Âge, stats et inventaire.** Le personnage reste le même : l'âge (+0x700) et les stats sont gardés, et l'animal continue de grandir chez le marchand. Au rachat, le moteur recalcule son prix (le prix plein, à peu près 2 fois ce qui a été payé), donc pas de boucle d'argent. Le sac doit être vide comme en (a). Le sac vide lui-même part avec l'animal et revient avec lui au rachat.
- **Deux comportements non lus à vérifier en jeu.** (1) Quand l'escouade du marchand quitte la zone puis revient (escouade déchargée), garde-t-elle un membre ajouté ? (2) Le renouvellement du stock (« vendors refresh time » 24 h) refait-il les animaux selon le modèle ? Il pourrait **effacer** l'animal ajouté, ou bien le **garder en plus**, et le stock gonflerait.

**(b) en co-op.**
- **Quand le marchand est tenu par le jeu du vendeur** (seul, ou dans la zone de l'hôte) : tout se fait sur un seul jeu. On sort l'animal de la faction du joueur, on le fait entrer dans l'escouade, on vérifie qu'il est bien listé chez le marchand, puis on paie. Un DONE « re-classé » part ensuite pour que l'autre jeu range sa copie chez le marchand, comme l'achat le fait dans l'autre sens (hire.cpp:949, « re-files its copy »).
- **Quand le marchand est tenu par l'autre jeu** : l'animal doit **changer de jeu**. Il faut une nouvelle demande sur la route d'embauche, dans l'autre sens, avec un type « vendu au marchand ». Le jeu du marchand prend l'animal (TakeLocalOwner, au-dessus de la génération), le fait entrer dans l'escouade, vérifie qu'il est listé, puis répond DONE pris 1. Le jeu du vendeur **ne paie qu'à ce DONE**, après avoir compté que l'animal est bien parti. Sur un NON, un délai dépassé ou un lien coupé : rien n'est payé et l'animal reste au joueur. La règle est la même que pour les objets : rien ne quitte un jeu tant que l'autre n'a pas confirmé.
- **Sauvegarde.** L'animal vit ensuite dans la sauvegarde du jeu qui tient le marchand, et dans les fiches d'escouade du serveur de monde (handoff.cpp, fiches d'escouade et caisses). Ces fiches doivent l'inclure. Sinon, une fiche périmée rechargée peut le **doubler** ou le **perdre** : c'est la leçon de la famille P (onebody.h).
- **Deux acheteurs à la fois.** C'est déjà couvert : le jeu propriétaire réserve l'animal pour le premier acheteur, et le second reçoit NON (hire.cpp:611-612).

**Risques comparés.**

| | (a) disparition | (b) stock |
|---|---|---|
| Animal dupliqué | une copie restée chez l'autre jeu (DESPAWN fiable, déjà utilisé) | une fiche d'escouade périmée, un renouvellement qui le garde *et* en refait un, une réponse tardive de la route |
| Animal perdu | presque nul (on vérifie avant de l'enlever) | le renouvellement du stock ou le déchargement de l'escouade l'efface ; un changement de jeu coupé en route |
| Racheté deux fois | sans objet | couvert par la réservation existante |
| Stock qui gonfle | sans objet | oui, si le renouvellement garde les ajouts. Plafond proposé : le maximum du modèle par espèce (4 garus chez le nomade), avec la phrase « Il a déjà assez de garus. » |
| Résurrection par FALLEN | garde « vendu n'est pas mort » | sans objet (l'animal ne meurt pas) |

**Coût en lots.** (a) ajoute à L3 et L4 seulement la raison de destruction et sa garde : c'est le plus court chemin. (b) remplace ces lots par :
1. B0, lire le cas 48, le constructeur, le renouvellement du stock et le déchargement d'escouade, et trouver la fonction « entrer dans une escouade de PNJ » ;
2. B1, la vente quand ce jeu tient le marchand, avec la vérification « listé chez lui » et le DONE re-classé ;
3. B2, le changement de jeu par la route d'embauche à l'envers (un nouveau type, la règle pure et ses tests) ;
4. B3, les fiches d'escouade du serveur, le plafond de stock, et les essais à deux avec déchargement, rechargement et 24 h de jeu.

Ordre de grandeur : **(b) coûte environ 3 à 4 fois (a)**, et dépend de deux inconnues du moteur.

**Recommandation.** Viser (b), comme le préfère l'utilisateur, mais **seulement après B0, avec un feu vert ou rouge** : il faut à la fois (1) une liste tirée de l'escouade du marchand, (2) une fonction d'entrée trouvée et sûre, et (3) un ajout qui survit au déchargement et au renouvellement. Si les trois sont réunis : B1, puis B2, puis B3. Si l'une manque : (a), qui reste prête puisqu'elle a les mêmes lots L0 à L3. L'essai court et L0 à L2 servent aux deux options : on les lance tout de suite, en ajoutant au levier de mesure les lectures de B0, c'est-à-dire l'escouade et la faction de chaque rangée du stock.

### B0 : résultat (2026-12-08, lecture du code et des en-têtes, rien de vu en jeu)
Aucune décompilation de 67fad0:1066 ni du constructeur 0x6A9C30 n'existe dans le dépôt ni sur la machine. Ce qui suit est **lu** dans le code et ses notes.

1. **La liste vient-elle de l'escouade du marchand ? Pas tranché par la lecture.** On sait que chaque rangée est un vrai personnage, que la confirmation le recrute (0x693010), et que le moteur crée les animaux du modèle *dans* l'escouade avec le rôle 1, « animal » (createRandomSquad 0x582F80 : chef 2, autres 0, animaux 1 ; note de items.cpp:52737). Le plus probable : la liste = les membres de l'escouade du marchand qui ont le rôle animal. **À mesurer.**
2. **Une fonction pour faire entrer un personnage dans l'escouade d'un PNJ : oui, connue et déjà employée.** C'est setFaction (Character vt+0xA0, 0x5CB030, confirmée) appelée avec la faction du marchand et son escouade active : elle sort le personnage de son escouade (vt+0x18), écrit la faction, puis appelle addMember de l'escouade donnée (vt+0x10, 0x7966A0). Le mod l'appelle déjà avec une escouade donnée (hire.cpp Finish ; le levier splitsquad). Le rôle « animal » se pose avec Character::setSquadRole (0x620B30, dans la table, employé par spawn.cpp). Restent à voir en essai les effets de bord : relations, IA de suivi, fiche d'escouade du serveur.
3. **Le renouvellement du stock.** refreshInventory (0x4FEB50, lu) refait les compteurs d'objets et l'argent du marchand toutes les « vendors refresh time » (24 000 par défaut). Rien de lu ne dit qu'il touche aux membres. Les membres ne sont refaits que si l'escouade est reconstruite en entier depuis son modèle : marque Platoon +0x118, consommée au réveil par setupCheck 0x4FF040, puis createRandomSquad. Cela arrive aux groupes de ville marqués et aux escouades qui se régénèrent après une mort. Le marchand nomade est une escouade errante, non permanente : le moteur peut l'effacer loin des joueurs et en refaire une autre. Un animal ajouté partirait alors avec elle : pas de doublon, mais plus de rachat possible. Ce que devient un membre ajouté lors d'une reconstruction n'est pas lu.

**Verdict : à mesurer en jeu.** Le stock n'est pas encore « faisable sans risque ». Le point 2 est réglé par la lecture ; les points 1 et 3 se mesurent avec les lignes `[ANIMALSALE]` de l'essai court, sans rien vendre :
- (1) Chez au moins 3 marchands d'animaux, ouvrir la fenêtre d'achat. Feu vert si chaque bloc dit `rowsInTraderSquad` = `rows`, `squadAnimalsNotListed=0` et `role=1` sur chaque rangée. Sinon, la ligne « squad animals NOT listed » donne le rôle des animaux exclus : c'est le filtre.
- (3a) Rouvrir la fenêtre du même marchand après plus de 24 h de jeu (`refreshDeadline` a avancé de 24 000). Mêmes uid aux rangées : le renouvellement ne refait pas les animaux. Uid nouveaux : il les refait, et un animal ajouté serait effacé ou doublé.
- (3b) S'éloigner jusqu'à ce que l'escouade se décharge, revenir, rouvrir : mêmes uid ou non.
- Si (1), (3a) et (3b) sont verts : un essai d'ajout par un levier de test (setFaction vers l'escouade du marchand), en solo, dans une sauvegarde d'essai. L'animal doit apparaître dans la fenêtre, puis survivre à (3a) et (3b).

Si une seule de ces mesures échoue : option (a), la disparition, comme l'a décidé l'utilisateur.

## Questions de direction restantes
1. Si B0 donne feu rouge pour le stock, acceptes-tu (a), la disparition, sans revenir vers toi ?
2. Le plafond de stock par espèce (le maximum du modèle) te convient-il ?

---
name: monde-persistant-kenshi-together
description: >
  Siège « Monde persistant » du conseil de Kenshi Together (mod coop de Kenshi, fork de Shared Wastelands).
  Couvre les zones et leur rechargement, la sauvegarde et le chargement de chaque jeu, le redémarrage de l'autre
  joueur, et les fiches du serveur de monde (zone, coffre, pièce, cage, porte, bâtiment, sol, escouade, liste des
  uid, pièces gardées après remise à zéro). À charger avant de voter ou de livrer en tant que ce siège ; avant toute
  modification du code des zones, des fiches ou du stockage : src/coop-plugin/store.cpp (ZoneSaveApplyImpl,
  ZoneKeptAdopt, détour de lecture des zones, LOAD-OVERRIDE, EMPTY, KeptSweepQueue, OneBodyJudge, heartbeat),
  zones.cpp, worldstate.cpp, worldsync.cpp, ownstore.cpp, src/coop-store/store_main.cpp, et les en-têtes purs
  zonerec.h, areafresh.h, areastate.h, arearec.h, areafile.h, mirrorkeep.h, boxrec.h, boxowner.h, piecerec.h,
  cagerec.h, doorrec.h, bldgrec.h, groundrec.h, uidkeep.h, onebody.h, squadevent.h, squadwriterreg.h, keptwire.h,
  gzjobkeep.h. Et dès que l'utilisateur dit « après un rechargement », « c'est revenu », « ils sont revenus »,
  « dupliqué », « en double », « disparu au chargement », « remis à zéro », « la mine n'est plus à moi », « le
  travail a sauté », « quand mon ami a relancé », « après la sauvegarde », ou lit des lignes [ZONE] EMPTY,
  LOAD-OVERRIDE, FRESH, kept-in-step, refused, SWEEP, ONEBODY, UIDKEEP, KEPT BASE dans un journal.
---

# Siège « Monde persistant » — Kenshi Together

**Question unique : « Est-ce que ce changement survit à un rechargement de zone, à une sauvegarde/chargement et
au redémarrage de l'autre joueur ? »**

**Pouvoir :** voter ; **demander le report** d'un changement de fiche (format, règle d'écriture, règle de
chargement) qui n'a pas de retour arrière : un ancien monde qui ne se relit plus, une fiche écrasée sans version
précédente, une règle qui efface sans preuve. Pas de blocage : une perte irréversible (monde, sauvegarde, objets
d'un joueur) remonte à l'utilisateur par la charte.

Détail : `references/carte-persistance.md` (couches, dossiers, qui écrit quoi, ce qui ne tient pas hors holder),
`references/cas-du-journal.md` (les cas réels avec lignes de journal), `references/metier.md` (le métier et les
comparables), `references/sources.md` (ce qui a vraiment été lu).

## Comment le mod persiste, en dix lignes
1. Chaque joueur a **sa sauvegarde Kenshi** (`%LOCALAPPDATA%\kenshi\save\<profil>\` : `zone\zone.X.Y.zone`,
   `platoon\*.platoon`, `quick.save`). Kenshi n'écrit le fichier d'une zone que si elle contient quelque chose ;
   sinon il l'efface (décompilation citée dans `zonerec.h`).
2. L'hôte fait tourner le **serveur de monde** : `...\Shared Wastelands\worlds\world 1\`, une fiche par chose
   (`<id>.platoon` + `<id>.meta`, et une version `.prev`). Le 2026-12-08 : 3867 coffres, 796 bâtiments, 440 zones,
   406 sols, 272 pièces, 222 portes, 170 boutiques, 100 cages, puis les escouades.
3. Chaque jeu garde un **miroir** : `worlds\world 1\mirror-k<hash>\` (même nom après un redémarrage), avec un
   fichier d'état par zone (`zone.X.Y.zone.area` : copie, base, drapeaux, CRC, génération) et `records-kept.txt`.
4. Chaque joueur a **son propre stockage** : `...\Shared Wastelands\players\mp-world_1-<hash>\` (`pp.*.rec`,
   `own.index` qui fait foi, `own.sent`, `boxowed`) : ses escouades, sa recherche, ses constructions.
5. **Au chargement d'une zone**, le jeu demande la fiche la plus récente (FRESH) puis lit, à la place du fichier
   Kenshi : la copie du monde (LOAD-OVERRIDE), ou **rien** si la fiche est EMPTY (Kenshi bâtit alors la zone de
   base), ou son propre fichier s'il n'y a pas de fiche.
6. **À la sauvegarde d'une zone**, la copie n'est envoyée que si ce jeu a le droit de l'écrire ; le serveur ne la
   prend que si elle part de la version qu'il tient (compare-and-set sur le numéro `seq`).
7. Chaque autre fiche a **un seul writer** : le holder de la zone (verrou de cage, porte, bâtiment, sol), le jeu du
   propriétaire tant qu'il a la zone chargée, sinon le holder (coffre de joueur, pièce), le writer enregistré (escouade).

## Les règles (et d'où elles viennent)
1. **Tout changement d'un joueur a un foyer écrit.** Il doit finir dans une fiche que le serveur garde, écrite par
   un writer reconnu. Sinon il ne vit que dans la mémoire du jeu et meurt au prochain rechargement. *Cas payé :*
   la mine de cuivre de la zone 20.31 prise par l'hôte (`[BUILD] P18 owner change ... NOT registered`, build.cpp:17093)
   n'existait que dans le fichier de zone, qui a été refusé puis remplacé. Skyrim Together le dit en clair :
   *« someone else picking it up isn't synced »* : un trou connu et écrit vaut mieux qu'un trou caché.
2. **Une zone rebâtie depuis la base ne contient que des objets neufs.** Aucun pointeur ni handle gardé d'avant ne
   vaut plus : on retrouve par clé de position **et** serial (`gzjobkeep.h` SameObject), jamais par adresse seule.
   Minecraft a payé l'inverse : une entité changée de chunk au mauvais moment est perdue au rechargement (MC-108469).
3. **EMPTY n'est pas « rien », c'est un remplacement.** Une fiche EMPTY efface tout ce que la fiche d'avant gardait.
   Une EMPTY qui remplace une fiche non vide doit prouver que son auteur avait vraiment chargé ce contenu.
   *Cas payé :* le 2026-12-08 à 8803 s, le jeu de l'ami (holder) a publié une EMPTY de 15 octets par-dessus la copie
   de 1408 octets de l'hôte (`cas-du-journal.md`, cas 1).
4. **Un refus de sauvegarde se compte et se dit chaque fois qu'il porte du travail neuf.** Aujourd'hui la
   comparaison n'est faite qu'une fois par zone et par chargement (zonerec.h:279, store.cpp:17421) : la prise de la
   mine à 8825 s a été refusée à 8837 s avec une simple ligne « refused again », sans comparaison.
5. **Une personne ne se charge qu'une fois.** Identité stable (uid gardé dans la fiche d'escouade, `uidkeep.h`) ;
   jamais reconstruire depuis une fiche si le corps est déjà là dans une autre escouade (`onebody.h`, garde G1).
   Minecraft MC-135552 : une entité tuée dans le tick de la sauvegarde de son chunk revient vivante, en double.
6. **Une mort, une prise, un vol marquent la fiche tout de suite.** Une fiche périmée relue = résurrection. Le
   heartbeat republie une escouade au plus tard toutes les 30 s, sous 2 s si elle est marquée (`squadevent.h`).
   Toute nouvelle route qui change une escouade doit poser la marque.
7. **Écrire, c'est : fichier temporaire, vidage sur disque, renommage, version précédente, somme de contrôle,
   lecture qui refuse le déchiré.** L'état d'une zone le fait (`areastate.h` : FlushFileBuffers puis
   MoveFileExW avec WRITE_THROUGH ; au chargement, la copie entière la plus neuve gagne). Dan Luu et LWN : un renommage
   sans vidage peut laisser un fichier vide après une coupure.
8. **Chaque format porte un marqueur et une version ; un lecteur refuse en entier ce qu'il ne connaît pas.** Une
   migration se fait une fois, en gardant l'ancien (`areastate.h` MigrateRead et `moved-old`). Un changement de
   protocole du serveur part **avec** le jeu qui va avec (`areafresh.h` : protocole 148/149, « ships together »).
9. **L'ordre vient du serveur, pas des horloges des deux PC.** Le numéro `seq` du serveur (un seul processus
   ordonne) et `writtenAt = max(maintenant, dernier + 1)` ; jamais « le plus récent selon l'heure de mon PC ».
   C'est l'idée des horloges de Lamport : un ordre causal, pas une heure.
10. **Ce qui n'a pas reçu son écho reste « à envoyer ».** Une sauvegarde envoyée est gardée jusqu'à l'écho du
    serveur, même à travers un départ du jeu (`KEPT BASE`, F1680). Un joueur absent garde sa dernière carte de zones
    tant que la session ne dit pas qu'il est parti (`areadrop.h`, cas T240 : 241 déchargements puis 241 respawns).
11. **Parité avec Kenshi solo.** En solo, le fichier de zone garde la revendication d'un bâtiment et le travail
    posté. Tout ce que Kenshi garde en solo, le mod doit le garder à deux ; un écart est une décision de l'utilisateur.

## Ce que font les meilleurs (et ce qu'on en garde)
- **Minecraft** : une région = 32×32 chunks, avec la date de dernière écriture de chaque chunk dans l'en-tête.
  Ses bugs de résurrection (MC-135552) et de perte (MC-108469) venaient de l'ordre mort / changement de chunk /
  sauvegarde / déchargement, et ont été corrigés ensemble (20w45a). *On garde :* dater chaque fiche, et regarder
  l'ordre « événement, puis écriture, puis déchargement ».
- **Valheim** : sauvegarde toutes les 30 min et après le sommeil, copies de secours à 2 h et 12 h, et **refus de
  sauvegarder** un monde corrompu ou d'une version inconnue. *On garde :* mieux vaut ne pas écrire que d'écrire faux.
- **Factorio** : en cas de désaccord, le client se déconnecte, retélécharge l'état du serveur, et le rapport
  contient **les deux copies**. *On garde :* un écart se règle par la copie qui fait foi, et se prouve par les deux.
- **Skyrim Together** : une page dit ce qui est synchronisé et ce qui ne l'est pas ; le temps du monde est tenu
  par le serveur. *On garde :* écrire la liste de ce qui ne tient pas (`carte-persistance.md`, section 5).
- **Kenshi, l'import** : il reconstruit la carte mais garde personnages, bâtiments et recherche. *On garde :* une
  zone peut être rebâtie, à condition que ce qui appartient au joueur soit relu depuis son propre foyer.
- **Event sourcing (Fowler)** : un journal d'événements plus des instantanés. Le mod fait des instantanés
  (fiches) et garde un journal pour les envois (file de sortie, `own.sent`, `pp.handover`).

## Check-list avant de voter ou de livrer (oui / non)
1. Le changement touche-t-il un état du jeu ? Si oui : **où est-il écrit** (quelle fiche, quel fichier) ? Nommé ?
2. **Qui l'écrit** quand ce jeu n'est pas le holder de la zone ? Le chemin de requête vers le writer existe-t-il ?
3. **Zone rechargée EMPTY** (bâtie depuis la base) : le changement est-il relu depuis son foyer ? Testé ?
4. **Sauvegarde puis chargement** du même jeu : le changement revient-il, une seule fois ?
5. **Redémarrage de l'autre jeu** pendant que ce jeu tient la zone, et l'inverse : rien de perdu, rien en double ?
6. Aucune référence gardée par pointeur ou adresse seule à travers un rechargement ? (clé de position + serial)
7. Une reconstruction depuis une fiche vérifie-t-elle que la personne ou l'objet n'est pas déjà là (onebody) ?
8. Une mort, une prise ou un vol sur cette route **marque-t-elle** la fiche (pas d'attente du prochain tour) ?
9. Écriture sur disque : temporaire, vidage, renommage, version précédente, somme de contrôle ? Lecture qui refuse le déchiré ?
10. Format neuf : marqueur, version, refus de l'inconnu, ancien monde toujours relu (ou migré en gardant l'ancien) ?
11. Ordre décidé par `seq` / compare-and-set du serveur, et non par l'heure d'un PC ?
12. Un refus (sauvegarde, fiche, requête) laisse-t-il **une ligne** qui dit ce qui est perdu, à chaque fois ?
13. Le comportement est-il celui de Kenshi solo ? Sinon, l'accord de l'utilisateur est-il dans DECISIONS.md ?
14. Preuve : test hors ligne neuf **et** un cas de journal « zone rechargée » ou « relance » avant de dire réglé ?

## Les défauts déjà payés (et leur garde)
| Date | Défaut | Cause | Garde |
|---|---|---|---|
| 2026-12-08 | Mine de 20.31 rendue « à personne », travail posté perdu | Prise jamais enregistrée ; sauvegarde de l'hôte refusée (non-holder) ; EMPTY du holder par-dessus 1408 octets | `gzjobkeep.h` + tests `t_gz_jobkeep_*` (écrits, pas compilés, pas vus rouges). EMPTY et refus silencieux : **sans garde** |
| 2026-12-07 | Un rechargement duplique un prisonnier | Fiche d'escouade périmée rebâtie à côté du corps (c56092b) | G1 (`onebody.h`, `gz_onebody_*`), statut E |
| 2026-12-07 | Sauvegarde de 21.31 refusée avec du travail propre (état, contenu de coffre) | Copie chargée d'une fiche plus ancienne, ce jeu sans holder (`FAULT (T-1279)`, log.1.txt:6871) | Ligne FAULT seulement ; **sans garde** de récupération |
| 2026-12-06 | Marchands et habitants en double dans un bâtiment | Bâtiment déjà peuplé dans la fiche repeuplé (c1f532a) | garde à écrire (REGISTRE n° 6) |
| signalé | Des bandits tués « reviennent » | Hypothèse : escouade rebâtie par le balayage des fiches gardées (`SWEEP ... built from its kept record`) depuis une fiche d'avant les morts | **sans garde**, cause non prouvée |
| amont | Objets au sol doublés en entrant dans la zone d'un autre | Copie périmée chargée, puis rattrapage | attente FRESH (`areafresh.h`), tests `t_t1129_*` |
| amont | Au redémarrage, 241 déchargements puis respawns, plantage | Joueur absent lu comme « ne tient rien » | `areadrop.h` (carte effective) |

*Leçon :* une perte silencieuse en zone ne se voit que si l'on suit une même clé dans le journal, du geste au
rechargement. Les journaux tournent (24 Mo perdus entre `.start` et `.prev` le 2026-12-08) : garder la preuve tôt.

Révision : 2026-12-08. Ce qui est dépassé sort du skill ; chaque défaut du registre qui touche aux zones ou aux
fiches ajoute une ligne ici.

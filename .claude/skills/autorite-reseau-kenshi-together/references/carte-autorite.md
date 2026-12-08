# Carte de l'autorité dans Kenshi Together

*Relevée dans le code le 2026-12-08 (branche de travail, protocole serveur 187). Chaque ligne cite le fichier qui fait foi. Si le code change, c'est le code qui gagne : corrige cette carte.*

## Les trois acteurs

- **Le serveur du monde** (`src/coop-store/store_main.cpp`, appelé « notebook » dans les vieux commentaires). C'est l'arbitre. Il garde les enregistrements sur disque, la **carte des zones** (qui tient quelle zone), le registre des escouades, la table des emplacements de joueurs (`slots.txt`), les votes de vitesse et les échanges entre joueurs. Il ne fait pas tourner le jeu : il juge les écritures.
- **Le jeu de chaque joueur** (`src/coop-plugin`). Il fait tourner le moteur de Kenshi pour ce qu'il « tient », et montre des **copies** de ce que les autres jeux tiennent.
- **Le lien de session** entre les deux jeux (ENet, `net/enet_transport.cpp`, `net/session.cpp`). Il porte les mouvements, les états, les demandes et les réponses de jeu à jeu. Le lien vers le serveur du monde porte les enregistrements et les messages LIVE relayés.

## Les mots du code

| Mot | Sens | Où |
|---|---|---|
| **slot** | Numéro fixe d'un joueur dans un monde. Il survit aux redémarrages (B13). | `areaclaim.h`, `slotwire.h` |
| **holder** (tenant) | Le jeu que la carte des zones nomme pour une zone de 64 × 64 secteurs. Lui seul écrit les choses de cette zone qui n'appartiennent à aucun joueur. | `store_main.cpp:480` (AreaRow), `zonerec.h:105` (AreaRowHeld) |
| **owner** (propriétaire) | Le jeu du joueur à qui appartient la chose : ses personnages, ses bâtiments, ses coffres. | `boxowner.h`, `piecerec.h` |
| **writer** | Le slot inscrit dans l'en-tête d'un enregistrement (`writer slot`), ou celui que le registre des escouades a inscrit. | `piecerec.h`, `squadwriterreg.h` |
| **copy** (copie) | Le double, sur mon jeu, d'un personnage que l'autre jeu fait tourner. Il ne décide rien. | `stalecopy.h`, `lostcopy.h` |
| **generation** | Compteur qui monte à chaque écriture d'un enregistrement. Le plus haut gagne. | tous les `*rec.h` |
| **stand-in** | La faction « coop-p<slot> » qui porte les personnages d'un autre joueur sur mon jeu. | `slotwire.h` |

## Comment un jeu devient tenant d'une zone

`store_main.cpp:1300-1440`.
- Chaque jeu envoie une liste **AREAS** des zones que son moteur garde chargées, environ une fois par seconde.
- **Zone que personne ne tient.** Le premier jeu qui la liste la reçoit. S'ils sont plusieurs : la liste ininterrompue la plus ancienne gagne, puis le plus petit slot.
- **Le tenant ne la liste plus**, ou son jeu est parti. La zone passe à un autre jeu qui la liste, sinon à personne.
- **Chargement en cours.** Un rapport marqué « LOADING » ne change aucun tenant. Un tenant en train de charger garde ses zones jusqu'à 90 s (`areaclaim.h:404`, `kLoadingHoldLimitSec`).
- **Joueur parti.** Le serveur attend 10 s avant d'annoncer PLAYER_GONE (`peergone.h`, `kGraceSec`). Une coupure brève n'est pas un départ.
- **Après un redémarrage du serveur**, l'ancien tenant garde sa zone jusqu'à son retour (`areas.txt`, état « restored »).
- **Propagation du changement.** Les jeux l'apprennent par la carte suivante (AREAMAP). Deux changements dans le même intervalle (X → Y → Z) n'en montrent qu'un, vers Z (`store_main.cpp:1429`).

## Qui écrit quoi

| Catégorie | Qui écrit | Ce que fait l'autre jeu | Fichiers qui font foi |
|---|---|---|---|
| **Personnage d'un joueur** | Le jeu de ce joueur (owner). | Il montre une copie. Ses actions passent par des demandes à l'owner (soin, lit, cage, porter). | `liveowner.h`, `net/session.cpp` (table g_owner), `bedhandoff.h` |
| **Personnage PNJ** | Le jeu qui fait tourner l'escouade, c'est-à-dire celui qui fait tourner son chef. | Il montre une copie. Les membres qu'il faisait tourner sont remis au jeu du chef (XFER raison 2). | `squadwriter.h` |
| **Deux jeux font tourner la même personne** | La génération la plus haute garde la personne. À égalité, le plus petit slot. | L'autre la lâche. | `liveowner.h:139` (DualRunResolve) |
| **Enregistrement d'escouade** | Le registre du serveur : le premier qui écrit est inscrit (slot + génération). Ensuite, prise de main possible (TAKE « RUNS », s'il fait tourner une majorité stricte des vivants). | Ses écritures sont refusées. | `squadwriterreg.h` |
| **Escouade du joueur (ses propres fichiers)** | Le jeu du joueur, dans ses propres enregistrements, copiés sur le serveur. | Rien. | `ownrec.h`, `ownrecwire.h` |
| **Coffre de ville, coffre de nid** | Le tenant de la zone. Depuis T-1268, aucune présomption pendant la seconde où la zone n'a pas de tenant : on attend. | Il envoie une demande et le coffre revient en arrière en attendant la réponse. Un mouvement reçu sur un coffre qu'il tient lui-même est refusé (boxApplyNotHolder). | `writerladder.h`, `items.cpp:9322-9334`, `boxrec.h` |
| **Coffre d'un joueur (dans sa maison)** | Le jeu du propriétaire de la maison, tant que la carte montre son slot chargé dans le secteur. Sinon, la règle de la zone. Propriétaire inconnu : **personne**, le mouvement est refusé. | Il envoie une demande. | `boxowner.h` |
| **Pièce bâtie par un joueur** | Enregistrement `piece.*` : owner slot + writer slot + génération + numéro de pose. | Il pose l'enregistrement s'il est plus récent que ce qu'il montre. | `piecerec.h`, `pieceowner.h` |
| **Bâtiment de ville (murs, tours)** | Le tenant de la zone (`bldg.*`). | Il pose l'enregistrement. | `bldgrec.h` |
| **Porte** | Le tenant de la zone (`door.*`). Une porte de pièce de joueur ne porte que le verrou et l'état. | Il pose l'enregistrement. | `doorrec.h`, `doors.cpp` |
| **Zone entière (fichier de niveau)** | Le tenant, comparé par identifiant de joueur et pas par slot. Horodatage max(maintenant, dernier + 1). Une zone neuve passe par un bail de création (LEASE / WAIT). | Il lit la copie du serveur, ou attend (AREA_STALE). | `zonerec.h`, `areafresh.h`, `areastate.h` |
| **Objets au sol** | Le tenant de la zone écrit tout le sol en un seul enregistrement `ground.*`. | Il envoie TAKE ou PUT au tenant, avec un numéro de série. Le tenant mémorise les PUT déjà servis. | `groundrec.h`, `groundsync.h`, `reqserial.h` |
| **Remise d'objet entre joueurs (T-889)** | Les deux côtés écrivent une ligne durable (`pp.handover`) avant que l'objet n'apparaisse en face. Après une coupure : QUERY puis VERDICT, et le premier verdict est figé. | Il répond au verdict. | `handrec.h`, `givelate.h`, `itemescrow.h` |
| **Boutique (réassort, argent du marchand)** | Le tenant de la zone du bâtiment (`shop.*`). | Il envoie ses achats et ventes au tenant. La fenêtre garde ses objets en place. | `shoprec.h`, `shopwin.h`, `tradewin.h` |
| **Échange entre deux joueurs** | Le serveur du monde verrouille, écrit une seule décision (COMMITTED ou ABORTED), puis répond. Verrou de 10 s. | Il applique. | `tradebook.h`, `tradewire.h` |
| **Prisonnier : la mise en cage** | Le garde de mon jeu met en cage la copie. Le jeu owner met lui-même son personnage en cage, ou refuse. | Il défait la cage si l'owner refuse. | `prisonwire.h` |
| **Prisonnier : le verrou de la cage** | Le tenant de la zone (`cage.*`). | Il demande (BOX_LOCK kBlmCage) et garde son changement appliqué jusqu'à la réponse. | `cagerec.h`, `cagebutton.cpp` |
| **Production (atelier, ferme)** | Le tenant seul fait tourner l'étape de travail. | Il saute l'étape (« production step SKIPPED ») et reçoit l'objet comme un mouvement de coffre. | `items.cpp`, journal |
| **Horloge de ville, réapparition des marchands** | Le tenant de la zone de la ville (`towntime.*`, TOWN_VER refusé sinon). | Il pose l'enregistrement. | `towntime.h`, `townverwire.h`, `gzrespawn.h` |
| **Verrou de dialogue d'un PNJ** | La table du serveur. Le premier qui écrit gagne. CHANGE_IF n'est pris que si la valeur n'a pas bougé. | REFUSED avec la vraie ligne. | `dlglockwire.h` |
| **Vitesse du jeu, options, pause** | Les votes au serveur, selon la règle du monde. | Il applique. | `clockmath.h`, `rulesfile.h` |
| **Coup, dégâts, mort** | Le jeu qui fait tourner la victime (porte de mort des copies). Un mode combat contre un PNJ non répliqué n'est pas envoyé (P-16). | Il demande. | `combat.cpp`, `prisonwire.h` (kPrisonDeath), journal [M6] |

## Le transport (M16)

`sendbound.h`, `net/enet_transport.cpp:49`, `netthrottle.h`.
- **Taille de la file.** Une file d'attente par lien, déclarée pleine à 1024 paquets ou 1 Mo dans ENet (`sendbound.h:55-56`).
- **Messages fiables** (objets, argent, enregistrements, demandes, réponses). Ils doivent arriver : jamais jetés, jamais fusionnés, jamais réordonnés. La file grandit et le lien est noté CONGESTED.
- **MOVE et STATE.** Seule la dernière valeur compte : la plus récente par personnage remplace l'ancienne. Les MOVE et STATE non fiables passent devant les gros messages fiables.
- **Mode live d'abord** (T-1118). Trois files : non fiable, LIVE, le reste. Les gros messages sont découpés en CHUNK. Une barrière par personnage retient ses messages LIVE tant que son annonce (SPAWN, apparence) n'est pas partie.
- **Freinage d'ENet tenu à fond** (netthrottle, T-1168). Avec les réglages d'ENet par défaut, un rattrapage faisait attendre les mises à jour live environ 2 s.

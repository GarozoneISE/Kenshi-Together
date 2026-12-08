# Carte de la persistance de Kenshi Together

*Relevé du 2026-12-08, sur le code (`src/`), les dossiers de l'hôte et ses journaux. Ce qui vient d'un en-tête de
code est dit « d'après l'en-tête » ; ce qui est mesuré sur disque ou dans un journal est dit « mesuré ».*

## 1. Les quatre couches
| Couche | Où (chez l'hôte) | Qui écrit | Ce qui fait foi |
|---|---|---|---|
| Sauvegarde Kenshi de chaque jeu | `%LOCALAPPDATA%\kenshi\save\<profil>\` et `_current1\` (`zone\`, `platoon\`, `quick.save`) | le moteur de chaque jeu | rien de partagé : chaque jeu lit à la place la copie du monde quand une fiche existe |
| Serveur de monde | `%LOCALAPPDATA%\kenshi\Shared Wastelands\worlds\world 1\` | `SharedWastelandsServer.exe` (un seul processus ordonne les écritures) | les fiches `<id>.platoon` + `<id>.meta` |
| Miroir de chaque jeu | `worlds\world 1\mirror-k<16 hex>\` | le greffon de ce jeu | rien : c'est une copie ; l'état d'une zone est dans `zone.X.Y.zone.area` |
| Stockage propre du joueur | `...\Shared Wastelands\players\mp-world_1-<hash>\` | le greffon (fil d'écriture, `ownstore.cpp`) | `own.index` (point de validation) |

Mesuré le 2026-12-08 dans `world 1` : 7708 fichiers ; 1905 `.platoon`, 2179 `.meta`, 2715 `.prev`, 831 `.gens`
(générations des writers d'un coffre), 31 `.bits` (suppressions par faction). Par préfixe : box 3867, bldg 796,
zone 440, ground 406, piece 272, door 222, shop 170, cage 100, puis les escouades par faction. Tables texte :
`areas.txt`, `area_holders.txt`, `recorded_areas.txt`, `slots.txt`, `clock.txt`, `format.txt` (`swformat 3 world`),
`uid_seats.txt`, `uniques.txt`, `town_*.txt`, `owed_*.txt`, `queue.txt`, `money.txt`, `world_relations.txt`, `trade.txt`.
Miroir de l'hôte : 113 `.zone`, 110 `.area`, 233 `.platoon`, `records-kept.txt`, `areas-kept.txt`, `in-use.lock`.
Stockage propre : `pp.build.rec`, `pp.faction.rec`, `pp.help.rec` (chacun avec `.prev`), `own.index`, `own.sent`,
`pp.handover`, `checkpoint`, `boxowed`.

## 2. Le chargement d'une zone (store.cpp, détour de lecture des fichiers, vers la ligne 24860)
1. « load decided » : `[ZONE] FRESH ask zone=X.Y holder=…` vers le serveur (`areafresh.h`).
2. Le serveur répond depuis ses fiches, ou demande au holder vivant d'écrire la zone (WRITE) ; l'attente n'a pas
   de limite de temps (T-1279) : elle finit sur la fiche, sur un CANT, ou quand aucun serveur ne peut répondre.
3. `zonerec::ZoneReadServe` (zonerec.h:304) décide de la lecture :
   - **fiche EMPTY** → chemin vers un dossier qui n'existe pas (`no-file-empty-area\`) : la lecture échoue et
     **Kenshi bâtit la zone de base** (`[ZONE] EMPTY ... so Kenshi builds the base area`) ;
   - **fiche avec fichier** → `LOAD-OVERRIDE` : le moteur lit la copie du monde à la place de son fichier ;
   - **pas de fiche** → Kenshi lit son propre fichier.
4. La copie chargée est notée « chargée depuis telle fiche » (writtenAt, seq) : c'est la base des sauvegardes.
5. Après la lecture, d'autres fiches sont posées sur la zone : coffres (`BOXREC`, `BOXORIGIN`), pièces
   (`PIECEREC apply`), cages (`CAGEREC`), bâtiments (`BLDGLIVE lay`), portes, sol (`RESTORED zone=… ground=`).
6. Les escouades : `LOAD-OVERRIDE` des `.platoon` (store.cpp:14171-14308), puis le balayage des fiches gardées
   (`KeptSweepQueue`, store.cpp:43014) qui **rebâtit depuis sa fiche** toute escouade sans copie ici, sauf si une
   personne listée est déjà là dans une autre escouade (`OneBodyJudge`, store.cpp:8152 ; refus au réveil
   store.cpp:15813, à la construction store.cpp:42144). Les uid reviennent par la liste gardée dans la fiche
   (`[UIDKEEP] adopted uid=… from the squad record`, `uidkeep.h`).

## 3. La sauvegarde d'une zone (store.cpp `ZoneSaveApplyImpl`, vers 17550-17712)
1. Kenshi sauve une zone (`saveLevelData`) ; s'il n'a rien à y garder, il efface le fichier et le mod publie une
   fiche **EMPTY** (`SWAREA-EMPTY-1\n`, 15 octets, zonerec.h:280-288).
2. Une EMPTY n'est jamais la première copie d'une zone dont ce jeu tient le bail de création (`LeaseEmptyMayPublish`).
3. **Porte du périmé** (store.cpp:17663-17684) : si une fiche existe et que la copie n'a pas été chargée depuis
   elle, ou qu'une fiche plus récente est arrivée depuis, la sauvegarde n'est prise que si `ZoneKeptAdopt` l'adopte
   (`ZoneKeptAdoptJudge`, zonerec.h:189). Conditions dans l'ordre : marque présente, même lien, **ce jeu est le
   holder**, fiche écrite par un autre, chargement d'avant l'arrivée de la fiche. Sinon : `skipped (stale copy)` et
   `ZoneStaleRefusedSay` (store.cpp:17411) : ligne FAULT si personne d'autre ne tient la zone et que la
   comparaison trouve du travail propre — **une seule fois par zone et par chargement** (zonerec.h:279) ; les fois
   suivantes, `T-1279 refused again` sans comparaison.
4. Fichier illisible jusqu'au bout : pas envoyé (`NOT SENT`).
5. Écriture dans l'état de zone (`areastate.h` : `.area.tmp`, FlushFileBuffers, MoveFileExW REPLACE_EXISTING |
   WRITE_THROUGH ; le fichier `.zone` du miroir est reconstruit depuis l'état et n'est jamais la vérité).
6. Envoi avec la base (`BASE zone.X.Y sent with base=<seq>`). Le serveur fait un **compare-and-set**
   (`ServerBaseJudge`, areafresh.h:749) : il prend la fiche si rien n'est stocké, si la base est la version stockée,
   ou si la version stockée est le dernier envoi accepté de cette même connexion ; sinon `staleBase`. Une EMPTY faite
   depuis la version courante est prise comme « un vrai vidage ».
7. Jusqu'à l'écho, la sauvegarde est gardée comme « envoyée, non confirmée » (`KEPT BASE ... kept until its echo`).

## 4. Qui écrit chaque fiche (d'après les en-têtes)
| Fiche | Id | Writer | Un non-writer… |
|---|---|---|---|
| Zone | `zone.X.Y` | le jeu qui la sauve, accepté par la porte du périmé (holder) et le compare-and-set | voit sa sauvegarde refusée |
| Coffre, boutique, cage (contenu) | `box.<sx>.<sy>.#<hash>.<x10>.<z10>[.<y10>]` | `boxowner.h` : le jeu du propriétaire tant que la carte le montre chargé dans le secteur, sinon le holder ; carte illisible ou périmée : **personne**, les mouvements sont refusés | envoie une requête |
| Pièce construite | `piece.<sx>.<sy>.#<hash8>.<x10>.<z10>.<y10>` | règle du coffre (`piecerec.h` PieceAcceptRule) : le jeu du propriétaire tant qu'il a la zone chargée, sinon le holder | refusé (`kPrRefuse…`) |
| Verrou de cage | `cage.…` | le holder seul, sur un vrai changement (`cagerec.h`) | requête au holder, gardée appliquée ici jusqu'à sa réponse |
| Porte | `door…` | le holder seul (`doorrec.h`, `DoorJudgeWrite` côté serveur) | requête |
| Bâtiment (ruine, valeurs vivantes d'une machine de ville) | `bldg.…` | le holder seul (`bldgrec.h`, `BldgJudgeWrite`) | — |
| Sol | `ground.…` | le holder de la zone (`groundrec.h` GroundAcceptRule, refus `kGrRefuseNotHolder`) | refusé |
| Escouade (`.platoon` du moteur) | nom de faction + numéro | le writer enregistré (`squadwriterreg.h`) ; heartbeat 30 s, 2 s si marquée (`squadevent.h`) | `hbRefused[notOwned, heldByOther]` : n'écrit pas |
| Liste des uid d'une escouade | dans la fiche d'escouade | le writer enregistré (`uidkeep.h`) | mint un uid local |
| Pièces gardées après remise à zéro | `kept-pieces.txt`, `kept-state.txt` | `keptwire.h` : la pièce par le holder, le contenu par le writer du coffre | — |
| Stockage propre (escouades, recherche, constructions du joueur) | `pp.*.rec` | le jeu du joueur | — |

## 5. Ce qui ne tient pas quand ce jeu n'est pas le holder de la zone
*Mesuré (journal) ou lu dans le code ; chaque ligne dit lequel.*
1. **Tout ce qui ne vit que dans le fichier de zone Kenshi** : revendication d'un bâtiment du monde (mine, machine
   « à personne » prise par le joueur), état moteur d'un bâtiment non couvert par `bldgrec`, travail posté qui vise
   un de ces bâtiments. La sauvegarde est refusée (`kZaNotHolder`). *Mesuré :* mine de 20.31, 2026-12-08, 8825 s
   prise, 8837 s refusée (`cas-du-journal.md`, cas 1). La prise n'a aucune fiche à elle (`P18 owner change ... NOT
   registered`, build.cpp:17093).
2. **Ce que le holder publie EMPTY par-dessus** : si le jeu holder n'a rien dans sa zone, sa fiche EMPTY efface la
   copie riche de l'autre (*mesuré :* 8803 s, 1408 → 15 octets). Pourquoi le moteur de l'ami n'avait rien : **non
   établi** (il faut son journal).
3. **Verrous de cage et de porte, valeurs vivantes d'un bâtiment** : seulement une requête au holder, appliquée ici
   jusqu'à la réponse (*code*). Si le holder part ou plante avant d'écrire, rien ne garantit que la requête soit
   rejouée : **non vérifié**.
4. **Contenu d'un coffre dont l'autre jeu est le writer** : une requête ; sans writer (carte périmée), refus (*code*).
5. **Morts, argent, membres d'une escouade dont l'autre jeu est le writer** : ce jeu ne publie pas
   (`hbRefused[notOwned, heldByOther]`, *code*). Si le writer relâche l'escouade avant d'avoir publié, le balayage
   rebâtit depuis l'ancienne fiche (*hypothèse* pour les bandits qui reviennent).
6. **Pièces gardées posées par un non-holder et pas encore validées** : jamais reproposées ; seule la fiche de zone
   peut les clore (`keptwire.h`, *code*).
7. **Sol** : écrit par le holder de la zone seulement ; un autre envoi est refusé (`kGrRefuseNotHolder`, *code*).

## 6. Le redémarrage de l'autre joueur
- Le miroir garde son nom (`mirror-k` = hash de l'id du monde et du joueur) : la table `records-kept.txt` revient,
  mais une ligne n'est crue que si le fichier a la même taille et la même date, et rien n'en est réveillé avant que
  le serveur ait nommé la clé (`mirrorkeep.h`, fold 1).
- `areas-kept.txt` dit où étaient ses gens à la dernière sauvegarde, pour demander les fiches tôt (`areafile.h`) ;
  aujourd'hui il est seulement écrit, relu et mesuré.
- Le serveur garde la carte des zones (`areas.txt`, `area_holders.txt`) ; un joueur absent garde ses zones jusqu'à
  la fin du délai de grâce ou un départ dit par la session (`areadrop.h`).
- L'historique des holders d'une zone sert à refuser au réveil un groupe sans foyer dans une zone qu'un autre a
  tenue (`arearec.h`, R5).
- `[CRASHKEEP] previous launch quit normally` dit au démarrage si le lancement d'avant a planté.

## 7. Points de risque (fichier:ligne), du plus grave au moins grave
1. `src/coop-plugin/store.cpp:17663-17684` + `src/common/zonerec.h:189` : sauvegarde d'un non-holder refusée → le
   travail propre en zone est perdu (mine de 20.31).
2. `src/common/zonerec.h:279` + `store.cpp:17420-17421` : la comparaison du refus n'est faite qu'une fois par zone
   et par chargement → une perte plus tardive dans la même zone est muette.
3. `src/common/areafresh.h:749` (`ServerBaseJudge`) + `store.cpp:17597-17710` : une EMPTY faite depuis la version
   courante est prise, même si le moteur qui l'a faite n'avait pas lu le contenu.
4. `store.cpp:24878-24890` (EMPTY servie) : Kenshi rebâtit la zone de base → tout objet est neuf ; chaque fonction
   qui garde un pointeur ou une revendication doit se reprendre (`build.cpp:17207` BdJobKeepTick, `gzjobkeep.h:59`).
5. `store.cpp:43014` (`KeptSweepQueue`) et la ligne `SWEEP ... built from its kept record` (store.cpp:43186) :
   rebâtir une escouade depuis une fiche possiblement d'avant ses morts ; seule garde : onebody (store.cpp:8152).
6. `src/coop-store/store_main.cpp:6356` (`WriteTempFile`) : pas de vidage sur disque avant le renommage ; la
   protection est la somme de contrôle du `.meta` et la version `.prev` (une seule génération en arrière).

# Le registre de la Mémoire

*Les défauts déjà vus, rangés par famille. Pour chacun : la date, le défaut, la cause racine, et la garde qui empêche la rechute (un test qui échoue si on remet le défaut). Un défaut « sans garde » est dit comme tel.*

*Mode d'emploi : lire l'index, puis la famille du sujet par recherche, jamais tout le registre.*

*Registre ouvert le 2026-12-08, rempli à partir de l'historique git et de la mémoire du projet. Les gardes notées E existent dans la suite hors ligne, mais personne n'a encore vérifié qu'elles passent au rouge sur le défaut remis : la séance d'audit des objets doit le faire.*

## Index des gardes
Statut : **T** testée (vue rouge sur le défaut remis, puis verte), **E** écrite seulement (jamais vue rouge), **A** avis (n'échoue pas), **R** rouge aujourd'hui (propriétaire et date de fin ci-dessous), **Réservé** numéro pris, code pas encore écrit.

| N° | Ce qu'elle garde | Fichier | Statut |
|---|---|---|---|
| G1 | Une personne ne se charge qu'une fois : une fiche d'escouade périmée n'est pas reconstruite à côté d'un corps déjà présent (prisonnier en cage compris) | `src/coop-test/suite_part4.cpp` : `gz_onebody_person`, `gz_onebody_verdict`, `gz_onebody_cage_reload` ; règle `src/common/onebody.h` | E |
| G2 | La prise clic droit du coffre de l'autre joueur vers un sac passe par le chemin enregistré, une unité par case | `suite_part4.cpp` : `gz_pack_take_road`, `gz_pack_take_one_per_square` ; règle `src/common/rcgive.h` | E |
| G3 | Le don depuis un sac porté vers le coffre de l'autre joueur passe par le chemin enregistré | `suite_part4.cpp` : `gz_pack_give_road`, `gz_pack_give_teeth` | E |
| G4 | Un clic entre fenêtre de sac et coffre de l'autre joueur qui n'a pas de chemin enregistré est refusé, jamais copié | `suite_part4.cpp` : `gz_pack_click_refuse` | E |
| G5 | Une seconde escouade de gérant d'un même modèle ne réapprovisionne qu'aux heures du jeu solo, chez le seul writer | `suite_part4.cpp` : `gz_shop_dup_verdict`, `gz_shop_dup_rhythm`, `gz_shop_silence_no_trader`, `gz_shop_wiring` ; règle `src/common/shopdup.h` | E |
| G6 | Une prise au comptoir depuis l'autre jeu est jugée comme un vol de Kenshi (pris, refusé ou marqué) | `suite_part4.cpp` : `gz_theft_judge`, `gz_theft_outcome`, `gz_theft_thief_side`, `gz_theft_wiring` ; règle `src/common/gztheft.h` | E |
| G7 | Réservé : la prise en masse vers un sac ne se règle « oui » que sur le compte réellement arrivé ; la copie de garantie n'est détruite qu'après | à écrire dans le chantier `items.cpp` du 2026-12-08 | Réservé |
| G8 | Réservé (lot B, 2026-12-08) : banc à deux jeux hors ligne ; un échange d'objets garde « hôte + ami + garantie » constant, même réponse perdue, en retard, en double, ou pose ratée | `src/coop-test/suite_part_lotB.cpp` : 15 tests `lotb_bench_*` (le banc prend ses décisions dans `showmove.h`, `itemescrow.h`, `givelate.h`, `gzpacktake.h` ; pas de règle propre) ; mutations dans `conseil/seances/2026-12-08-audit-objets/mutations.md` | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G15 | Réservé (lot C, 2026-12-08) : une personne, un corps : une fiche d'escouade dont une partie des gens est déjà là dans une autre escouade est bâtie (ou réveillée) sans eux, jamais avec ; si la coupe échoue, la fiche n'est pas bâtie | `src/coop-test/suite_part_lotC.cpp` : `lotc_onebody_*` ; règles `src/common/onebody.h`, `src/common/onebodystrip.h` | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G16 | Réservé (lot A, 2026-12-08) : une ligne de preuve (erreur, avertissement, perte possible d'objet) écrite avant une coupe du milieu ou une rotation du journal se relit dans le journal des incidents, gardé sur les 3 derniers lancements et mis dans le rapport de bug | `src/coop-test/suite_part_lotA.cpp` : `lota_incident_*` ; règle `src/common/incidentlog.h` | Réservé |
| G17 | Réservé (lot A, 2026-12-08) : une ligne bruyante (`[POSE] layer pick refused`) est limitée par clé et par minute, avec le nombre de lignes tues | `suite_part_lotA.cpp` : `lota_pose_quiet_*` | Réservé |
| G18 | Réservé (lot A, 2026-12-08) : la ligne « santé » sort seule à intervalle, et tout de suite quand un compteur de perte passe de 0 à 1 | `suite_part_lotA.cpp` : `lota_health_*` ; règle `src/common/healthline.h` | Réservé |
| G19 | Réservé (lot A, 2026-12-08) : au démarrage, chaque fonction éteinte faute d'adresse est écrite en clair, sous un nom lisible | `suite_part_lotA.cpp` : `lota_off_list_*` | Réservé |
| G20 | Réservé (lot C, 2026-12-08) : un DELETE d'escouade que le serveur a pris (il ne le renvoie qu'après l'avoir appliqué) est pris aussi par le jeu, même dans la même seconde que la fiche d'un autre jeu ; plus de fiche gardée ici que le balayage rebâtit | `suite_part_lotC.cpp` : `lotc_gone_*` ; règle `src/common/squadbirth.h` (`GoneFromServerVerdict`) | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G21 | Réservé (cause du sac, 2026-12-08, inscrit après l'écriture du code) : un don se règle sur les unités que l'objet tient vraiment (la garantie n'est détruite entière que si elle tient juste le compte demandé) ; un don sans clic, sans glisser tenu et sans tâche connue du personnage est refusé et écrit au journal des incidents ; une fusion dans notre propre sac n'est jamais un don | `src/coop-test/suite_part_lotB.cpp` : `lotb_givecount_rules`, `lotb_givecount_wiring`, `lotb_pack_dump_merge`, `lotb_pack_dump_second`, `lotb_pack_merge_own` ; règle `src/common/givecount.h` ; cause : `conseil/seances/2026-12-08-audit-objets/cause-sac.md` | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G22 | Réservé (pause « la plus lente gagne », 2026-12-08) : quand le monde est en pause à cause d'un autre joueur, le jeu dit qui (« <Nom> paused the game. », « Paused by <Nom> - only they can resume. »), jamais moi seul ; le masque des places en pause voyage dans un message à part (MSG_CLOCK reste à 14 octets) et un jeu ancien l'ignore | `src/coop-test/suite_part_pausewho.cpp` : 8 tests `pausewho_*` (texte, moi exclu, mémoire, règle du serveur, octets, forme de MSG_CLOCK, limite de 30 s, branchement) ; règle `src/common/pausewho.h` | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G23 | Réservé (marche par à-coups, 2026-12-08) : sur un long trajet, la fin d'un bout de chemin (fin de route à plus de `kWalkLegDist` = 100 u du point cliqué) n'est jamais le but de la copie d'un joueur ; la copie ne s'arrête plus à chaque bout (« quelques pas, une pause, quelques pas ») et le dernier bout, près du point cliqué, redevient le but | `src/coop-test/suite_part_walkleg.cpp` : `walkleg_rule`, `walkleg_apply`, `walkleg_dest`, `walkleg_wiring` ; règle `src/common/followplay.h` (`WalkEndIsLeg`, `WalkEndApply` / `kWalkLeg`) | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G24 | Réservé (furtif de la copie, 2026-12-08) : tant que le dernier mot du propriétaire est « furtif », la copie rappelle `setStealthMode(true)` au plus une fois par seconde, même si son octet dit déjà 1 (le setter remet d'abord l'animation accroupie) ; mot « debout » et octet à 1 : `setStealthMode(false)` à la même cadence ; jamais en combat, portée, en ragdoll ou corps pas prêt ; une copie dont l'octet ne suit pas après 10 s est écrite au journal des incidents ; compteurs propriétaire et copie séparés | `src/coop-test/suite_part4.cpp` : `t_sneak_copy_action` (élargi : `SneakRepair`, cadence, attentes, 10 s, branchement) ; règle `src/common/sneakwire.h` (`SneakRepair`, `SneakStuck`) | E (écrite le 2026-12-08, pas encore compilée ni vue rouge) |
| G25 | Réservé (pose de repos de la copie, 2026-12-08) : la pose de repos debout (« idle_stand_* ») que le idle chooser (code AnimCtlIdle) démarre pour un personnage de joueur immobile, combat mode lu OFF, ni en furtif ni porté (toute valeur illisible refuse), part comme pose (settle `kSettleMs`, envoi au seul changement) ; les PNJ, « sitting idle », les autres « idle... », les marches, carry, aim et lit restent refusés ; la fin d'une pose de repos part sur le canal fiable et la copie lâche la pose dès qu'elle est à plus de `kIdleStandLeaveDist` (4 u) du point diffusé de son propriétaire | `src/coop-test/suite_part4.cpp` : `t_ap_idle_stand_name`, `t_ap_idle_stand_let_through`, `t_ap_idle_stand_settle`, `t_ap_idle_stand_leave`, `t_ap_idle_wiring` ; règle `src/common/animparity.h` point 5 (`IdleStandName`, `IdleStarted`, `IdleStandLetThrough`, `IdleStandLeave`) | T (2026-12-08 : vue rouge, 3 tests en échec avec l'ancien refus remis, puis verte ; DLL pas encore compilé ni vu en jeu) |
| G26 | Réservé (copie de joueur qui marche par saccades, surtout en x1, 2026-12-08) : tant que le propriétaire d'une copie de joueur marche (dernier rapport en mouvement, pas d'arrêt annoncé), la limite « jamais devant » n'est plus le dernier point reçu N mais N prolongé le long du cap à la vitesse du propriétaire pendant l'âge de N, au plus max(délai D, intervalle des rapports) borné à `kLimitLeadMaxSec` (0,6 s) et à `kLimitLeadMaxDist` (30 u, x vitesse de jeu) ; le point d'arrêt annoncé et un propriétaire arrêté gardent l'ancienne limite. Mouchard : ligne `[WALKSTOP]` (au plus une par copie toutes les 30 s : nombre d'arrêts brefs, durée moyenne et max, cause never-past / stop / path leave / path wait / autre, vitesse du propriétaire, écart copie-N, vitesse de jeu) et `walkStop[...]` dans le REPORT | `src/coop-test/suite_part_walkstop.cpp` : `walkstop_limit`, `walkstop_replay`, `walkstop_watch`, `walkstop_wiring` ; règle `src/common/followplay.h` (`NeverPastLimit`, `LimitLeadCapSec`, `WalkStopWatch`) | T (2026-12-08 : vue rouge, 8 échecs avec l'ancienne limite remise, puis verte ; DLL pas encore compilé ni vu en jeu) |

Prochain numéro libre : **G27**. *On réserve son numéro ici avant d'écrire le code.* *(G9 à G14 restent libres mais ne se prennent pas : `projet.md` les cite déjà sous les noms proposés par la Mémoire. G9 à G15 : le lot A les a laissés libres parce que `projet.md` les cite déjà sous les noms proposés par la Mémoire ; il a pris G16 à G19. Le lot C a pris G15, « une personne un corps », sous le nom de la Mémoire, et G20.)*

## Rouges aujourd'hui
*Aucune rouge de plus de 24 heures sans propriétaire.*
| Garde | Depuis | Propriétaire | Fin prévue |
|---|---|---|---|
| aucune | | | |

## Familles

### Famille O : objets perdus ou dupliqués entre les deux jeux
| Date | Défaut | Cause racine | Garde |
|---|---|---|---|
| avant 0.3.1 (amont) | Un objet ramassé au sol disparaît, ou reste chez l'autre joueur | Les objets au sol n'avaient pas un même nom partagé entre les jeux (226bda5) | tests amont retrouvés (lot B, 2026-12-08), jamais vus rouges : `t697_ground_sync`, `t697_ground_record` (`test_main.cpp`), `p105g_f2_ground_escrow` (`suite_part4.cpp`) |
| avant 0.3.2 (amont) | Un objet donné arrive deux fois après un crash | La remise n'était pas « exactement une fois » à travers un crash (1c15799, 5c91e5c) | tests amont retrouvés (lot B), jamais vus rouges : `m7a2_handover_once` (`suite_part2.cpp`), `inv7c_escrow_confirm_placed_resent_return_putback_kept` (`suite_part3.cpp`), `t853_give_lapse_revoke_and_late_yes_square` (`suite_part3.cpp`), `t1079_back_conservation` (`suite_part4.cpp`) ; et le banc G8 |
| avant 0.3.2 (amont) | Un don se perd quand la liste du propriétaire est pleine | Le refus n'était pas propre ; il est désormais refusé et rendu (baf6926) | à retrouver ; `t985_held_ground_box_full` (`suite_part5.cpp`), cité par la Mémoire, garde des fiches de sol et de coffre, pas la liste pleine : lien à confirmer |
| 2026-12-06 | Coffre d'un joueur : un changement en attente réappliqué (doublé) ou abandonné (perdu) au changement de writer | La décision « fiche vivante » tenait compte du drapeau « marqué » (c1f532a) | garde à écrire |
| 2026-12-06 | Les objets pillés dans un sac posé au sol reviennent (doublés) | Pillage d'un sac au sol non apparié entre les jeux ; refusé en multijoueur, il faut ramasser le sac (c1f532a) | garde à écrire |
| 2026-12-07 | Clic droit entre fenêtre de sac et coffre de l'autre joueur : doublé dans un sens, perdu dans l'autre | Le clic n'était jamais enregistré (une fenêtre de sac n'est ni un personnage ni un coffre) ; refusé (d26c230), puis apparié (b5d830a, 4287d5c) | G2, G3, G4 |
| signalé par l'utilisateur | Des objets vendus aux marchands réapparaissent au sol | Cause à confirmer (aucun commit retrouvé qui la nomme) ; à traiter dans la séance d'audit | garde à écrire |
| 2026-12-08 | Maj + clic droit : 10 objets pris du coffre de l'ami vers le sac de l'hôte, 6 seulement arrivés | Trois ajouts ont échoué sans bruit pendant que la prise se réglait `outcome=yes`, ce qui a détruit la copie de garantie (escrow) ; correction en cours dans `items.cpp` | G7 (réservé) |
| 2026-12-08 (trouvé par le banc, modèle, pas vu en jeu) | Un don dont la confirmation puis le REVOKE se perdent tous deux dans une coupure du lien : l'objet reste chez les deux joueurs, et aucun compteur ne le dit | Un REVOKE remis au lien n'est pas gardé pour un nouvel envoi (seul un REVOKE qui n'a pas pu partir l'est) ; la ligne du propriétaire se tient après 20 s | `lotb_bench_known_revoke_lost` décrit l'état actuel (1 double attendu) ; à corriger dans le lot E ou J, puis passer ce test à 0 |

### Famille P : personnages doublés ou perdus
| Date | Défaut | Cause racine | Garde |
|---|---|---|---|
| avant 0.3.4 (amont) | Escouades de PNJ multipliées au départ et au retour d'un joueur ; personnages en cage éclatés en escouades en plus | Fiches d'escouade reconstruites en double (b539056) | garde à écrire (à retrouver dans la suite) |
| 2026-12-06 | Marchands et habitants en double dans un bâtiment | Un bâtiment dont les habitants sont déjà logés dans la fiche du monde était repeuplé (c1f532a) | garde à écrire |
| 2026-12-07 | Un rechargement duplique un prisonnier | Une fiche d'escouade périmée était reconstruite à côté du corps déjà présent (c56092b) | G1 |

### Famille V : villes et marchands
| Date | Défaut | Cause racine | Garde |
|---|---|---|---|
| 2026-12-07 | Seconde escouade de gérant jamais réapprovisionnée, ou réapprovisionnée en double | Pas de règle de réapprovisionnement pour une seconde escouade du même modèle (415ae01) | G5 |
| 2026-12-07 | Prise au comptoir depuis l'autre jeu jamais punie comme vol | Le jet de vol de Kenshi n'était pas fait pour une prise venue de l'autre jeu (103ca1e) | G6 |

## Fiches d'incident (sans reproche)

### 2026-12-08 : 10 objets pris, 6 arrivés
**Ce qui s'est passé.** L'hôte a pris par maj + clic droit 10 objets du coffre de l'ami vers son sac à dos. Seuls 6 sont arrivés.
**Cause racine.** La prise s'est réglée `outcome=yes` alors que 3 ajouts dans le sac avaient échoué sans le dire ; le « oui » a détruit la copie de garantie qui permettait de rendre les objets. Le règlement ne vérifiait pas le compte réellement arrivé.
**Ce qui change.** Le règlement doit se faire sur le compte réel ; ce qui n'est pas arrivé revient au coffre d'origine. Chantier en cours dans `items.cpp`.
**Garde.** G7, réservée. Puis la séance d'audit fait le tour des autres chemins qui pourraient conclure « oui » sans compter.
**Leçon** (dans FICHE-AGENT.md) : ne jamais conclure « oui » sans compter ce qui est vraiment arrivé.

## Gardes à écrire
1. Objets vendus aux marchands qui réapparaissent au sol (cause à trouver d'abord).
2. Coffre d'un joueur au changement de writer : pas de changement réappliqué ni perdu.
3. Pillage d'un sac au sol : refus tenu (et, si l'utilisateur le veut un jour, chemin apparié).
4. Objets au sol : un même nom partagé, ramassé une seule fois.
5. Remise d'objets exactement une fois à travers un crash ; refus propre quand la liste est pleine (retrouver les tests de l'amont et les noter ici).
6. Bâtiment déjà peuplé dans la fiche du monde : pas de repeuplement.
7. Vérifier que G1 à G6 passent au rouge sur le défaut remis (passage de E à T).

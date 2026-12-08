# Les pièges de l'autorité, et ce qui les garde dans Kenshi Together

*Pour chaque piège : ce qui se passe, ce que dit le métier, ce qui garde le projet, et ce qui reste ouvert. Relevé le 2026-12-08.*

## 1. Deux jeux écrivent la même chose

- **Ce qui se passe.** Les deux jeux décident « c'est à moi ». Chacun refuse le changement de l'autre, et le coffre reste différent sur les deux écrans.
- **Le métier.** Une seule autorité par objet, avec un arbitre (S1, S15, S17).
- **Les gardes du projet.**
  - L'échelle des écrivains (`writerladder.h`).
  - Le refus à la réception : un mouvement arrivé sur un coffre que je tiens est refusé (`boxApplyNotHolder`, `items.cpp:1533`).
  - Plus de présomption pendant la seconde où une zone n'a pas de tenant (T-1268, `items.cpp:9322-9334`).
  - Pour une personne que les deux jeux font tourner : la génération la plus haute garde, puis le plus petit slot (`liveowner.h:139`).
- **Reste ouvert.** `writerladder.h:44` le dit lui-même : jusqu'à **environ 7 s** après un chargement ou un déchargement de secteur, les deux jeux peuvent répondre « à moi » pour le même coffre. Le refus à la réception limite les dégâts à un mouvement perdu, pas à deux coffres différents. Le compteur mesure combien de fois on entre dans cette fenêtre.

## 2. L'autorité change au milieu d'une action

- **Ce qui se passe.** Le tenant de la zone change pendant qu'un objet est sur le curseur, qu'un corps est porté ou qu'un échange est ouvert.
- **Le métier.** Garder l'autorité jusqu'à un état de repos confirmé (S1). Verrouiller pendant une demande (S16 : RequestInProgress, Locked).
- **Les gardes du projet.**
  - Les jeux apprennent le changement par la carte suivante. `store_main.cpp:1429` admet que deux changements dans la même carte (X → Y → Z) ne montrent que Z, et que le « tenant d'avant moi » nomme alors X.
  - `groundsync.h` GsStaleHolderTake / GsChangedAfter (T-1100) rattrapent les changements faits par l'ancien tenant.
  - Pour les remises d'objets : une ligne durable des deux côtés (T-889, `handrec.h`).
- **À vérifier à chaque changement.** Que l'action en cours relise le tenant **au moment d'appliquer**, pas celui qu'elle a lu au début.

## 3. On agit sur une copie périmée

- **Ce qui se passe.** On soigne, porte, enferme ou tape une copie dont le propriétaire a déjà bougé, est parti ou a changé.
- **Le métier.** Numéros de génération contre le « contrôle fantôme » (S19). Un paquet en retard ne doit jamais écraser une action plus récente (S1).
- **Les gardes du projet.**
  - `stalecopy.h` : une copie qui ne se tient plus où se tient son propriétaire.
  - `lostcopy.h` : une copie perdue, puis la demande de renvoi (RESEND), limitée par visite.
  - `firsthold.h` : le corps n'est pas construit avant l'apparence et l'équipement du propriétaire.
- **Mesure dans le journal.** 642 demandes de renvoi pour 511 copies revenues côté hôte. 2914 demandes reçues de l'autre jeu depuis le lancement. C'est le signe que des copies se perdent souvent quand des zones s'endorment d'un côté.

## 4. Un message arrive après le déchargement

- **Ce qui se passe.** Un MOVE, un STATE ou un nom arrive pour un personnage que mon jeu n'a pas, ou plus.
- **Le métier.** Effacer l'historique au téléport (S6). Une file d'apparitions différées (S19).
- **Les gardes du projet.**
  - `MOVE for unknown uid ... we have never held it` : le message est ignoré (3 fois dans le journal).
  - `[NAME] ... (held until the copy existed)` : le nom attend que la copie existe.
  - Une barrière par personnage retient ses messages live tant que son annonce n'est pas partie (`sendbound.h` mode live d'abord).
  - Les enregistrements de coffre « mis de côté » quand leur zone quitte le jeu (`[BOXREC] put away`).
- **Règle.** Tout message qui nomme une chose doit avoir une réponse écrite au cas « je ne l'ai pas » : attendre (avec une limite), ignorer, ou redemander.

## 5. Tempête de nouvelles tentatives

- **Ce qui se passe.** Chaque couche réessaie, la charge se multiplie, le lien s'engorge et les réponses arrivent encore plus tard.
- **Le métier.** Un seul endroit réessaie. Repli exponentiel avec du hasard. Budget de tentatives (S18). Ne pas redemander à chaque image (S15).
- **Les gardes du projet.**
  - `lostcopy.h` : au plus kLostAsksPerVisit demandes par visite, jamais deux en attente.
  - `liveowner.h:184` ReceiptAction : renvois à 2, 4, 8 et 8 s, abandon à 60 s.
  - `writerladder.h` : refus net quand le serveur est injoignable, et l'écriture part dans le journal de coupure.
- **Reste ouvert.** Le lien vers le serveur du monde passe par des milliers d'« épisodes » CONGESTED (épisode 4500 dans ce lancement), chacun de quelques dizaines de millisecondes. La ligne dit « 0 packet(s) / 0 bytes wait in ENet ». Le bord est calculé sur la file **du mod** (`sendbound.h:532` Edge), qui attend son budget (mode live d'abord), pas sur ENet. Le mot « CONGESTED » trompe donc le lecteur. À mesurer avant de conclure à un vrai engorgement.

## 6. Application à moitié

- **Ce qui se passe.** Un objet quitte un côté et n'arrive jamais de l'autre (perdu), ou arrive deux fois (doublé).
- **Le métier.** Une décision unique écrite avant de répondre (validation en deux temps). Des opérations idempotentes (S18).
- **Les gardes du projet.**
  - T-889 (`handrec.h`) : le côté qui tient écrit `held` **avant** que l'objet n'apparaisse en face. Après une coupure : QUERY puis VERDICT, et le premier verdict est figé.
  - L'échange entre joueurs écrit COMMITTED ou ABORTED au serveur avant de répondre (`tradebook.h`).
  - Les PUT au sol sont mémorisés par (pair, série) pour ne pas être construits deux fois (`reqserial.h`).
  - La file d'écriture du serveur ne laisse qu'une écriture par enregistrement à la fois (`writequeue.h`).
- **Reste ouvert.**
  - `givelate.h:56` : un GIVE est **tenu pour fait** après 20 s de présence du donneur. C'est un délai qui décide, pas une réponse.
  - `items.cpp:15806` : la moitié du tenant « n'est jamais venue en 10 s », et on redemande le coffre (13 fois dans ce journal).

## 7. « Qui gagne ? » n'est pas écrit

- **Ce qui se passe.** Deux règles se contredisent : l'horodatage contre le tenant, la génération contre le slot, la sauvegarde locale contre l'enregistrement.
- **Le métier.** Une règle de départage écrite, la même partout (S1 : la propriété bat l'autorité).
- **Les gardes du projet.**
  - `zonerec.h` ZoneRecvJudge : la copie la plus récente, sinon celle du tenant sur celle d'un autre écrivain, sinon refus.
  - `zonerec.h:105` AreaRowHeld : « la règle unique » pour dire si une zone est tenue.
  - `cagerec.h` : l'enregistrement bat la sauvegarde.
  - `squadwriterreg.h` : « Qui fait tourner les gens décide, jamais le silence ».
- **Règle.** Toute nouvelle sorte d'enregistrement écrit sa règle de départage dans son en-tête et dans la suite de tests.

## 8. Déconnexion, retour tardif, redémarrage du serveur

- **Ce qui se passe.** La carte des zones bascule vers celui qui se reconnecte le premier (T239). Les objets d'un joueur parti restent orphelins ou disparaissent.
- **Le métier.** Une règle d'orphelins décidée d'avance (S14, S16, S17). Un pair muet lâché après environ 10 s (S11). Un rattrapage complet en cas de doute (S13).
- **Les gardes du projet.**
  - Slots stables et carte restaurée (`areaclaim.h`, B13).
  - PLAYER_GONE après 10 s de grâce (`peergone.h`).
  - 90 s pour un jeu qui charge (`areaclaim.h:404`).
  - Une copie sans propriétaire est gardée 20 s puis retirée (`liveowner.h:199`).
  - Une prise de main d'escouade est refusée tant que l'écrivain n'est pas « absent » sur un vrai événement (`squadwriterreg.h`).
  - AREA_STALE oblige à attendre le rattrapage d'une zone dont une écriture a été retenue.

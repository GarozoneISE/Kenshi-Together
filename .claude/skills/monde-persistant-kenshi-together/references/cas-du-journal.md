# Les cas réels, lus dans les journaux de l'hôte

*Journaux dans `C:\Program Files (x86)\Steam\steamapps\common\Kenshi\mods\Shared Wastelands\`. Le journal tourne :
`.start` (début du lancement), `.prev` (la partie d'avant), `.txt` (la partie en cours) ; les parties du milieu sont
perdues (le 2026-12-08, 24 Mo entre `.start` et `.prev`). Les numéros sont des lignes du fichier cité.*

## Cas 1 — 2026-12-08 : la mine de cuivre de la zone 20.31 et le travail posté perdu
Mine du monde `42249-gamedata.base@20,31@-518663,-3969,9037` (ProductionBuilding, ville « Nulle Part »),
personnage uid 19727 de l'hôte (place 0). Fichier `shared_wastelands_log.prev.txt`.

| Ligne | Temps (s) | Ce qui se passe |
|---|---|---|
| 6101-6107 | 8714 | L'hôte tient 20.31 ; il sauve une copie de **1408 octets** (4 bâtiments listés), acceptée. |
| 7927 | 8803 | Nouveau chargement de 20.31 : `holder=1`, c'est **l'ami** qui tient la zone. |
| 7957-7963 | 8803 | Le serveur attend la copie du holder : `RECV zone.20.31 bytes=15 ... owner=1` puis `EMPTY zone.20.31 ... Kenshi builds the base area`. La copie de 1408 octets est remplacée par une EMPTY écrite par le jeu de l'ami. |
| 8430 | 8816 | Une seconde EMPTY de l'ami arrive (seq 207229). |
| 8680-8682 | 8825 | L'hôte pose un travail maj + clic droit sur la mine : `shift-job ... standing 1 -> …`, et la mine passe à son joueur : `P18 owner change ... 'Aucune Faction' -> this game's player: NOT registered`. |
| 8902-8905 | 8837 | La sauvegarde de 20.31 par l'hôte est **refusée** : `kept-in-step copy NOT adopted zone.20.31: this game does not hold the area; ... holder=-1 mySlot=0 recordSlot=1`, puis `T-1279 refused again` (pas de comparaison), `save #449 zone.20.31 written=0` alors que `engineSaved=3`. |
| 12613-12632 | 9128 | Rechargement : la fiche tenue est toujours l'EMPTY de l'ami → `EMPTY zone.20.31 ... Kenshi builds the base area`. La mine est un objet neuf, « à personne » ; le moteur a lâché le travail dont la cible n'existait plus. |
| 13134-13136 | 9167 | L'hôte repose le travail à la main (`shift-job`, `P18 owner change`). |
| 13696-13701 | 9223 | Cette fois l'hôte sauve 1348 octets, acceptés. |

**Trois causes empilées :**
1. La prise d'un bâtiment du monde n'a pas de fiche à elle : elle ne vit que dans le fichier de zone Kenshi.
2. La sauvegarde d'un jeu qui ne tient pas la zone est refusée ; la comparaison « travail propre perdu ? » n'est
   faite qu'une fois par zone et par chargement (la première a eu lieu dans une partie perdue du journal), donc la
   perte de 8837 s est muette.
3. Le holder (l'ami) a publié une EMPTY par-dessus une copie riche. Pourquoi son moteur n'avait rien à sauver
   n'est **pas établi** : il faut son journal (sa lecture de la copie de 1408 octets a-t-elle été servie, refusée
   pour la traduction des propriétaires, ou faite avant la fiche ?).

**Garde en cours :** `src/common/gzjobkeep.h` et `build.cpp` BdJobKeepTick (rend le travail et la revendication
d'un bâtiment qui était au joueur et redevient « à personne » après un rechargement ; jamais un nœud de ressource,
jamais la pièce d'un autre joueur). Tests `t_gz_jobkeep_gone`, `_match`, `_pending`, `_wiring` : écrits, pas
compilés, pas vus rouges. Les causes 2 et 3 restent **sans garde**.

## Cas 2 — 2026-12-07 : un prisonnier dupliqué au rechargement
Registre, famille P, garde G1. Une sauvegarde a mis le prisonnier de l'escouade A dans une escouade B née au
chargement ; A est partie vide, mais sa fiche, écrite en fin de session, listait encore le prisonnier. Le balayage
des fiches gardées a rebâti A : deuxième corps de la même personne dans la même cage (même handle, uid de la fiche)
à côté du premier (uid neuf, dans B). Règle `onebody.h` (c56092b) ; tests `gz_onebody_person`, `gz_onebody_verdict`,
`gz_onebody_cage_reload`. Dans les journaux du 2026-12-08 : **aucune** ligne `ONEBODY` (la règle n'a pas encore
eu à refuser, ou le cas ne s'est pas reproduit).

## Cas 3 — 2026-12-07 : une sauvegarde de zone refusée avec du travail propre
`shared_wastelands_log.1.txt:6871` : `[ZONE] FAULT (T-1279): a save of zone.21.31 was REFUSED carrying this game's
own work since its loaded copy in state, box contents - those changes are not kept; no other game holds the area`.
Seule ligne FAULT des journaux gardés. La perte est dite, pas réparée.

## Cas 4 — des bandits qui « reviennent »
Signalé par l'utilisateur. Dans les journaux, des escouades de bandits sont rebâties depuis leur fiche gardée :
`[STORE] SWEEP worldId=Bandits des Poussières_394 built from its kept record (asked again while waiting since its
release ...)`, `... Bandits Affamés_247 built from its kept record (the game that ran the squad let it go ...)`.
Comptes : 4, 4, 1 et 6 lignes `SWEEP ... built` dans `.1.txt`, `.start`, `.prev` et `.txt`. **Hypothèse non
prouvée :** une escouade relâchée par le jeu qui la faisait tourner avant que ses morts soient publiées est
rebâtie depuis une fiche d'avant les morts. À prouver en suivant un même `worldId` : mort (`declareDead`), marque
(`sqEv`), publication, relâche, `SWEEP built`.

## Comptes utiles (lignes par fichier : `.1.txt`, `.1.prev`, `.start`, `.prev`, `.txt`)
| Ligne | Comptes |
|---|---|
| `[ZONE] EMPTY zone` (zone bâtie depuis la base) | 19, 26, 11, 55, 3 |
| `LOAD-OVERRIDE zone` (copie du monde servie) | 20, 24, 11, 23, 7 |
| `kept-in-step copy NOT adopted` | 5, 0, 0, 6, 0 |
| `T-1279 refused again` (refus sans comparaison) | 0, 0, 0, 5, 0 |
| `refused save ... lost nothing` | 4, 0, 0, 1, 0 |
| `FAULT (T-1279)` | 1, 0, 0, 0, 0 |
| `SWEEP ... built from its kept record` | 4, 0, 4, 1, 6 |
| `ONEBODY` | 0 partout |

## Comment suivre un cas soi-même
1. Prendre la clé (position d'un bâtiment, `worldId` d'une escouade, `zone.X.Y`).
2. `grep` cette clé dans `.start`, `.prev` et `.txt`, dans l'ordre du temps.
3. Pour une zone : `FRESH ask` → `EMPTY` / `LOAD-OVERRIDE` → `area save` → `WROTE` ou `refused` → `RECV` d'un autre.
4. Noter `owner=` (place du writer), `holder=`, `bytes=` : une chute vers `bytes=15` est une EMPTY.

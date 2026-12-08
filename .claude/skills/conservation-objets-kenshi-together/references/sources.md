# Sources — ce qui a vraiment été lu (2026-12-08)

Trois niveaux : **page lue** (ouverte et lue) ; **résumé de recherche** (seulement l'extrait d'un moteur de
recherche, la page n'a pas été ouverte ou a refusé) ; **non trouvé**.

## Méthode
- Skill `conseil`, fichier `references/skills-de-siege.md` (dans le dossier personnel des skills) — page lue.

## Web

### Métier
- Brandur Leach, « Implementing Stripe-like Idempotency Keys in Postgres » — https://brandur.org/idempotency-keys —
  **page lue** (clé, phases atomiques, points de reprise, commit avant l'appel extérieur, finisseur, faucheur 24-72 h).
- Stripe, « Designing robust and predictable APIs with idempotency » — https://stripe.com/blog/idempotency ;
  docs https://docs.stripe.com/api/idempotent_requests — résumé de recherche.
- Microsoft, PlayFab Economy v2, Execute Inventory Operations —
  https://learn.microsoft.com/en-us/rest/api/playfab/economy/inventory/execute-inventory-operations ; page inventaire
  https://learn.microsoft.com/en-us/gaming/playfab/features/economy-v2/inventory — résumé de recherche
  (IdempotencyId gardé 14 jours, lot atomique, 50 opérations / 300 objets ; une page plus ancienne dit 10 opérations).
- Valve, Steamworks ISteamInventory — https://partner.steamgames.com/doc/api/ISteamInventory — résumé de recherche
  (id d'instance, ExchangeItems atomique, ConsumeItem web depuis un serveur sûr).
- Wikipedia, « Two-phase commit protocol » — https://en.wikipedia.org/wiki/Two-phase_commit_protocol — **page lue**.

### Ce que font les autres jeux et mods
- MultiUserChest (Valheim), MSchmoecker — https://thunderstore.io/c/valheim/p/MSchmoecker/MultiUserChest —
  **page lue** (« the player currently managing the chest », « only one move will be accepted »).
- Valheim, rapports de copie par coupure de connexion — https://valheimbugs.featureupvote.com/suggestions/160232/ —
  page refusée (403) : résumé de recherche seulement ; fils Steam cités par la recherche, non lus.
- Stardew Valley, verrou des coffres en multijoueur — **non trouvé** (la recherche n'a rien donné de fiable sur le
  mécanisme ; ne pas citer).
- Skyrim Together Reborn, synchronisation des inventaires — **non trouvé**.
- Mods coop de Mount & Blade (BannerlordCoop) — trouvés, mais aucune description de la synchronisation des objets ;
  https://github.com/Bannerlord-Coop-Team/BannerlordCoop — résumé de recherche.
- Kenshi : KenshiCoop (nhoral) https://github.com/nhoral/KenshiCoop et Kenshi-Online (The404Studios) — résumé de
  recherche, rien sur les objets. Shared Wastelands amont : non consulté en ligne (le fork local en est la source).

### Copies connues
- Wikipedia, « Duping (video games) » — https://en.wikipedia.org/wiki/Duping_(video_games) — **page lue**
  (RuneScape 2003, EverQuest II 2005 +20 % en 24 h, Star Wars Galaxies créé/détruit, Phantasy Star Online carte
  mémoire). Le « plus de 2 millions » de RuneScape y est marqué sans source.
- Engadget, « Diablo III gold dupe bug fixed with no rollback » (2013-05-08) —
  https://www.engadget.com/2013-05-08-diablo-iii-gold-dupe-bug-fixed-with-no-rollback.html — **page lue**.
  Tom's Hardware (patch 1.0.8) — page ouverte mais corps absent ; le numéro de patch vient de l'adresse seulement.
- New World 2021 : PC Gamer, GameSpot, NME, Massively OP — résumés de recherche (coupure le 1er nov., 1 200+ bannis,
  98 % retiré, réouverture le 16 nov.). La page PC Gamer ouverte n'avait que le titre.
- RuneScape Classic 2003 — https://runescape.wiki/w/Autorune et wiki — résumé de recherche.
- EVE Online, faille des réacteurs (2008-2009) — Engadget 2009-02-10 et Shacknews — résumé de recherche
  (134 comptes bannis).
- Diablo II, copies et suppression des doublons — diablowiki.net/Dupe refusé (403) ; PlanetDiablo (archive) et
  forums Blizzard — résumé de recherche.
- Minecraft MC-119971 — https://mojira.dev/MC-119971 — **page lue** (relecture d'un morceau pendant son écriture,
  corrigé en 18w30a). MC-247439 (joueur et monde pas sauvés ensemble) — page vide à la lecture : résumé de recherche.
- WoW (copie par le courrier) — **non trouvé** de façon fiable (rapports isolés de joueurs, aucune confirmation).
- Arma (deux clics simultanés sur un conteneur) — résumé de recherche (forum Bohemia), non lu.

## Projet (lu le 2026-12-08)

### Code (lu = lignes lues ; survolé = tête ou bannière)
- `src/coop-plugin/items.cpp` : lu — `ItShowStart`, `ItShowSettleLine`/`ItShowSettleBody` (règlement), `ItOwnerTake`,
  `ItOwnerGive`, `ItTakerAdd`, `ItTakerRemoveExact`, `ItTakerRemove`, `ItPlaceRule`/`ItPlace`, `HovTakerIn`,
  `HovTakerInDone`, `HovTakerAddLined` (deux versions : avant et pendant le chantier gz-packtake), `HovOwnerIn`,
  `HovSay`, `ApplyItemConfirm` (chemins refus / consume / sans section / ok), `ItOwnHandOver`, la fin de
  `ApplyItemRequest` (table pleine), `ItEscrowReturn`, `ItTakerResend`, `ItRcPackSide`/`ItRcPackCarrier`/
  `ItRcPackOtherNamed`/`ItRcPackRefused`. Survolé : en-tête des includes, liste des bannières de section, bannières
  B1 production, intercept boutique, glisser boutique, T-1224 pillage, loot2c, inv5 sol, coffre de joueur, journal de
  l'écrivain, filet inv2a, objets gardés, par1, argent d'escouade.
- `src/coop-plugin/store.cpp` : `OwnHandOverLedger`, `OwnSeqReserve` (lu).
- `src/common/` : `handrec.h` (tête), `itemescrow.h` (tête et ExpireAction), `itemreturn.h` (tête), `rcgive.h`
  (tête, PackClickRefuse), `givewire.h` (tête), `givelate.h` (tête), `showmove.h` (SettleAction, SettleOutcome),
  `endorder.h` (tête, Next), `ownrec.h` (grand livre), `splitdrop.h`, `takeone.h`, `lootroute.h`, `tradewin.h`,
  `tradelock.h`, `groundrec.h`, `boxrec.h`, `boxowner.h`, `cagerec.h`, `invnet.h`, `undoarm.h`, `ownpick.h`,
  `screentake.h` (têtes), `gzpacktake.h` (tête, fichier d'un chantier en cours).
- `src/coop-test` : liste des fichiers seulement ; tests non lus un à un.

### Journal et historique
- Journal de l'hôte `…\Kenshi\mods\Shared Wastelands\shared_wastelands_log.txt` (8 782 lignes) : lignes 5790-5860
  lues, puis recherches ciblées (lignes T-889, grand livre IN/OUT, uid 19461, coffre 882).
- `git log --oneline` (messages des versions 0.3.1 à 0.4.6 et des commits GaroZone/Kenshi Together).
- Note de mémoire du projet (fork, build, publication, rapports de bug, ce qui reste).

### Ce qui n'a pas été trouvé dans le projet
- Pas de dossier `conseil/` ni de `CARTE.md` dans le dépôt au 2026-12-08 : ce skill n'a pas de carte à citer.

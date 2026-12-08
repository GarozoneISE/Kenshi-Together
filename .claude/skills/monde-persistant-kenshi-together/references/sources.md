# Sources du siège « Monde persistant »

*Recherche du 2026-12-08. « Lu » : la page a vraiment été ouverte. « Recherche seule » : vue dans un résultat de
recherche, ou ouverture refusée (402, 403, 404).*

## Web
| Sujet | Lien | État |
|---|---|---|
| Structure d'une sauvegarde Kenshi | https://wiki3.jp/kenshijp/name/Kenshi%E3%81%AE%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB%E6%A7%8B%E6%88%90 | lu |
| Fichiers de zone, grille 0-63 | https://kenshi.wiki/w/Leveldata | recherche seule (404) |
| Fichiers de zone manquants, réparer une escouade | https://steamcommunity.com/app/233860/discussions/1/1696043263491043167 ; https://www.nexusmods.com/kenshi/mods/520 ; https://steamcommunity.com/app/233860/discussions/0/2152098711355805498 | recherche seule |
| Import de Kenshi | https://steamcommunity.com/app/233860/discussions/0/4299320559097282693 | lu |
| Options de l'import | https://steamcommunity.com/app/233860/discussions/1/3280321473016449099 ; https://steamcommunity.com/app/233860/discussions/0/2266941647846438458 | recherche seule |
| Overrides de ville au déchargement | https://steamcommunity.com/app/233860/discussions/2/596268332586385760 | lu |
| RE_Kenshi, sauvegarde au plantage | https://github.com/BFrizzleFoShizzle/RE_Kenshi/wiki/RE_Kenshi-Features | lu |
| Shared Wastelands (amont) | https://steamcommunity.com/sharedfiles/filedetails/?id=3812821104 | lu |
| KenshiCoop | https://github.com/nhoral/KenshiCoop | recherche seule |
| Skyrim Together, ce qui est synchronisé | https://wiki.tiltedphoques.com/tilted-online/general-information/features | lu |
| Skyrim Together, FAQ | https://wiki.tiltedphoques.com/tilted-online/general-information/faq | lu |
| Skyrim Together, chef de groupe et quêtes | https://www.ggrecon.com/guides/skyrim-together-reborn-how-to-download-install-play/ ; https://www.pcgamer.com/co-op-skyrim-is-finally-real-and-works-almost-exactly-how-i-hoped | recherche seule |
| Valheim, patch 0.210.6 | https://www.gamingonlinux.com/2022/08/valheim-gets-patched-to-prevent-the-world-resetting/page=1/ | lu |
| Valheim, fichiers du monde | https://xgamingserver.com/docs/valheim/world-save-files ; https://low.ms/blog/valheim-1-0-patch-notes-server-owners | recherche seule (hébergeurs) |
| Minecraft, format des régions | https://minecraft.wiki/w/Region_file_format | lu |
| Minecraft, autosave | https://minecraft.wiki/w/Autosave | lu |
| Minecraft, entité morte écrite dans le chunk | https://mojira.dev/MC-135552 | lu |
| Minecraft, entité perdue au rechargement | https://mojira.dev/MC-108469 | lu |
| Factorio, désynchronisation | https://wiki.factorio.com/Desynchronization | lu |
| Skyrim, remise à zéro des cellules | https://ck.uesp.net/wiki/Cell_Reset | recherche seule (403) |
| Event sourcing | https://martinfowler.com/eaaDev/EventSourcing.html | lu |
| Files are hard | https://danluu.com/file-consistency/ | lu |
| ext4 and data loss | https://lwn.net/Articles/322823/ | lu |
| Horloges de Lamport | https://en.wikipedia.org/wiki/Lamport_timestamp | lu |
| Duplications Diablo II / WoW | https://gamespy-archives.quaddicted.com/sites/www.planetdiablo.com/features/articles/dupeqa/index.html ; https://www.gosugamers.net/wow/news/2736-duping-in-world-of-warcraft ; https://diablo2.diablowiki.net/Blizzard_vs._Hacked_Items | recherche seule |

**Non trouvé** : ce que Kenshi écrit au déchargement d'une zone ; l'intervalle d'autosave de Kenshi ; une doc
officielle du format ; `session.lock` de Minecraft ; les références persistantes de Bethesda.

## Projet (lu le 2026-12-08)
- `conseil/CARTE.md`, `CONSEIL.md`, `REGISTRE.md`, `DECISIONS.md`, `BOUSSOLE.md` (en partie).
- `src/common/zonerec.h` (lignes 150-315 : porte du périmé, refus, EMPTY, lecture servie).
- `src/common/areafresh.h` (en-tête ; `LeaseEmptyMayPublish` ; `ServerBaseJudge` ligne 749).
- `src/common/areastate.h`, `areafile.h`, `arearec.h`, `areadrop.h`, `mirrorkeep.h`, `keptwire.h`, `emptytown.h` (en-têtes).
- `src/common/boxrec.h`, `piecerec.h` (en-tête et règle du serveur, lignes 62-66), `cagerec.h`, `doorrec.h`,
  `bldgrec.h`, `groundrec.h` (GroundAcceptRule), `boxowner.h`, `uidkeep.h`, `onebody.h`, `squadevent.h`,
  `gzjobkeep.h` (lignes 1-60) : en-têtes.
- `src/coop-plugin/store.cpp` : 5657-5690 (EMPTY), 8152-8171 (OneBodyJudge), 17380-17490 (refus et adoption),
  17590-17712 (sauvegarde d'une zone), 24860-24900 (lecture servie), 43014 et 43186 (balayage).
- `src/coop-plugin/build.cpp` : 17093 (P18 owner change), 17207 (BdJobKeepTick).
- `src/coop-plugin/ownstore.h` (en-tête).
- `src/coop-store/store_main.cpp` : 6356-6375 (WriteTempFile, SwapIn), 6425-6445 (rotation `.prev`), 1824 (`.prev`).
- Noms des tests dans `src/coop-test/suite.h` (`t_t609_*`, `t_t1129_*`, `t_t1279_*`, `t_t1391*`, `t_gz_onebody_*`,
  `t_gz_jobkeep_*`).

## Disque et journaux (mesurés le 2026-12-08)
- `%LOCALAPPDATA%\kenshi\Shared Wastelands\worlds\world 1\` et son `mirror-k5823180f4c861e72\` : comptes par type.
- `%LOCALAPPDATA%\kenshi\Shared Wastelands\players\mp-world_1-404d724c\` : liste des fichiers.
- `%LOCALAPPDATA%\kenshi\save\` : liste des profils, `_current1\`.
- Journaux de l'hôte : `shared_wastelands_log.start.txt`, `.prev.txt`, `.txt` (2026-12-08), `.1.txt`,
  `.1.prev.txt` (2026-12-07). Recherches ciblées (zone 20.31, mine 42249, uid 19727, FAULT, SWEEP, ONEBODY, EMPTY).
- Pas lu : les journaux de l'ami (nécessaires pour la cause 3 du cas 1).

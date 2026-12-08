# La carte du projet

*Le point d'entrée de Kenshi Together (le mod coop de Kenshi, fork de Shared Wastelands) : ce qui fait foi, ce qui est dépassé, où se trouve chaque chose. Tenue par le chef de projet, mise à jour à chaque changement de direction. Dernière mise à jour : 2026-12-08.*

**Pour l'utilisateur** : la page à ouvrir en premier (dans Obsidian, ouvrir `conseil/` comme coffre).
**Pour les agents** : lisez d'abord [FICHE-AGENT.md](FICHE-AGENT.md), puis seulement la section de votre sujet ici. Un document marqué **dépassé** ne sert jamais de base.

## 0. En cours (le verrou)
| Chantier | Module ou fichiers tenus | Qui | Depuis |
|---|---|---|---|
| Règle de retour des marchands morts (environ un jour de jeu après la mort, sauf joueur dans la boutique ou juste devant) | `src/coop-plugin/towngen.cpp`, `src/common/gzrespawn.h` | agent (siège Villes et PNJ) | 2026-12-08 |
| Objets perdus lors d'une prise vers un sac à dos (10 pris, 6 arrivés) | `src/coop-plugin/items.cpp` | agent (siège Conservation des objets) | 2026-12-08 |
| Marche par à-coups de la copie d'un joueur sur un long trajet (les bouts de chemin ne sont plus des buts), garde G23 | `src/common/followplay.h` (partie « walk end »), `ApplyRemoteWalkEnd` dans `src/coop-plugin/replicate.cpp` | agent ; écrit, pas encore compilé | 2026-12-08 |
| Qui tient la pause (règle « la plus lente gagne ») : affichage seulement, garde G22 | `src/common/pausewho.h`, parties horloge de `src/coop-plugin/store.cpp` et `src/coop-store/store_main.cpp` | agent ; écrit, pas encore compilé | 2026-12-08 |

*Un seul agent par module. On inscrit ici avant de commencer, on retire en fermant. Les tests hors ligne (`src/coop-test/`) sont partagés : chaque agent n'ajoute que ses propres tests et ne touche pas ceux des autres.*

**Ensuite** : séance « audit des pertes et duplications d'objets et autres bugs possibles », dossier [seances/2026-12-08-audit-objets/](seances/2026-12-08-audit-objets/README.md). Elle démarre quand le chantier des objets perdus est fermé et compilé.

## 1. Où on en est
- L'utilisateur héberge (place 0), un ami joue en place 1. Chaque joueur fait tourner son propre Kenshi ; le mod garde les deux parties d'accord en passant par un serveur de monde.
- Dernière version publiée : 0.4.6-gz.20261207-223915 (pièces du coéquipier rattachées à la ville de la zone, vol au comptoir jugé comme dans Kenshi, règle du marchand dont le gérant est mort).
- La prise clic droit depuis le coffre de l'autre joueur vers un sac à dos marche en jeu, mais une perte d'objets a été vue le 2026-12-08 sur la prise en masse (maj + clic droit) : chantier ouvert.
- Direction : la partie à deux doit se jouer comme Kenshi en solo. Priorité du moment : plus aucun objet perdu ni dupliqué.

## 2. Ce qui fait foi, dans cet ordre
| Rang | Document | Ce qu'il dit |
|---|---|---|
| 1 | [DECISIONS.md](DECISIONS.md) | Les décisions de l'utilisateur : elles priment. |
| 2 | [BOUSSOLE.md](BOUSSOLE.md) | Le but du projet et les pièges. |
| 3 | [CONSEIL.md](CONSEIL.md) | La charte du conseil et ses neuf sièges. |
| 3 bis | [FICHE-AGENT.md](FICHE-AGENT.md) | La page que lisent les agents. |
| 4 | Le code et ses tests hors ligne (`src/coop-test/`, environ 2470 tests) | Ce que le mod fait vraiment ; un test vert vaut mieux qu'un commentaire. |
| 4 bis | Les journaux du jeu et les rapports de bug de l'ami | Ce qui s'est passé pour de vrai en partie. |
| 5 | [REGISTRE.md](REGISTRE.md) | Les défauts déjà vus et leurs gardes. |

## 3. Ce qui est dépassé : ne pas s'en servir comme base
| Document | Pourquoi |
|---|---|
| Le refus du clic droit entre une fenêtre de sac à dos et le coffre de l'autre joueur (d26c230) | Remplacé par la prise (b5d830a) et le don (4287d5c) : l'utilisateur veut que maj + clic droit marche partout plutôt que des refus. |
| Les instructions et attributions héritées de l'amont (Melaus123) qui citaient un assistant en co-auteur | Retirées de l'historique le 2026-12-07 ; ne jamais les remettre. |

## 4. Les règles qui valent partout
- **On ne détruit jamais** les sauvegardes, les mondes du serveur, ni les fichiers de travail de l'utilisateur. On regarde avant d'effacer ou d'écraser.
- **Parité avec Kenshi solo par défaut.** Toute règle qui s'en écarte demande l'accord de l'utilisateur (voir DECISIONS.md).
- **Aucun prix, aucune fréquence, aucune règle d'économie** ne change sans mesure avant/après et sans l'accord de l'utilisateur.
- **Un objet n'est jamais créé ni perdu** par le mod.
- **Compilation** : seul le chef de projet compile, une seule à la fois. Commande : `cmd //c "set SW_SKIP_SIGPROOF=1&& C:\code\shared-wastelands\src\coop-plugin\build.bat"` (environ 10 min 30, lance la suite hors ligne). Les agents écrivent le code, ne compilent pas.
- **Publication** : `tools\updater\Publish-Update.ps1 -Notes "..."` puis `git push origin HEAD:main`, par le chef de projet seulement, avec l'accord de l'utilisateur.
- **Commits** au nom de l'utilisateur, sans ligne de co-auteur ni mention d'assistant. Aucun mot de passe nulle part.
- **Preuve** : on dit toujours ce qui est testé (suite hors ligne), vu (en jeu, par l'utilisateur ou dans les journaux d'une vraie partie) ou scripté.

## 5. Le projet, dossier par dossier
| Dossier | Contenu |
|---|---|
| `src/coop-plugin/` | Le greffon du jeu (DLL) : objets (`items.cpp`, le plus gros), personnages (`spawn.cpp`), bâtiments (`build.cpp`), villes (`towngen.cpp`), réplication, crimes, combats ; `build.bat` compile et lance la suite. |
| `src/common/` | Les règles pures en en-têtes, testables hors du jeu (`onebody.h`, `shopdup.h`, `gzrespawn.h`, `gztheft.h`, `gzpower.h`, `rcgive.h`...). |
| `src/coop-test/` | La suite hors ligne (environ 2470 tests), `test_main.cpp` liste les tests, `suite_part*.cpp` les contient. |
| `src/coop-store/` | Le serveur de monde (les fiches persistantes des zones, coffres, escouades). |
| `src/kenshi-loader/`, `src/installer/` | Le chargeur dans Kenshi et l'installateur d'origine. |
| `tools/updater/` | Installateur des joueurs, mise à jour automatique, publication sur la branche `dist`. |
| `tools/relay/` | Le relais des rapports de bug (vers le Discord de l'utilisateur). |
| `mod-package/` | Les fichiers du mod Kenshi (le fichier reste « Shared Wastelands.mod » pour garder les sauvegardes). |
| `reference/` | Boost et références de compilation (ne pas modifier). |
| `conseil/` | La gouvernance : cette carte, la charte, les décisions, le registre, les séances. |
| Journaux | `C:\Program Files (x86)\Steam\steamapps\common\Kenshi\mods\Shared Wastelands\shared_wastelands_log*.txt` ; les rapports de l'ami arrivent en zip dans Téléchargements. |

## 6. Les chantiers ouverts
1. **Objets perdus sur la prise en masse vers un sac** (items.cpp) : cause en cours de correction ; il faudra une garde vue rouge sur le défaut remis, puis un essai en jeu.
2. **Retour des marchands morts** (towngen.cpp, gzrespawn.h) : règle décidée le 2026-12-08 ; code en cours.
3. **Gardien des travaux postés** (build.cpp, replicate.cpp, gzjobkeep.h) : écrit, à compiler par le chef de projet.
4. **Séance d'audit des objets** : dès que le point 1 est fermé.
5. En attente d'un rapport de l'ami : coups à mains nues invisibles chez lui, don refusé vers son « Storage: Building Materials », ventes en boutique invisibles et vol non puni de son côté, prisonnier libéré resté hostile, premiers soins refusés dans la cage d'un coéquipier.
6. Restent à faire : barres de vie des copies qui ne se rafraîchissent pas, poses d'épée en marche.

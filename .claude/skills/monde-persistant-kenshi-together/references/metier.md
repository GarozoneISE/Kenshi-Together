# Le métier : un monde persistant, partagé, chargé par zones

*Chaque point dit sa source (voir `sources.md`) et si la page a été lue ou seulement vue dans une recherche.*

## 1. Kenshi lui-même
- **Une sauvegarde = un dossier** : `platoon\` (un fichier par escouade, `(faction)_(numéro).platoon`),
  `zone\` (`zone.X.Y.zone`, les constructions et l'état des bâtiments de la zone), `quick.save` (le reste).
  Wiki communautaire japonais, lu. Vérifié sur disque chez l'hôte (`save\_current1\` contient `platoon` et `zone`).
- **Grille de zones 0 à 63** ; un fichier de zone est réécrit quand la zone change ; un fichier manquant est listé
  dans `save.cfg` et se répare en recopiant celui d'une sauvegarde plus ancienne. Résultats de recherche seulement
  (kenshi.wiki renvoyait 404, fils Steam et Nexus).
- **Kenshi n'écrit pas le fichier d'une zone vide** : `saveLevelData` efface l'ancien fichier et met « a un fichier »
  à 0 quand la zone n'a rien à garder. Source : décompilation du projet, citée dans `src/common/zonerec.h:280-286`
  (`build/decomp_36dca0.txt:263-291`). C'est la raison d'être des fiches EMPTY du mod.
- **L'import** reconstruit la carte (lieux visités, propriété des villes perdus) mais garde les personnages, et
  restaure garnisons et marchands si leur platoon existe encore ; les prisonniers restent prisonniers. Joueurs,
  pas développeurs ; fil Steam lu. Les options d'import (bâtiments, recherche, PNJ morts, relations) : recherche seule.
- **Les overrides de ville** ne prennent effet qu'une fois la ville déchargée (un joueur, fil Steam lu).
- **RE_Kenshi** peut forcer une sauvegarde quand il détecte un plantage (page Features, lue).
- **Non trouvé** : ce que Kenshi écrit au déchargement d'une zone par rapport à la seule sauvegarde ; l'intervalle
  d'autosave ; une doc officielle du format.

## 2. Les mods coop de jeux solo
- **Shared Wastelands (amont)** : le monde vit sur le serveur de l'hôte, chaque joueur fait tourner ses escouades ;
  l'hôte peut remettre le monde à zéro en gardant personnages, argent, recherche, équipement, carte, réputations, et
  les bâtiments au choix. L'auteur écrit que les données rangées en plusieurs endroits causent beaucoup de bugs et
  que les réunir est sa priorité. Commentaires : factions restées hostiles après une remise à zéro, livres disparus
  au banc de recherche. Page Workshop, lue.
- **KenshiCoop (nhoral)** : l'hôte a l'autorité sur le monde et l'envoie à la connexion. Recherche seule.
- **Skyrim Together Reborn** (page Features officielle, lue) : contenu des coffres, quêtes, serrures et portes
  synchronisés ; *« Dropping items on the ground is synced, someone else picking it up isn't synced »* ; maisons
  vanilla non synchronisées, volontairement ; le serveur tient le temps du monde. FAQ (lue) : les mods ne se
  synchronisent « que par accident ».
- **Valheim** (patch 0.210.6, lu via GamingOnLinux) : sauvegarde après le sommeil ou toutes les 30 min ; réglable
  sur serveur dédié ; copies de secours à 2 h et 12 h (4 gardées sur dédié) ; correctif d'un plantage pendant la
  sauvegarde qui pouvait corrompre le monde ; **sauvegarde désactivée** si le monde est corrompu ou d'une version
  incompatible. Fichiers `.db` + `.fwl` et copies `.old` : sources d'hébergeurs seulement.
- **Minecraft** : une région `.mca` = 32×32 chunks, secteurs de 4 Kio, une table des emplacements et une table des
  dates de dernière écriture de chaque chunk (wiki, lu) ; autosave toutes les 6000 ticks (5 min) et à l'ouverture du
  menu pause en Java (wiki, lu). Bugs lus sur le suivi officiel : **MC-135552** (une entité tuée dans le tick où son
  chunk est sauvegardé et déchargé est écrite dans le chunk ; le drapeau « mort » n'étant pas gardé, elle revient
  vivante, uid en double) et **MC-108469** (une entité passée dans un autre chunk n'est pas sauvegardée dans le bon et
  disparaît au rechargement) ; les deux corrigés en 20w45a.
- **Factorio** (wiki, lu) : lockstep déterministe, chaque client simule chaque tick à l'identique ; en cas de
  désaccord, le client se déconnecte et retélécharge l'état du serveur ; le rapport contient les deux copies.

## 3. Le savoir-faire général
- **Remise à zéro par règle** (Skyrim, recherche seule, page refusée en 403) : une cellule se remet à zéro après
  10 jours si elle n'a pas été nettoyée, 30 jours si elle l'a été, et seulement quand on y rentre. *Leçon :* une
  remise à zéro est une règle écrite, jamais un accident de chargement.
- **Event sourcing** (Martin Fowler, lu) : tous les changements sont gardés comme une suite d'événements ; on
  reconstruit l'état en rejouant le journal ; un instantané évite de tout rejouer. *Pour le mod :* les fiches sont
  des instantanés ; la file de sortie, `own.sent` et `pp.handover` jouent le rôle du journal.
- **Écrire un fichier sans le perdre** (Dan Luu « Files are hard », lu ; LWN « ext4 and data loss », lu) : le
  renommage n'est atomique qu'en marche normale, pas à travers une coupure ; sans vidage, un fichier réécrit puis
  renommé peut être vide après un plantage ; il faut vider le fichier (fsync, sous Windows FlushFileBuffers) avant le
  renommage. L'étude citée par Dan Luu trouve de tels bugs dans la plupart des logiciels testés (LevelDB, git…).
- **Ordre sans horloge commune** (horloges de Lamport, Wikipédia, lu) : à chaque réception, horloge = max(locale,
  reçue) + 1 ; si a précède b alors C(a) < C(b), mais l'inverse ne prouve rien. *Pour le mod :* le numéro `seq` du
  serveur et `writtenAt = max(maintenant, dernier + 1)` ; le compare-and-set sur la base.
- **Duplications dans les jeux en ligne** (Diablo II, WoW ; recherche seule) : des fenêtres de plantage, de lag ou
  d'échange où client et serveur divergent ; Blizzard cherchait puis supprimait les copies. Aucune explication
  technique citable trouvée.
- **Non couvert** par la recherche : références persistantes ou temporaires de Bethesda, `session.lock` de
  Minecraft, migration des sauvegardes entre versions, horloges monotones, identifiants stables contre pointeurs.
  Ce que le skill en dit vient du projet lui-même.

## 4. Les pièges, rangés
| Piège | Exemple ailleurs | Exemple ici |
|---|---|---|
| Zone rebâtie depuis la base, changements du joueur perdus | import de Kenshi (voulu) | mine de 20.31 (cas 1) |
| Entité ressuscitée ou en double après rechargement | MC-135552 | prisonnier (cas 2), bandits (cas 4, hypothèse) |
| Entité perdue parce qu'écrite au mauvais endroit | MC-108469 | une revendication rangée seulement dans le fichier de zone |
| Pointeur vers un objet rebâti | — | travail posté qui vise l'ancienne mine (`gzjobkeep.h`) |
| Écriture d'un non-writer perdue | Skyrim Together, le ramassage au sol | sauvegarde de zone refusée (cas 1 et 3) |
| Écriture partielle | ext4, fichiers vides après coupure | serveur : renommage sans vidage, protégé par somme de contrôle et `.prev` |
| Horloges | Lamport | ordre par `seq`, pas par l'heure des PC |
| Sauvegarder un état faux | Valheim refuse d'écrire un monde corrompu | EMPTY d'un holder qui n'avait rien chargé (cas 1) |

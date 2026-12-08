# Le métier de la conservation des objets, et ses pièges

Pour chaque point : ce que font les gens du métier, l'exemple nommé, et où en est Kenshi Together. Les sources sont
dans `sources.md` ; ce qui vient d'un résumé de recherche et non d'une page lue y est signalé.

## 1. Le métier

### Un seul juge par objet (serveur autoritaire)
Dans un jeu en ligne, le serveur seul décide qui a quoi ; le client demande. Dans une coop de jeu solo, il n'y a
pas de serveur : on désigne un juge par conteneur.
- **MultiUserChest (Valheim)** : chaque geste sur un coffre partagé est envoyé au joueur « qui gère le coffre », qui
  décide et renvoie le résultat ; si deux joueurs bougent le même objet en même temps, « only one move will be
  accepted ». La page ne dit rien des déconnexions.
- **Kenshi Together** : un écrivain par personnage, coffre, carré de sol, décidé de la carte des zones commune ;
  sans écrivain sûr, refus (`boxowner.h`). C'est la même idée que MultiUserChest, plus une ligne durable.

### Une transaction en deux temps, avec un journal écrit avant chaque message
La validation en deux phases : le coordinateur demande « peux-tu ? », chacun prépare et écrit son journal sur disque
**avant** de répondre ; on ne valide que si tous ont dit oui. Faiblesse connue : si le coordinateur meurt après les
« oui », les participants restent bloqués jusqu'à son retour ; la reprise lit le journal.
- **Kenshi Together** : `held` chez le détenteur avant la confirmation, `in` chez le receveur avant l'ajout,
  séquestre pendant l'attente, QUERY/VERDICT au retour. Le « blocage » est assumé : l'objet attend en séquestre,
  l'horloge ne tourne que lien ouvert.

### Des demandes qu'on peut rejouer sans effet de plus (idempotence)
- **Stripe / Brandur Leach** : le client envoie une clé unique ; le serveur garde le résultat de la première demande
  pour cette clé. Les phases locales sont atomiques ; chaque appel extérieur est précédé d'un point de reprise
  écrit ; après un plantage, la même clé reprend au dernier point. Un « finisseur » pousse au bout les demandes
  abandonnées ; un « faucheur » efface les clés après 24 à 72 h.
- **PlayFab Economy v2** : `IdempotencyId` sur les opérations d'inventaire, gardé 14 jours ; même id pour deux types
  de demande = erreur ; un lot d'opérations est atomique (une échoue, tout est annulé).
- **Kenshi Together** : id de transfert (demandeur, numéro, détenteur), numéros repartant d'une base au hasard à
  chaque lancement ; table « done » (64) et renvoi des PLACED (32) dans `itemescrow.h`.

### Un identifiant par objet
- **Steam Inventory** : chaque objet a un id d'instance ; `ExchangeItems` est atomique (recette fausse = rien ne
  change) ; la consommation côté web ne s'appelle que depuis un serveur sûr.
- **Diablo II** : les copies gardaient l'id de l'original ; Blizzard a fait scanner les personnages et supprimer
  les doublons d'un même objet (rapporté par des sites de fans citant Blizzard).
- **Kenshi Together** : le moteur n'a pas d'id d'objet. L'identité, c'est la case et tous les champs
  (`HovItemIs`, `ItGiveSameItem`). D'où la règle : on retire un objet *précis* (pointeur + quantité), jamais « ce qui
  est à la case ».

### Un grand livre et des comptes qui se rapprochent
- **Star Wars Galaxies** : une copie de monnaie a été trouvée en comparant l'argent créé et l'argent détruit
  (Wikipedia, « Duping »).
- **EverQuest II (2005)** : une copie de monnaie a gonflé la masse d'environ 20 % en 24 h (même source).
- **Kenshi Together** : `pp.ledger` (une ligne par remise réussie, 512 dernières lignes), registre d'ids dans chaque
  enregistrement de coffre (`itemreturn.h`), compteurs dans le jeton REPORT. Pas de rapprochement automatique
  « créé / détruit » entre les deux jeux : c'est un manque, pas une faute.

### Quand ça casse quand même
- **Diablo III (mai 2013)** : copie d'or par l'hôtel des ventes ; hôtel des ventes coupé, correctif en ~30 min,
  pas de retour en arrière général, traitement compte par compte.
- **New World (nov. 2021)** : tous les transferts de richesse coupés le 1er novembre, plus de 1 200 bannis, 98 % de
  la valeur copiée retirée, réouverture le 16 novembre ; un premier correctif a créé une nouvelle copie.
- **RuneScape Classic (7 nov. 2003)** : copie d'objets non empilables (chapeaux de fête) via un programme tiers ;
  le chiffre de « plus de 2 millions » de copies est sans source sur Wikipedia.
- **EVE Online (2008)** : faille des réacteurs de station, 134 comptes bannis, stations détruites par CCP.
- *Pour nous* : à deux joueurs, la « crise » est un rapport de bug. La réponse du métier reste valable : couper la
  route fautive (refus clair) plutôt que la laisser copier, corriger, puis réparer l'objet perdu à la main.

## 2. Les familles de pièges

| Famille | Exemple connu | Garde dans Kenshi Together | Reste ouvert |
|---|---|---|---|
| Lot partiellement raté après validation | PlayFab évite par l'atomicité | Règlement par unité (rcGive) ; `gzpacktake.h` : jamais « yes » sans ajout | Incident 2026-12-08 |
| Nouvel essai sans idempotence | Stripe : double débit sans clé | Id de transfert ; table done ; renvoi de PLACED | Le numéro seul ne suffit pas entre deux lancements (d'où le triplet) |
| Délai qui règle « oui » | New World : copies liées au décalage dans les échanges (récit non confirmé) | 10 s → séquestre ; un don non révoqué « reste » ; horloge arrêtée lien coupé | Séquestre muet 5 min → rendu = copie possible (D6, voulu) |
| Plantage entre deux étapes | Minecraft MC-119971 (relecture d'un morceau pendant son écriture) | Lignes `held`/`in` écrites avant ; seq E réservée ; verdict gelé | `HovOwnerIn` sans ligne → copie possible |
| Inventaire plein / pas de case | — | Refus avant de bouger ; ordre de fin ; `ItPlace` sans fusion | `ItShowStart` « LOST » ; sac plein (chantier en cours) |
| Empilement / fusion | cell1 : le repli fusionnait et détruisait | `ItPlace` ne fusionne jamais ; `splitdrop.h` ; `ItGiveFullMerge` compté | Sac « une unité par case » : une pile devient N demandes |
| Zone déchargée en plein transfert | Minecraft (bords de morceaux) | Pont de désactivation de zone ; RETURN à l'écrivain actuel ; « box zone-gone » | Hold dont le coffre n'est ni écrit ni chargé : perdu à la sauvegarde (`endorder.h`) |
| Deux joueurs sur le même conteneur | Arma : deux clics simultanés → deux objets (forum) | Un écrivain tranche ; le perdant est remis ; journal du coffre au changement d'écrivain | — |
| Déconnexion en plein transfert | Valheim : retirer d'un coffre en coupant la connexion (rapports de joueurs) | Séquestre, renvoi à la reconnexion, horloge du donneur arrêtée pendant son absence | Ramassage au sol sans ligne de remise |
| Sauvegarde / rechargement (retour en arrière) | Diablo II, Phantasy Star Online (personnage local) ; Minecraft MC-247439 (joueur et monde pas sauvés ensemble) | Verdict selon la seq E du dernier enregistrement chargé ; un chargement une seule fois (onebody.h) | — |
| Ordre des messages | — | Confirm tardif → route dédiée (`ItLateTakePlace`, `givelate.h`) ; deux phases ouvertes avant la réponse | — |
| Écritures directes du moteur sans crochet | — | Filet de sécurité (`invnet.h`) | Sacs portés hors filet |
| Argent qui bouge deux fois | P6o (achat payé deux fois) | Rien au succès ; remboursement exact à l'annulation | — |

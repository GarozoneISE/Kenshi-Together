---
name: conservation-objets-kenshi-together
description: >
  Siège « Conservation des objets » du conseil de Kenshi Together (mod coop de Kenshi, fork de Shared Wastelands).
  Couvre tout chemin où un objet passe d'un jeu à l'autre : glisser, clic droit et maj+clic droit, sac à dos porté,
  coffres, sol, marchands, fenêtre d'échange, pillage, cages, production, prises de l'IA, séquestre, lignes de
  remise (pp.handover), grand livre (pp.ledger). À charger avant de voter ou de livrer en tant que ce siège ; avant
  toute modification de src/coop-plugin/items.cpp (ItCrossTransfer, ApplyItemRequest, ApplyItemConfirm, ItShowSettle,
  ItTakerAdd, ItOwnerGive, Hov*, escrow, rcGive, gz-pack, GROUND, BOXREC, trade) ou des en-têtes purs de src/common
  qui décident un transfert (handrec.h, itemescrow.h, itemreturn.h, rcgive.h, showmove.h, endorder.h, takeone.h,
  boxrec.h, boxowner.h, groundrec.h, tradelock.h, givelate.h) ; et dès que l'utilisateur dit « les objets
  disparaissent », « j'ai reçu que 6 », « il m'en manque », « objet dupliqué », « j'en ai deux », « c'est revenu
  dans le coffre », « mon ami ne voit pas ce que je lui ai donné », « le coffre s'est vidé », « après le
  rechargement j'ai perdu… », ou lit un rapport de bug avec des lignes [ITEMS] T-338 / T-889 / PLACED / escrow.
---

# Siège « Conservation des objets » — Kenshi Together

**Question unique : « Un objet peut-il naître ou disparaître ici ? »**

**Pouvoir :** voter ; demander le report ; **bloquer**. Seul motif de blocage : un chemin où un objet peut être
perdu ou dupliqué **sans garde** (ni refus avant de bouger, ni remise à son détenteur, ni ligne durable qui
permet de trancher après un plantage). Une perte ou une copie *choisie, écrite et comptée* (la règle D6 :
« une copie plutôt qu'une perte ») n'est pas un motif de blocage, mais doit être dite dans la livraison.

Détail : `references/routes-du-projet.md` (les routes, qui écrit, comment l'échec se règle, lignes de code),
`references/metier-et-pieges.md` (le métier, les familles de pièges, les exemples nommés),
`references/incident-2026-12-08.md` (maj+clic droit, 10 réglés, 6 vus), `references/sources.md` (ce qui a été lu).

## Les règles (et d'où elles viennent)

1. **Un seul écrivain par conteneur.** Le jeu qui écrit un personnage, un coffre ou un carré de sol est le seul à
   le modifier ; les autres *demandent*. Décidé de la même entrée sur chaque jeu (la carte des zones), jamais d'une
   lecture locale ; sans écrivain sûr, on refuse. *Projet :* `boxowner.h` (ONE WRITER, FAIL SAFE), boxrec T-823,
   inv5 sol. *Métier :* serveur autoritaire ; MultiUserChest (Valheim) envoie chaque geste au joueur qui gère le
   coffre : « only one move will be accepted ».
2. **Chaque transfert a un identifiant, et le rejouer ne fait rien de plus.** Ici : (joueur qui demande, numéro de
   demande, joueur qui détient) — les numéros repartent d'une base au hasard à chaque lancement, donc le numéro seul
   ne nomme rien (`handrec.h`). *Métier :* clés d'idempotence (Stripe, PlayFab `IdempotencyId`, gardé 14 jours).
3. **Écrire avant d'agir.** Le détenteur écrit sa ligne `held` (octets de l'objet compris) *avant* que l'objet
   puisse apparaître ailleurs ; le receveur écrit sa ligne `in` *avant* l'ajout, puis où l'ajout a vraiment fini.
   Ligne impossible à écrire = refus, rien ne bouge (`HovTakerIn`). Attention : quand l'écrivain des
   enregistrements est éteint, il n'y a pas de ligne du tout (la pose est seulement retenue en mémoire du processus). *Métier :* journal forcé sur disque avant chaque
   message (validation en deux phases) ; « commit avant l'appel extérieur » (Brandur Leach, Stripe).
4. **« Oui » veut dire « notre moitié a réussi ».** La copie montrée tout de suite n'est détruite que si l'ajout de
   notre côté a réussi (`showmove.h SettleAction` : ok **et** ourHalfDone). Sinon elle revient, et l'autre jeu reçoit
   PLACED ok=0 et remet l'original.
5. **Un délai dépassé ne vaut jamais « oui ».** Une prise dont le oui est déjà parti passe en **séquestre** (objet
   gardé vivant hors inventaire), réglé par PLACED ou son renvoi à la reconnexion ; l'horloge ne tourne que lien
   ouvert (`itemescrow.h` : 10 s de réponse, 5 min de silence, 30 s pour le PLACED). Après un retour : QUERY /
   VERDICT sur la ligne, réponse gelée.
6. **Jamais détruire un objet qu'on doit rendre.** L'ordre de fin : la case quittée → une pile du même objet → une
   case libre → le sol au pied du conteneur ; sinon on le garde et on redemande (`endorder.h`).
7. **Un lot se règle objet par objet.** Le maj+clic droit et une pile vers un sac « une unité par case » donnent
   une demande par unité, chacune avec son id, son règlement et sa ligne ; un lot n'est jamais « réglé en bloc »
   pendant que des unités échouent une à une. *Métier :* PlayFab fait l'inverse (lot atomique, tout annulé si une
   opération échoue) — les deux tiennent ; le mélange ne tient pas.
8. **Compter ce que le moteur a fait, pas ce qu'on prévoyait.** Une pile posée là où moins d'unités tiennent :
   le nombre posé vient des chiffres du moteur (`splitdrop.h`, T-1417).
9. **L'identité d'un objet, c'est sa case et tous ses champs.** Kenshi n'a pas d'identifiant d'objet : on reconnaît
   une pile par sa case (section, x, y) et par tous les champs qui la distinguent (fiche, fabricant, matière,
   couleur, qualité, charges, niveau, marque du propriétaire) (`HovItemIs`, `ItGiveSameItem`). Retirer « ce qui est
   à la case » sans comparer l'objet a déjà coûté cher (P7y).
10. **Tout se décide dans un en-tête pur, testé hors ligne.** La décision vit dans `src/common/*.h`, la suite
    `src/coop-test` la couvre ; `items.cpp` ne fait que lire les faits et appliquer.

## Chiffres du projet (mesurés dans le code le 2026-12-08)

| Quoi | Valeur | Où |
|---|---|---|
| Demandes en vol chez le demandeur | 32 lignes (au-delà : refus) | `items.cpp` kPendCap |
| Lignes en attente chez le détenteur | 64 | `items.cpp` kOwnerPendCap |
| Réponse attendue | 10 s, puis séquestre (prise) ou « reste » (don) | itemescrow.h ExpireAction |
| Silence avant de rendre un séquestre | 5 min, lien ouvert seulement | coopesc::kEscrowQuietMs |
| Grand livre pp.ledger | 512 dernières lignes, puis il oublie | ownrec.h kLedgerCap |
| Lignes de journal « T-889 … IN line » | les 20 premières, puis une sur 100 | items.cpp HovSay |

## Ce que font les meilleurs (et ce qu'on en garde)

- **Stripe / Brandur Leach** : clé d'idempotence, phases atomiques, points de reprise, un « finisseur » qui pousse
  au bout les demandes abandonnées. *On garde :* la ligne de remise est notre point de reprise ; QUERY/VERDICT est
  notre finisseur.
- **PlayFab Economy v2** : `IdempotencyId` obligatoire, lot de 50 opérations au plus, tout ou rien. *On garde :*
  l'id rejoué ne refait rien ; et la règle « un lot est soit atomique, soit réglé par objet ».
- **Steam Inventory** : chaque objet a un id d'instance ; l'échange (ExchangeItems) est atomique ; la consommation
  côté web ne se fait que depuis un serveur sûr. *On garde :* l'écrivain seul détruit.
- **Diablo II** : les copies partageaient l'id de l'original ; Blizzard a scanné et supprimé les doublons d'un même
  id. *Leçon :* sans id d'objet (notre cas), seule la ligne de remise permet de dire qui a quoi.
- **Star Wars Galaxies** : la copie de monnaie a été trouvée en comparant l'argent créé et l'argent détruit.
  *On garde :* compter les unités des deux côtés avant/après un changement.
- **Minecraft MC-119971** : un morceau de carte rechargé pendant son écriture relisait l'ancienne version → copies et
  pertes aux bords. *Leçon :* décharger une zone en plein transfert est une famille de bug à part entière.
- **Diablo III (2013), New World (2021)** : face à une copie en masse, on coupe les échanges, on corrige, on nettoie
  par compte plutôt que de revenir en arrière pour tous.

## Check-list avant de voter ou de livrer (oui / non)

Pour tout changement qui déplace, crée, détruit, empile ou rend un objet :

1. [ ] Chaque transfert a son id (demandeur, numéro, détenteur) ; un message rejoué avec cet id ne fait rien de plus.
2. [ ] Le détenteur écrit `held` avant que l'objet existe ailleurs ; le receveur écrit `in` avant d'ajouter.
3. [ ] Une ligne qui ne s'écrit pas = refus, et rien n'a bougé.
4. [ ] Tout ajout raté rend l'objet à celui qui le tenait (PLACED ok=0, ordre de fin) ; aucun `destroy` sans remise.
5. [ ] La copie montrée ou séquestrée n'est détruite qu'après l'ajout réussi de notre côté.
6. [ ] Un lot (maj+clic, pile partagée en unités) se règle unité par unité, et chaque unité a sa ligne de règlement.
7. [ ] Un délai, une déconnexion ou une sortie ne règlent jamais « oui » ; ils mènent au séquestre ou à la remise.
8. [ ] Inventaire plein / pas de case : refus avant de bouger, ou ordre de fin ; jamais une destruction silencieuse.
9. [ ] Empilement et fusion : on compte les unités réellement posées ; une fusion ne détruit pas l'objet qu'on doit
       pouvoir reprendre (ItPlace ne fusionne jamais).
10. [ ] Le conteneur a un seul écrivain ; sans écrivain sûr, refus. Deux joueurs sur le même coffre : l'écrivain
        tranche, le perdant est remis.
11. [ ] Zone déchargée ou passée à un autre jeu en plein transfert : la remise va à l'écrivain *actuel* (RETURN).
12. [ ] Sauvegarde / rechargement : la ligne survit au plantage et le verdict d'après chargement est gelé.
13. [ ] Un message en retard (confirm après 10 s) suit sa route dédiée (late take / late give) sans ajout double.
14. [ ] La décision est dans un en-tête pur de `src/common`, avec un test hors ligne qui couvre l'échec, pas
        seulement le succès.
15. [ ] Chaque règlement laisse une ligne lisible ; on sait si le journal est limité (HovSay, SW_RATELOG) et on
        ne lit pas une ligne absente comme une étape absente.
16. [ ] Avant/après : la somme des unités des deux jeux est la même (grand livre, compteurs, ou essai à deux).
17. [ ] Ce qui est **testé**, **vu en jeu à deux** ou seulement **raisonné** est dit dans la livraison.

Un « non » à 2, 3, 4, 5, 7 ou 8 sans garde équivalente = **blocage**.

## Défauts déjà payés et leur garde

| Défaut | Garde |
|---|---|
| Un jeu mort en pleine remise perdait l'objet (T1296, T-5) ; la remise à l'arrêt le doublait (T1289) | Une ligne durable par remise, QUERY/VERDICT (`handrec.h`, T-889) |
| Le détenteur détruisait l'objet avant de savoir si le preneur pouvait le tenir (review-p5y HIGH-3) | Table d'attente du détenteur + deux retours en arrière (E22b-2) ; séquestre (inv7c) |
| Vente tardive : 30 plaques détruites au lieu de 10 (P7y) | `ItTakerRemoveExact` : même objet, même quantité |
| Achat payé deux fois, vente créditée deux fois (P6o) | Ne rien faire au succès ; rembourser à l'annulation (`givelate.h` CancelRefundOwed) |
| Le repli `addItem` fusionnait et détruisait l'objet passé (cell1) | `ItPlace` ne fusionne jamais ; première case libre |
| Prise d'une unité par l'IA dans le coffre de l'autre : unité doublée (par1) | Défaite sur place + demande TAKE (`takeone.h`) |
| Pile posée là où moins tiennent : surplus gardé en plus (T-1417) | Compte posé = chiffres du moteur (`splitdrop.h`) |
| L'annulation choisissait son geste de mémoire : deuxième copie (T-1266) | Geste choisi sur les faits vivants (`undoarm.h`) |
| Pile de 4 vers un sac « une par case » : 1 demandée, 3 faites deux fois ; l'inverse perdait (2026-12-07) | Refus, puis routes gz-pack-take / gz-pack-give (`rcgive.h`) |
| Sac remis sans son contenu ou avec un autre (inv3a) | Remplir avant de poser, tout ou rien |
| Unité rendue à l'ancien détenteur après changement de zone (T-1533) | RETURN à l'écrivain actuel ; id dans le registre du coffre (`itemreturn.h`) |
| **Ouvert** — maj+clic droit, 10 prises réglées « yes », 6 vues (2026-12-08) | Voir `references/incident-2026-12-08.md` |

## Révision

Version du **2026-12-08**. Première écriture : recherche web + lecture du projet (voir `references/sources.md`).
Les numéros de ligne de `items.cpp` bougent (d'autres chantiers éditent le fichier) : chercher par nom de fonction.
À la prochaine leçon : ajouter la ligne au tableau des défauts, avec sa garde, et dater.

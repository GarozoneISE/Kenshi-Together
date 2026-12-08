# Les routes des objets entre joueurs — Kenshi Together (relevé du 2026-12-08)

Relevé fait en lisant `src/coop-plugin/items.cpp` (72 110 lignes) par ses bannières de section, ses fonctions de
transfert et ses lignes de journal, et les en-têtes purs de `src/common`. Les numéros de ligne sont ceux du
2026-12-08 ; d'autres chantiers éditent le fichier pendant le relevé (il a grossi d'environ 70 lignes en une
heure), ils bougent : chercher par nom de fonction ou par le texte de la ligne de journal.

Niveau de lecture : **lu** = code lu ligne à ligne ; **survolé** = bannière et commentaire de tête lus, pas le
corps. Rien ici n'est « vu en jeu » sauf mention.

## Le tronc commun : demande / réponse / règlement

Toutes les routes « objet d'un jeu vers l'autre » finissent sur le même tronc, ou en copient la forme.

| Étape | Qui | Où | Lecture |
|---|---|---|---|
| Le moteur fait le geste sur le jeu du joueur ; le mod le défait (« put-back ») et **demande** à l'écrivain | demandeur | `ItCrossTransfer` (~16120), message MSG_ITEM_REQUEST | survolé |
| Montré tout de suite : l'objet pris est sorti de la copie du coffre et gardé hors inventaire (séquestre côté preneur) ; l'objet donné sort de notre sac | demandeur | `ItShowStart` (~14872) | lu |
| L'écrivain prend l'objet (`ItOwnerTake`) ou le construit (`ItOwnerGive`), écrit sa ligne `held`, ouvre sa ligne d'attente, répond MSG_ITEM_CONFIRM | détenteur | `ApplyItemRequest` (~34537), `ItOwnerTake` (~17041), `ItOwnerGive` (~17106), `HovHolderGrant` (~18879) | lu |
| Le demandeur écrit sa ligne `in`, ajoute (`ItTakerAdd`), écrit où l'ajout a fini, règle la copie montrée, écrit le grand livre, répond PLACED ok=1/0 (ou REVOKE pour un don) | demandeur | `ApplyItemConfirm` (~41294), `HovTakerAddLined` (~18926), `ItShowSettleBody` (~15455), `ItOwnHandOver` (~35013), `ItTakerAnswer` (~35528) | lu |
| Le détenteur règle sa ligne : PLACED ok=1 → ligne fermée ; ok=0 → remise par l'ordre de fin | détenteur | `ApplyItemPlaced` (~35276), `ItRollbackTake` (~17716), `HovRollback` (~18597) | survolé |
| Pas de réponse en 10 s : prise dont le oui est parti → séquestre ; don → reste | détenteur | `ItOwnerPendExpire` (~20325), `itemescrow.h ExpireAction` | lu |
| Séquestre muet 5 min (lien ouvert) ou sortie de session → rendu au détenteur (D6 : copie plutôt que perte) | détenteur | `ItEscrowReturn` (~20148) | lu |
| Après un plantage ou un rechargement : le détenteur demande (QUERY), le receveur répond (VERDICT 1 tient / 0 pas posé / 2 inconnu), réponse gelée | les deux | `handrec.h`, bloc T-889 (~17892-20144) | survolé |
| Grand livre : une ligne IN/OUT par remise **réussie** de notre côté, avant la marque d'écriture de l'escouade | les deux | `ItOwnHandOver` → `store.cpp OwnHandOverLedger` (~32228), `ownrec.h` (512 lignes) | lu |

Règle de règlement de la copie montrée (`showmove.h SettleAction`, lu) : refus ou notre moitié ratée → elle revient
(ou « la vérité du détenteur » si son propre geste a touché la case) ; oui **et** notre moitié réussie → la copie
séquestrée est détruite (objet entier) ou rien (unités d'une pile).

## Les routes

### 1. Glisser à la souris entre deux inventaires (personnage ou coffre de l'autre joueur)
- **Qui écrit :** le jeu qui fait tourner le personnage ; pour un coffre, son écrivain (voir 4).
- **Échec :** refus → ce qui s'est montré revient en silence ; notre ajout raté → l'objet construit est détruit
  (il n'était à personne) et PLACED ok=0 fait remettre l'original par le détenteur (`ItTakerAdd` ~17108-17160, lu).
- Pile lâchée là où moins d'unités tiennent : compte posé = chiffres du moteur (`splitdrop.h`, T-1417).
- Retour en arrière d'un geste : choisi sur les faits vivants (`undoarm.h`, `ItRevert`, T-1266).

### 2. Clic droit et maj+clic droit (rcGive, T-1079)
- Le moteur (`RClickAutoTrade` 0x713150) déplace **une unité par appel** ; maj+clic le répète. Le mod note chaque
  appel, puis le « drain » compare ce que la destination a gagné : unités égales → route de la demande comme un
  glisser ; sinon → retour immédiat (`rcgive.h`, lu ; drain `items.cpp` ~30704, filet ~30957, survolés).
- **Une demande par unité**, chacune avec son id, sa ligne et son règlement (vu dans le journal du 2026-12-08 :
  10 ids consécutifs 737549124 → 133).
- Demandes en vol limitées à 32 (`kPendCap`) ; au-delà, refus avant de bouger (`ItRefuseHere kGateTableFull`, ~16592).

### 3. Sac à dos porté (gz-pack-take / gz-pack-give, 2026-12-07)
- Clic droit entre la fenêtre d'un sac et un conteneur qu'un autre jeu écrit : refusé jusqu'au 2026-12-07
  (`rcgive.h PackClickRefuse`), parce que le sac n'était ni « personnage » ni « coffre » et que le geste restait
  local (copie ou perte).
- Depuis : une prise vers un sac porté par **notre** personnage est notée comme une prise **sur ce personnage**,
  avec le chemin du sac (`ItRcPackRefused` ~65610, `ItRcPackCarrier`, lus) ; un don depuis le sac est noté comme
  un don de ce personnage.
- Un sac Kenshi tient **une unité par case** : une pile de 4 devient 4 demandes de 1 et 4 cases.
- Le filet de sécurité (route 13) **ne couvre pas** le contenu d'un sac porté (`items.cpp` ~50711 : « NOT a worn
  backpack's contents »). Une différence dans un sac n'est donc rattrapée par rien.
- Sac plein : un chantier en cours le 2026-12-08 (`src/common/gzpacktake.h`, `HovTakerAddLined` ~19021, non compilé,
  non vu en jeu) ajoute un débordement vers l'inventaire principal du porteur, puis « pas posé » → remise. Point à
  surveiller : la ligne de remise d'un objet débordé nomme encore le sac ; son verdict après plantage sera donc
  « inconnu » (le détenteur garde), jamais « pas posé » — acceptable, mais à dire. Au relevé du matin, l'appel ne
  passait pas encore le débordement.

### 4. Coffres (take / put)
- **Un seul écrivain** : coffre de ville = le jeu qui tient la zone ; coffre d'un joueur = son propriétaire tant que
  la carte le montre chargé dans le secteur, sinon personne (refus) (`boxowner.h`, lu en tête).
- Le non-écrivain demande ; l'écrivain écrit l'enregistrement du coffre sur le serveur du monde (`boxrec.h`, T-823,
  ~61996-62348). Le coffre d'un joueur ne voyage **jamais** en gestes : son enregistrement est sa vérité, appliqué
  par chaque jeu qui a la zone (~62348, survolé).
- Changement d'écrivain : le journal de l'écrivain envoie la différence au nouvel écrivain comme des demandes ;
  ce qui ne peut pas être demandé est compté et écrit, jamais tu (~62758, survolé).
- Unité d'une prise à rendre alors que la zone a changé de main : RETURN à l'écrivain **actuel**, qui pose par
  l'ordre de fin et note l'id dans le registre du coffre (DONE / ALREADY IN / NOT HOLDER / WAIT) (`itemreturn.h`,
  T-1533, lu en tête).
- Mettre un objet dans un coffre dont la copie contient des objets que ce jeu ne sait pas fabriquer : refusé
  (`BoxPutRefusedCantMake`, `boxaside.h`).
- Ouverture : on demande le contenu à l'écrivain (parity, « ask on open », ~12916, ~43493).

### 5. Prise d'une unité par l'IA dans un coffre de l'autre (par1)
- Manger, transporter, soigner, matériaux d'un bâtisseur (`takeOneItemOnly`) : l'unité arrivée dans notre sac est
  défaite et demandée comme une prise ; une unité consommée sur place devient une demande CONSUME
  (`takeone.h`, ~16800, survolés).

### 6. Sol (lâcher / ramasser)
- Le jeu qui tient la zone est le seul écrivain du sol ; poser = un don au sol, ramasser = une prise au sol
  (`items.cpp` ~56259 inv5, `groundrec.h`, survolés).
- Séquestre de ramassage muet → l'objet retourne au sol du détenteur (D6, copie probable, comptée
  `placedAfterReturn`) (`ItEscrowReturn` ~20155, lu).
- Un ramassage au sol n'écrit pas de ligne de remise (`ItTakerResend`, commentaire p105g-f2-2, lu) : en cas de
  plantage, seul le séquestre et le PLACED le règlent.
- Piller un sac posé au sol : refusé par conception (« ramasse d'abord le sac ») — note du projet.

### 7. Marchands (achat, vente, glisser vers une boutique tenue par l'autre)
- Le non-détenteur ne lance pas l'échange du moteur ; il demande au détenteur du stock (`items.cpp` ~35772,
  survolé). Achat : le prix est réservé au clic, l'objet arrive à la confirmation ; refus ou 10 s → argent rendu.
  Vente : les unités partent en séquestre au clic, le prix arrive à la confirmation ; refus → remise.
  Maj+clic chez un marchand : **toute la pile en une seule demande** (différent du clic droit entre joueurs).
- Glisser vers/depuis une boutique (~38622) ; vol au comptoir jugé comme un vol (`gztheft.h`, ~34360).
- L'argent : rien n'est payé deux fois au succès ; à l'annulation, le porte-monnaie est remis (`givelate.h
  CancelRefundOwed`, `ItCancelRefund`).

### 8. Fenêtre d'échange entre joueurs (TRADE, T-1167)
- Verrou via le serveur du monde : chaque unité offerte doit être là, les unités sont sorties hors inventaire, un
  seul commit ou une annulation (`tradelock.h`, `items.cpp` ~70475-71311, survolés). Non relu en détail.

### 9. Pillage de corps
- Un corps est un personnage : la prise suit la route 1 vers le jeu qui fait tourner ce personnage. Maj+clic gauche
  sur un objet d'un corps à terre : une ligne de journal par objet qui ne finit pas dans la fenêtre du pilleur
  (T-1224, ~39244, survolé — mesure, pas correctif).
- Objets de recherche (livres) : une copie par joueur, « à toi dès le premier toucher » (`lootroute.h`, ~47021).

### 10. Cages et prisonniers
- La serrure d'une cage est un enregistrement à part, écrit par le détenteur de la zone (`cagerec.h`, lu en tête).
- Un prisonnier en cage est un « coffre » au sens de `boxrec.h` (tête du fichier) ; son équipement suit le
  personnage. **Non relu en détail** : à vérifier avant tout vote sur ce sujet.

### 11. Production et fabrication
- La production ne tourne que chez le détenteur de la zone (B1, ~13042, survolé) : avant, les deux jeux
  fabriquaient le même objet toutes les ~43,6 s (T250). La sortie va dans le conteneur que le détenteur écrit.

### 12. Argent et personnages
- Argent d'une escouade : porté par MSG_SQUAD_LEAD, le jeu qui fait tourner le chef a raison (~52647, survolé).
- Donner des personnages à un autre joueur : tout ou rien, via la route d'embauche (`givewire.h`, lu en tête).

### 13. Filet de sécurité (inv2a)
- Les écritures directes du moteur (manger une bouchée, charges, recherche) ne passent par aucun crochet ; chaque
  jeu compare périodiquement ce qu'il a annoncé avec le réel et envoie la différence (`invnet.h`, ~50711).
  Couvre les personnages du joueur et les coffres de sa zone, **pas** le contenu des sacs portés.

### 14. Objet gardé reposé
- Un objet « gardé » (sans place) est reposé, jamais détruit : sa case, sa section, puis n'importe où dans
  l'inventaire (`ItKeptLayItems`, ~21475) ; ordre de fin commun (`endorder.h`).

## Les cinq endroits à risque (2026-12-08)

1. **`items.cpp` `ItShowStart` ~14945-14966** — don d'unités d'une pile : si le moteur sort toute la pile au lieu des
   unités et qu'elle refuse de retourner dans sa case, l'objet est « in no inventory now, LOST ». Écrit au journal
   d'erreurs, **sans garde** (ni ordre de fin, ni sol).
2. **`endorder.h` lignes 7-8** — l'objet gardé d'un « hold » dont ce jeu n'écrit ni ne charge le coffre : aucune
   attente ne peut finir sans nouveau message ; « lost at the next save or teardown ». Perte connue, écrite.
3. **`items.cpp` `ApplyItemRequest` ~35010-35015** — table d'attente du détenteur pleine *après* un oui : l'objet pris
   est détruit sur-le-champ et le oui part quand même. Si le preneur rate ensuite son ajout, aucune remise n'est
   possible → perte. Le commentaire dit qu'un refus en amont (`ItOwnerFullRefuse`) l'évite normalement.
4. **`items.cpp` `HovOwnerIn` ~19100-19106** — un don déjà construit chez le receveur dont la ligne `in` ne s'écrit
   pas : si le jeu du donneur meurt avant le CLOSED, le verdict dira « pas posé » → **copie**. Écrit, compté, pas gardé.
5. **La route maj+clic droit vers un sac porté** (`ApplyItemConfirm` ~41627/41663 → `ItShowSettleBody` ~15683,
   `ItDestroyPod(p.showObj)`) — incident ouvert du 2026-12-08 : 10 prises réglées « yes » avec ajout réussi et ligne
   au grand livre, 6 objets vus. Voir `incident-2026-12-08.md`.

Deux points de vigilance de plus, choisis et non cachés :
- **`ItEscrowReturn` ~20219** : rendre un séquestre après 5 min de silence fait une copie si le preneur l'avait posé
  (règle D6, voulue). La ligne T-889 et QUERY/VERDICT sont là pour l'éviter quand les deux jeux reviennent.
- **Le journal se tait** : `HovSay` (~18065) n'écrit que les 20 premières lignes « IN line », puis une sur 100 ;
  le grand livre ne garde que 512 lignes. Une ligne absente n'est pas une étape absente.

# Enquête : les matériaux de Rin n'entrent pas dans le « Stockage » de l'ami

*2026-12-08, enquête en lecture seule (aucun fichier de code touché, rien compilé). Sources : journal de l'hôte (`shared_wastelands_log.txt`, temps de jeu 10840 à 10950), fiches du serveur de monde (`%LOCALAPPDATA%\kenshi\Shared Wastelands\worlds\world 1\box.20.32._*.platoon`, lues en octets), `items.cpp`, `policy.cpp`, `rcgive.h`, `shopwire.h`, `holdwire.h`. Les numéros de ligne sont ceux de la copie de travail du 2026-12-08 (`items.cpp` est en cours d'édition par un autre agent : ils peuvent bouger de quelques lignes).*

## 1. Quel bâtiment, quels objets

- Le « Stockage » qui affiche 56 / 100 est le stockage de ressources **`2940-gamedata.base@20,32@-514031,39082,16294`** (fiche `box.20.32.#2b99cc54…`, propriétaire place 1, écrivain place 1). Il contient **une seule pile** : `580-gamedata.base` (les caisses de matériaux de construction), 55 unités puis 56 à partir de 10875.
- Les caisses de Rin sont le même objet `580-gamedata.base`. Comparaison octet par octet des fiches du serveur : les 11 caisses que Rin a données au coffre `1459-gamedata.base@…-513751,36728` (piles de 5, 5 et 1) et la pile du stockage 2940 portent **exactement les mêmes champs** (même record, même `5263-lanterns_otto.mod`, qualité 1,0, aucune marque de propriétaire). Ce n'est donc pas un objet « différent » au sens des fiches.
- Ce n'est **pas** le coffre `2262-gamedata.base` de la maison 4015-TwoStorey (2 piles, 6 unités).

## 2. Ce que dit le journal

| Temps | Fait |
|---|---|
| 10840 à 10878 | Rin ouvre 2940 par l'ordre « Pille » (tâche 26) ; `[PARITY] open box key=2940…` à chaque ouverture : la fenêtre est la bonne, le mod connaît la boîte. |
| 10848 | **Glisser** d'une caisse de Rin sur la pile de 55 : le moteur de l'hôte **échange** (la caisse se pose, la pile de 55 monte sur le curseur : `P105 hold … x55`, `held paired GIVE … main 0,4 to … backpack_content 0,0`) au lieu de **fusionner**. Le don passe par la route du mod (registre `OUT … qty=1`). |
| 10849 à 10852 | Repose de la pile : l'écrivain répond `where=kept` (normal : la case 0,0 était prise et un stockage n'a qu'une pile ; la demande disait « posée », pas « fusionnée ») ; puis **le stockage de l'hôte recrache une caisse au sol** (`[GROUND] box/building spill … a copy's spill`), la pile revient à 55. |
| 10875 | Ordre tâche 124 sur 2940 puis but « Se débarrasse de ressources (242) » ; la fiche passe à 56 (une unité entre, probablement la caisse tombée au sol ; non vérifié côté ami). |
| 10878 à 10921 | Les clics droits de l'utilisateur sur 2940 : **aucune ligne du tout** (ni don, ni refus, ni `gz-pack`, ni `put refused`). |
| 10921 | Le but 242 de Rin dépose de la viande dans `882-gamedata.base` (un coffre du coéquipier) : `move paired by kind and count, give … (rcGive give)`. **Le rangement automatique vers une boîte du coéquipier marche donc en général.** |
| 10937 à 10939 | Clics droits de Rin vers le coffre `1459` : 11 dons `right-click give … (rcGive give)` réussis. L'utilisateur a mis ses caisses là faute de pouvoir les mettre dans 2940. |

Les deux portes T-1150 du rangement (test de propriétaire 0x59A39A et filtre des candidats 0x6207A0) sont installées (journal, 11.492 et 11.631).

## 3. Où le clic droit est perdu

Chemin d'un clic droit dans `detour_rclickTrade` (`items.cpp:4910`) :

1. `ShopInterceptRClick` : seulement les fenêtres de boutique (ShopTrader). Pas concerné.
2. `BoxPutRefusedGui` (`:4918`) : seulement une boîte dont le monde garde des objets que ce jeu ne sait pas fabriquer ; écrit une ligne `[BOXREC] put refused`. Absente : pas concerné.
3. `ItRcPackRefused` : seulement une fenêtre de sac porté ouvert seul ; écrit `gz-pack … REFUSED`. Absente : pas concerné (les caisses de Rin sont dans la section `backpack_content` de sa propre fenêtre, comme pour les dons réussis vers 1459).
4. `RefuseUnrecorded` (plus de ligne libre) : compté sans ligne, mais les dons vers 1459 juste après prouvent qu'il restait des lignes.
5. Le moteur, `RClickAutoTrade` 0x713150 (`:4959`), puis **`ItRcGiveEnd` (`items.cpp:4867`)** :
   ```
   if (result != 0) { ++g_rcGiveN[kRcNotMoved]; return; }   /* refused: the engine moved nothing ... */
   ```
   **C'est la porte qui avale le clic en silence** : le moteur de l'hôte refuse, le mod compte `notMoved` et n'écrit ni ligne ni valeur du refus. (Si la fenêtre n'était même pas reconnue, `:4865` `if (a->armed == 0) return;` sortirait sans rien compter non plus.)

**Pourquoi le moteur refuse.** Les notes du projet sur 0x713150 (`shopwire.h:356`) : le clic droit essaie une fusion sur une pile identique, sinon une case libre ; si rien ne réussit, il répond 2 (« No room »), sans message. Un stockage de ressources ne prend qu'une pile (plafond d'objets de la section, +0xA8). Le clic droit ne peut donc réussir que par fusion sur la pile de 55. Or le 10848 le moteur de l'hôte a **échangé** au lieu de fusionner, et le 10851 il a **recraché** une caisse plutôt que de la fusionner : sur l'hôte, la pile de 55 n'accepte plus d'unité. Les objets étant identiques (§1), la raison la plus probable est que **la limite de pile de cette section sur l'hôte est inférieure à 55** : la copie de l'hôte tient 55 parce que le mod écrit les quantités des boîtes directement, mais le moteur ne fusionne jamais au-delà de sa propre limite (`ShopStackMax`, règle 0x75D550 : « stackable » du record, puis section +0x98, +0x88 minimum, +0x8C multiplicateur). Résultat : réponse 2, clic perdu.

**Non établi** (aucune décompilation sur le disque, aucun désassembleur disponible) : la valeur réelle de la limite sur l'hôte, ni pourquoi la section de la copie diffère de celle de l'ami (le « / 100 » affiché peut venir de la fiche du bâtiment et non de la section). Deux autres causes restent possibles, moins probables : un test de propriétaire en ligne dans 0x713150 (`cmp [faction+0x250],0`, le motif déjà trouvé pour T-1150, T-1128 et 0x7FC241), ou un champ d'objet que les fiches ne portent pas.

## 4. Pourquoi le rangement automatique ne vient jamais

La recherche « bâtiment le plus proche qui prend cet objet » (0x59A240) passe les deux portes T-1150 (posées). Mais elle ne garde que les bâtiments qui **acceptent** l'objet, c'est-à-dire qui ont de la place pour lui. Si, sur l'hôte, la pile de 2940 est déjà à (ou au-dessus de) sa limite, le stockage est « plein » pour l'IA de l'hôte et n'est jamais choisi. Même cause que le clic droit. La preuve que le reste du chemin marche : le dépôt automatique de viande dans le coffre 882 du coéquipier (10921) est apparié et demandé à l'écrivain comme il faut.

## 5. Mesure à faire avant de corriger (une seule ligne de journal)

À `items.cpp:4867`, quand la destination est une boîte (`a->dst.kind == kKindBox`), écrire une ligne limitée (une par boîte et par minute, comme `ItBoxSayKey`) : la valeur du refus (`ItTradeResultWords(result)`), la clé de la boîte, et pour la section visée : le nombre de piles et le plafond (+0xA8), la quantité de la pile en place, `ShopStackMax(pile, section)` et les trois champs +0x98 / +0x88 / +0x8C ; plus `ItGiveSameItem` entre la caisse cliquée et la pile. Même lecture sur le jeu de l'ami (son propre stockage) pour comparer. Une partie suffit à trancher entre « pas de place » (2), « verrouillé » (7) ou « c'est à moi » (12).

## 6. Correction minimale proposée (selon la mesure)

**Si la mesure dit 2 (pas de place) avec une limite de l'hôte plus basse que celle de l'ami** — cas le plus probable :

- **Corriger la section de la copie, pas le clic.** Quand une boîte de joueur (ici de coéquipier) est posée chez l'hôte, donner à sa section de stockage les mêmes paramètres de pile que chez son propriétaire (lus sur la section de l'écrivain et portés par la fiche de boîte, ou recalculés par le moteur comme le jeu du propriétaire le fait). Alors, sans rien d'autre :
  - (a) le clic droit et le glisser fusionnent localement, et le chemin **déjà existant** les apparie (`right-click give … paired by record and units; the other game is asked`), demande à l'écrivain, et renvoie les unités à Rin si l'écrivain refuse (`rcGive back`) ;
  - (b) la recherche de rangement trouve de la place, et le dépôt de l'IA passe par l'appariement du filet (`move paired by kind and count`), comme pour la viande dans 882.
- Aucun nouveau chemin d'objet : seuls les deux chemins appariés qui marchent déjà sont utilisés.

**Si la mesure dit 7 ou 12 (porte de propriétaire du moteur)** : repérer le test en ligne `[faction+0x250]` dans 0x713150 et le remplacer par le gabarit `Test8Patch` des cellules de coéquipiers (comme T-1150 / T-1128), coéquipiers seulement.

**Repli si la section ne peut pas être alignée** : dans `detour_rclickTrade`, quand la destination est une boîte qu'un autre jeu écrit et que le moteur répond 2, faire une **demande sans pose locale** : la caisse part en séquestre (retirée de Rin), la demande de don va à l'écrivain par le chemin de demande existant (même message que le glisser), l'écrivain l'ajoute avec son moteur (`ItOwnerGive`), la fiche de boîte la ramène chez l'hôte. C'est du code neuf (un mode « demande seule » de `ItCrossTransfer`), donc à réserver en garde avant d'écrire.

## 7. Risques pour la conservation des objets

- Correction de section : le risque est celui des chemins existants. Un dépôt de l'IA que le filet ne parvient pas à apparier retombe sur l'ancienne route : changement isolé dans une boîte que l'autre jeu écrit, abandonné puis boîte relue. La caisse quitte Rin (retrait publié) et la boîte revient en arrière : **perte d'une unité**. Ce risque existe déjà pour tout rangement automatique chez un coéquipier (882) ; il faut compter ces cas (`itemNet[…]`) pendant l'essai.
- Les lignes du filet sont limitées (40 par session, puis 5 par minute) : un rangement réussi peut ne laisser **aucune ligne**. Pendant l'essai, compter les unités dans la fiche du serveur (avant / après), pas les lignes.
- Repli « demande seule » : la caisse est en séquestre pendant l'aller-retour ; elle ne doit être détruite chez l'hôte que quand l'écrivain a **compté** l'unité réellement ajoutée à sa pile (leçon du 2026-12-08 : 10 pris, 6 arrivés). Un refus ou un délai rend la caisse à Rin, sinon à ses pieds.
- Le glisser actuel vers un stockage d'une seule pile fait un échange, puis une caisse recrachée au sol des deux côtés (10848 à 10852). Le total est resté juste ici (55 + 1 = 56), mais ce chemin dépend du ramassage d'une caisse au sol : à surveiller tant que la section n'est pas corrigée.

## 8. Ce qui est vérifié et ce qui ne l'est pas

- **Lu dans le journal et les fiches** : l'identité du stockage, l'identité des objets, l'absence de toute ligne pour les clics droits sur 2940, l'échange au glisser, la caisse recrachée, le rangement de viande réussi vers 882, les portes T-1150 installées.
- **Lu dans le code** : la sortie silencieuse `items.cpp:4867`, les autres sorties (toutes écrivent une ligne), la règle « pas de place » de 0x713150 telle que le projet l'a notée.
- **Pas vérifié** : la valeur du refus du moteur, la limite de pile réelle de la section sur l'hôte et chez l'ami, l'origine de la 56e caisse. Rien n'a été joué ni testé.

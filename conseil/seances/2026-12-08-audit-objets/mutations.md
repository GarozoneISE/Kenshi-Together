# Remettre les défauts pour voir les gardes rouges (lot B, D42)

*Écrit par le lot B le 2026-12-08. Rien de tout ça n'est appliqué : c'est la liste des changements que le chef de projet fait à la main, compile une fois, puis défait. Chaque texte « avant » a été vérifié unique dans son fichier le 2026-12-08 (recherche exacte). Les numéros de ligne bougent : cherchez le texte, pas le numéro.*

## Pourquoi
Une garde n'a de valeur que si on l'a vue échouer quand le défaut revient (registre, statut T). G1 à G6 n'ont jamais été vues rouges. On remet chaque défaut, on lance la suite, on lit qu'elle rougit au bon endroit, on défait tout, on relance : vert.

## Quand
- **Après** la fermeture des chantiers qui tiennent `items.cpp` (G7), `store.cpp` et `onebody.h` (lot C) : sinon on mélange.
- **Une seule** compilation rouge, puis une verte. Seule la suite suffit : `src\coop-test\build.bat` (elle compile et lance les tests, elle ne touche pas la DLL). Les mutations « câblage » de `items.cpp` et `store.cpp` ne sont lues que par les tests qui lisent le code : la DLL ne doit **pas** être compilée pendant ce tour.

## Comment, sans rien casser
1. Copier d'abord chaque fichier touché (liste en bas) dans `conseil/seances/2026-12-08-audit-objets/mutation-sauvegarde/`. Ne pas utiliser `git checkout` pour défaire : ces fichiers portent du travail non commité d'autres chantiers.
2. Faire chaque remplacement exact du tableau (colonne « avant » → « après »).
3. Lancer `src\coop-test\build.bat`, garder toute la sortie.
4. Remettre les copies du point 1, vérifier qu'aucun texte « après » ne reste (recherche), relancer : tout vert.
5. Dans le registre, passer chaque garde vue rouge puis verte de E à T, avec la date et la ligne FAIL.

## Tour rouge 1 (une compilation)
Dans le tableau, `\|` s'écrit `|` dans le code (la barre est échappée pour le tableau). Les mutations ci-dessous ne se gênent pas : chaque garde a au moins une ligne FAIL qui n'appartient qu'à elle (colonne « signature »). Une mutation de câblage notée « reste vert » montre un trou : aucun test ne lit cet appel (c'est le constat de D42 ; la forme d'un test de câblage est le désaccord 5, non tranché).

| Garde | Fichier | Avant (texte exact) | Après | Signature attendue (ligne FAIL) | Autres rouges probables |
|---|---|---|---|---|---|
| G1 règle | `src/common/onebody.h` | `    return hereElsewhere >= listed ? kRefuseAllHere : kRefuseSomeHere;` | `    return kRefuseSomeHere;` | `FAIL gz_onebody_verdict: gz-onebody: everyone listed stands here - refused, wholly stale` | `gz_onebody_cage_reload` ; les tests `lotc_onebody_*` du lot C s'ils lisent `Verdict` |
| G1 câblage | `src/coop-plugin/store.cpp` | `        if (onebody::WakeRefuse(worldFac, IsZoneId(wid) ? 1 : 0, ob) == 1)` | `        if (0 && onebody::WakeRefuse(worldFac, IsZoneId(wid) ? 1 : 0, ob) == 1)` | **reste vert** (aucun test de câblage) sauf si le lot C en a écrit un | |
| G2 règle | `src/common/rcgive.h` | `    return (entryInPack != 0 && dstIsPack == 0) ? 1 : 0;` | `    return (entryInPack != 0) ? 1 : 0;` | `FAIL gz_pack_take_road: gz-pack-take: a gain inside the very pack the row names is counted` | `gz_pack_take_one_per_square` (« each unit's square in the pack is counted ») |
| G2 câblage | `src/coop-plugin/items.cpp` | `    const int road = rcgive::PackClickRoad(sp, dp, sf, df, takeable, carrierMine);` | `    const int road = rcgive::kPackNone;` | **reste vert** (trou) | |
| G3 règle | `src/common/rcgive.h` | `        if (srcPack != 0 && dstPack == 0 && dstForeign != 0) return kPackGive;` | `        if (srcPack != 0 && dstPack == 0 && dstForeign != 0) return kPackNone;` | `FAIL gz_pack_give_road: gz-pack-give: our worn pack -> their held box - recorded as a give` | `gz_pack_take_road` (« our pack -> their box is the give road now ») |
| G3 câblage | `src/coop-plugin/items.cpp` | `rcgive::BackTryWearer(ours, srcInPack, (placed != 0) ? 1 : 0) != 0)` | `0 && rcgive::BackTryWearer(ours, srcInPack, (placed != 0) ? 1 : 0) != 0)` | **reste vert** (trou) | |
| G4 règle | `src/common/rcgive.h` | `    return ((srcPack != 0 && dstForeign != 0) \|\| (dstPack != 0 && srcForeign != 0)) ? 1 : 0;` | `    return (srcPack != 0 && dstForeign != 0) ? 1 : 0;` | `FAIL gz_pack_click_refuse: gz-pack: their box -> our pack window - refused (it made units twice)` | `gz_pack_take_road` (« recorded as a take »), `gz_pack_give_road` (« the take into our pack ») |
| G4 câblage | `src/coop-plugin/items.cpp` | `    if (rcgive::PackClickRefuse(sp, dp, sf, df) == 0) return 0;` | `    if (1 \|\| rcgive::PackClickRefuse(sp, dp, sf, df) == 0) return 0;` | **reste vert** (trou) | |
| G5 règle | `src/common/shopdup.h` | `    if (holder == 0) return kDupRefuseNotHolder;` | `    /* G5 mutation */` | `FAIL gz_shop_dup_verdict: gz-shop: a game that does not hold the shop's area restocked it` | `gz_shop_dup_verdict` (« a run off the holder »), `gz_shop_dup_rhythm` |
| G5 câblage | `src/coop-plugin/items.cpp` | `    const int v = shopdup::ShopDupDecide(lever, force != 0 ? 1 : 0, holder, known, inside, stockHeld);` | `    const int v = shopdup::kDupRun;` | `FAIL gz_shop_wiring: gz-shop: ShopDupRestock lacks: shopdup::ShopDupDecide(` | |
| G6 règle | `src/common/gztheft.h` | `    return caught != 0 ? kOutRefuseCaught : kOutTakeStolen;` | `    return kOutTakeStolen;` | `FAIL gz_theft_outcome: gz-theft outcome: judge 0 called 1 caught 1 gives ...` | « a take is refused in 0 cases » |
| G6 câblage | `src/coop-plugin/items.cpp` | `if (gzOut == gztheft::kOutRefuseCaught) { ok = 0; reason = kRefTheftCaught; }` | `if (0) { ok = 0; reason = kRefTheftCaught; }` | `FAIL gz_theft_wiring: gz-theft wiring: the box TAKE does not judge, refuse, take, mark and translate in that order` | |
| G7 règle | `src/common/gzpacktake.h` | `inline int SettleAfterAdd(int addPlaced) { return (addPlaced != 0) ? kSaDestroyHeld : kSaPutBack; }` et `inline int PlacedAnswer(int addPlaced) { return (addPlaced != 0) ? 1 : 0; }` | `inline int SettleAfterAdd(int addPlaced) { (void)addPlaced; return kSaDestroyHeld; }` et `inline int PlacedAnswer(int addPlaced) { (void)addPlaced; return 1; }` | `FAIL gz_packtake_settle: gz-packtake: the settle does not follow the add` | le banc G8 voit la perte : `lotb_bench_add_fails` (« an item was LOST »), `lotb_bench_ten_meat`, `lotb_bench_putback_refused`, `lotb_bench_sweep` |
| G7 câblage | `src/coop-plugin/items.cpp` | `    ItShowSettle(p, 1, ok, 0);` | `    ItShowSettle(p, 1, 1, 0);` | `FAIL gz_packtake_wiring: gz-packtake wiring: missing in items.cpp: ItShowSettle(p, 1, ok, 0);` | à refaire si le chantier G7 a changé ce texte |
| G8 règle | `src/common/itemescrow.h` | `    return (cfSent != 0) ? kExpEscrow : kExpRollback;` | `    return kExpRollback;` | `FAIL lotb_bench_confirm_late: lotb confirm late: 1 TAKE duplicate(s), 0 expected` | `lotb_bench_sweep` (« a TAKE duplicate with every delay under the windows »), `inv7c_escrow_confirm_placed_resent_return_putback_kept` |
| D42 (CO) | `src/common/handrec.h` | `    if (verdict == kVHolds) return (holderState != kHsLacks) ? 1 : 0;` | `    if (verdict == kVHolds) return 0;` | `FAIL t889f2_ground_holder: t889 fold 2: when the holder looks` | `t889f4_holder_look` ; c'est la garde « coffre rechargé d'un enregistrement plus vieux, verdict 1 » que la Conservation veut voir rouge |

## Tour rouge 2 (facultatif, une compilation)
Celle-ci se mêle à G7 au tour 1 (les deux font tomber le total du banc), d'où un tour à part :

| Garde | Fichier | Avant | Après | Signature attendue |
|---|---|---|---|---|
| G8 perte | `src/common/itemescrow.h` | `    return (itemLive != 0) ? kPbKeep : kPbLost;` | `    return kPbLost;` | `FAIL lotb_bench_putback_refused: lotb put-back refused x3: an item was LOST ...` |

## G8 se contrôle aussi tout seul
Le banc porte un interrupteur qui remet le défaut du 2026-12-08 (le preneur répond « posé » quoi que dise son ajout) : `lotb_bench_sees_the_defect` le lance à chaque compilation et exige que le total tombe de 3. Si ce test est vert, le banc sait voir une perte. Ce n'est pas une mutation du code du jeu : la vraie preuve reste le tour rouge ci-dessus.

## Fichiers à copier avant le tour 1
`src/common/onebody.h`, `src/common/rcgive.h`, `src/common/shopdup.h`, `src/common/gztheft.h`, `src/common/gzpacktake.h`, `src/common/itemescrow.h`, `src/common/handrec.h`, `src/coop-plugin/items.cpp`, `src/coop-plugin/store.cpp`.

## Ce que le tour doit rendre
- Pour chaque ligne du tableau : la ligne FAIL vue (copiée de la sortie) ou « pas vue ».
- G1 à G4 câblage : si elles restent vertes, c'est attendu et c'est un constat (trou de garde). Il faudra un test qui joue le geste, ou un test de câblage si le désaccord 5 se tranche dans ce sens.
- Une signature attendue qui ne sort pas = la garde ne garde pas ce défaut : la noter au registre, ne pas passer la garde en T.

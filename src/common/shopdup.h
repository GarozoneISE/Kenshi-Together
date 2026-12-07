#pragma once
/* src/common/shopdup.h - A SECOND KEEPER SQUAD OF ONE TEMPLATE IN ONE SHOP BUILDING, and a shop record no trader keeps. Pure rules:
 * no engine memory, no Windows, no globals. C++03 (VS2010 v100).
 *
 * THE SECOND SQUAD. The shop record (shoprec.h) names a keeper squad by its template's string id, so two live squads of one template
 * whose home is the same building would share one entry (money, refill). Mods such as Rebirth do exactly that (host log of
 * 2026-12-07: four "Chasseurs de Tech" squads of 64655-rebirth.mod in 3384-TwoStorey@12,35, two "Royaume Shek" squads of
 * 51311-rebirth.mod in 3795-TwoStorey@18,35, and vanilla templates 1174 / 2245-gamedata.base twice in one building too). The first
 * squad read keeps the entry; every other is a SECOND squad (items.cpp ShopCtxRead, kCtxFailDupName). Until now the second squad's
 * restock was refused as "unread" and asked again every kSrRetryHours, for ever: it never restocked, and its keeper's money never
 * came back.
 *
 * Now the second squad takes THE ENGINE'S OWN RESTOCK AT THE ENGINE'S OWN DEADLINE, with no record entry (the record has no place
 * for it): the engine calls the restock because that squad's own deadline (Platoon +0x1F8) has passed, exactly as in a lone game, and
 * the restock writes the next deadline itself (now + the squad's "vendors refresh time"). It runs only where the record road would
 * run a restock - on the game the fresh area map names as the holder of the shop's area, once the shop is known there (the shop's
 * stored counters are in) - and waits while a player is inside, as the record road's due refill does. The keeper's money the restock
 * sets goes by the roads a squad with no record entry already has (the runner's pot, MSG_SQUAD_LEAD); the counters reach the other
 * games as the restock's fill push and box records, as for every restock. Nothing about the price, the period or the stock changes.
 *
 * THE VERDICT (ShopDupDecide). lever: the mod's own test command (it runs on the holder whatever else); force: the engine's forced
 * set-up restock (the squad builder made the keepers); holder: the fresh area map names this game for the shop's area; known: the
 * shop's record is usable here and its counters' stored stock is in (items.cpp ShopKnownFor); anyInside: a player's character is
 * inside the shop building; stockHeld: a counter of the shop holds the world server's stock applied at this load (the set-up rule,
 * setupstock.h: a forced restock then would replace it).
 */

namespace shopdup {

const int kDupRun = 0, kDupRefuseNotHolder = 1, kDupRefuseNotKnown = 2, kDupHeldPlayerInside = 3, kDupSetupKept = 4, kDupMax = 4;

inline int ShopDupDecide(int lever, int force, int holder, int known, int anyInside, int stockHeld)
{
    if (holder == 0) return kDupRefuseNotHolder;
    if (lever != 0) return kDupRun;
    if (known == 0) return kDupRefuseNotKnown;
    if (force != 0) return (stockHeld != 0) ? kDupSetupKept : kDupRun;
    if (anyInside != 0) return kDupHeldPlayerInside;
    return kDupRun;
}
inline const char* ShopDupName(int v)
{
    return v == kDupRun ? "run" : v == kDupRefuseNotHolder ? "refuse-not-holder" : v == kDupRefuseNotKnown ? "refuse-not-known"
         : v == kDupHeldPlayerInside ? "held-player-inside" : v == kDupSetupKept ? "set-up-kept" : "?";
}

/* THE ENGINE DEADLINE EACH VERDICT LEAVES ON THE SECOND SQUAD (Platoon +0x1F8):
     run            - none written here: the engine's restock writes its own (now + the squad's period), the lone game's rhythm;
     set-up kept    - as the refused restock would have written it (items.cpp ItRestockTimerAsEngine, the set-up rule's own);
     not the holder - the building's record deadline while it is ahead, else a short step (shoprec::ShopEngineTimer, the record
                      road's own): this game does not restock it, and a game that becomes the holder later is asked no earlier than
                      the building's next refill and no later than a short step after it;
     not known, a player inside - a short step (kSrRetryHours): the squad's own deadline has passed, so it runs as soon as the shop
                      reads or the player leaves. */
const int kDupTimerEngine = 0, kDupTimerAsEngine = 1, kDupTimerRecordOrRetry = 2, kDupTimerRetry = 3;
inline int ShopDupTimer(int verdict)
{
    if (verdict == kDupRun) return kDupTimerEngine;
    if (verdict == kDupSetupKept) return kDupTimerAsEngine;
    if (verdict == kDupRefuseNotHolder) return kDupTimerRecordOrRetry;
    return kDupTimerRetry;
}

/* A SHOP RECORD NO TRADER KEEPS (the T-1292 silence watch, items.cpp ShopSilentWatch). The restock gate makes a record for any squad
   whose leader has a home building - a resident squad's one forced fill at its making included (host log of 2026-12-07: records of
   51317-rebirth.mod, money 3000, refills=1, deadlines 236.90 / 265.29, never written again, in Shek residents' houses). No trader
   squad lives there, so the engine never asks that building for a restock, in a lone game either: "held, due and silent" is then
   not a missed restock. keeperSquadsKnown: squads whose shop read named this building this world; traderHomeSeen: a trader squad's
   home read as this building this world (items.cpp g_thSquad). 1 = the record counts as a shop that waits for a restock. */
inline int ShopSilenceCounts(int keeperSquadsKnown, int traderHomeSeen)
{
    return (keeperSquadsKnown > 0 || traderHomeSeen != 0) ? 1 : 0;
}

}   /* namespace shopdup */

#pragma once
/* src/common/gzpower.h - gz-power (2026-12-07): A TEAMMATE'S POWERED PIECE OUT OF ITS TOWN'S GRID ON THIS GAME.
 *
 * HOW POWER WORKS IN THE BASE GAME. Every building belongs to one town object, and each town object holds one power grid
 * (setPowerOn 0x2973B0 hands the piece to its town's grid add 0x92CBB0; the grid update 0x92BE90 shares the producers' output
 * among the consumers and the batteries of that town only). A town's grid runs only while the town is in the grid-update set
 * (TownList+0x180B8, one member per frame: build.cpp BdTownUpdateSetPod). The engine puts a new piece in its owner's outpost when
 * the placement finds one, else in the town whose own area holds the spot (0x9279C0), else in the wilderness town 'Nowhere',
 * which is never in that set - a powered piece there never receives power. So a player piece built inside an NPC town (the Hub)
 * joins that town's grid on its owner's game, with every other piece of that town; there is no "range" from a generator.
 *
 * WHAT THE MOD BROKE (T-1427 part 2). A copy of another player's outdoor piece is made in the owner's outpost the record or the
 * PLACE names, else the owner's outpost nearest the spot - and with none of those, in 'Nowhere', "never the engine's own fallback
 * to an NPC town". For a player with no outpost there (the Hub base) every outdoor copy came out in 'Nowhere': host log
 * 2026-12-07, Research Bench III 2079-gamedata.base@20,32 "town 'Nulle Part' ... in the update set: NO", while its owner's game
 * has it in 'The Hub' and the generator copy (inside the owner's house, so in the house's town) is in 'Le Hub'. On this game the
 * bench never got power, from the town or from the owner's generator.
 *
 * THE FIX, by the engine's own rule. (1) At creation: when the owner's towns give none and the record names no outpost and no town
 * here, the copy is made in the town the engine itself would give the spot - the nearest town whose own area holds it, every
 * player town and every shown outpost copy left out (baseshow::PutBackPick, the put-back's pick) - and only with none, in
 * 'Nowhere'. (2) An existing copy (made before this fix, or from a save) standing in 'Nowhere' whose record names no town is
 * moved the same way at the 5 s record look, through the record link's own relink (its power cycle leaves the old grid and joins
 * the new one). A record that names a town (an outpost, a world town, or 'Nowhere' itself) is never overruled: that is the
 * owner's own engine speaking, and the record link already follows it. The interior pieces keep their host building's town.
 *
 * (3) THE OWNER'S GAME (friend's report log 2026-12-07, the same bench): its OWN bench stood in 'Nowhere' too ("town mismatch #1
 * ... 2079 ... town='Nowhere' ... link=dead", every other piece of its base in 'The Hub'; its new generator in 'The Hub'). Its save of
 * the area lost to the host's newer copy (the T-1391 [ZONE] FAULT: "piece record - none held"), the bench came back in 'Nowhere'
 * (the host's copy town), and its fresh record captured 'Nowhere' as its town fact - so the host's copy followed the record there,
 * and (1) and (2) never apply. The own-piece check (T-1332, PieceOwnOutStep) moves an own piece out of the wilderness town only to
 * its record's outpost; with no outpost it moved nothing (did noRecord). Now an own top-level piece in the wilderness town whose
 * record names no outpost takes the town the engine would give its spot (the put-back pick, this player's own towns kept), and the
 * own mark right after writes that town's fact into its record, which the host's record link follows. A dead town or a world town
 * is kept as before.
 *
 * Also here: the "[POWER] frozen" diagnostic said nothing useful for a piece off the power network with no input stocks (a bed,
 * a basket: its writer never sends anything for it), so it is no longer said for those.
 *
 * (4) The shift-job check (LOG ONLY, at the end): one [JOBS] shift-job line per shift + right-click job on a building says whether
 * the engine took it, with the building's power and town facts.
 *
 * Pure: no engine memory, no Windows, no globals. C++03 (VS2010 v100).
 */

namespace gzpower {

/* the copy-town rule this adds beside coopbuild::kCt* (0 Nowhere .. 4 near) */
const int kCtArea = 5;

/* AT A COPY'S CREATION (build.cpp's copy road, after coopbuild::CopyTownChoose and the T-1391 wait). 1 = ask the area pick:
   the rule gave 'Nowhere' (ruleNowhere), the piece stands outdoors (furn 0), it is another player's piece copied here (toMe 0:
   not a piece handed to this game; restore 0: not this game's own piece rebuilt from its record - T-1158 step 6 keeps those),
   and its record names no outpost (recordLink 0: an outpost whose town is not here yet keeps its wait in 'Nowhere') and no town
   that stands here (recordTownHere 0: a record naming a town here was picked by the record rule) */
inline int CopyAreaFallbackDue(int ruleNowhere, int furn, int toMe, int restore, unsigned int recordLink, int recordTownHere)
{
    if (ruleNowhere == 0 || furn != 0 || toMe != 0 || restore != 0) return 0;
    return (recordLink == 0u && recordTownHere == 0) ? 1 : 0;
}
/* the area pick's answer (build.cpp BdPutBackTownAtPod): found = a town came back, wild = that town is 'Nowhere'. 1 = make the copy
   in it (a 'Nowhere' answer is no change: the rule's own 'Nowhere' stands) */
inline int CopyAreaPickUse(int found, int wild) { return (found != 0 && wild == 0) ? 1 : 0; }

/* AN EXISTING COPY IN 'NOWHERE' (build.cpp TlNowhereRepair, at the 5 s record look). removed = its record is a removal mark;
   areaApplied = its area's records are applied here; ownerOther = another player owns it; recordNamesTown = its record names a
   town (piecerec::PieceTownDecider not kTownByShow); topLevel = 1 outdoors, 0 inside a building, -1 unread; inWild = its own town
   words name 'Nowhere'; areaTown = the area pick named a town that is not 'Nowhere' */
const int kNrSkip = 0, kNrNotWild = 1, kNrNoArea = 2, kNrMove = 3;
inline int NowhereRepairStep(int removed, int areaApplied, int ownerOther, int recordNamesTown, int topLevel, int inWild, int areaTown)
{
    if (removed != 0 || areaApplied == 0 || ownerOther == 0 || recordNamesTown != 0 || topLevel != 1) return kNrSkip;
    if (inWild == 0) return kNrNotWild;
    return areaTown != 0 ? kNrMove : kNrNoArea;
}
/* the look's memo: a copy with no move due (kNrNotWild, kNrNoArea, inside a building, or a relink that failed) is looked at again
   only when its record's generation or its area's load count changed since (memoHave 0 = never judged; sameLoad 1 = the area was
   not loaded again - a load makes its pieces anew). 1 = look again */
inline int NowhereRepairLookAgain(int memoHave, unsigned int memoGen, unsigned int gen, int sameLoad)
{
    return (memoHave == 0 || memoGen != gen || sameLoad == 0) ? 1 : 0;
}
inline const char* NowhereRepairWord(int step)
{
    switch (step)
    {
    case kNrSkip: return "not a candidate";
    case kNrNotWild: return "already in a town";
    case kNrNoArea: return "no town's area holds its spot - 'Nowhere' is the engine's own answer";
    case kNrMove: return "moved to the town whose area holds its spot";
    }
    return "?";
}

/* (3) THE OWNER'S GAME, its own top-level piece (T-1332's own-piece check): 1 = take the area town - the step found no record outpost
   to move to (noRecordStep: piecerec::kOoNoRecord), the engine's words name no live town (engineNone: kOeNone) and that town is the
   wilderness town itself (inWild; a dead town is not judged here). The pick then is the put-back's with this player's towns kept;
   CopyAreaPickUse says whether it gave a town */
inline int OwnNowhereAreaDue(int noRecordStep, int engineNone, int inWild) { return (noRecordStep != 0 && engineNone != 0 && inWild != 0) ? 1 : 0; }

/* THE FROZEN DIAGNOSTIC ("[POWER] frozen ... no value from its writer"): 1 = worth saying - the piece is on the power network
   (onNetwork 1; -1 unread counts as on) or carries input stocks. A piece off the network with no stocks has nothing its writer
   sends (powerwire::PowerStateCarries) and nothing a grid reads */
inline int FrozenWorthSaying(int onNetwork, int stocks) { return (onNetwork != 0 || stocks > 0) ? 1 : 0; }

/* (4) THE SHIFT-JOB CHECK (LOG ONLY). After (3) moved the friend's own Research Bench III out of 'Nowhere' into 'The Hub', he reported
   that a shift + right-click on it adds no job. Nothing in (3) touches what a job needs: the move is the engine's own re-town (the town
   words +0x1D8 and the floor store, as the merge 0x926190 does), a job names the building by its own hand (+0x58, which no re-town
   writes) and the owner test isThePlayer 0x546340 reads the owner faction (+0x10), not the town. And the friend's logs from before the
   release hold no shift order on that bench at all (its only job there names the bench the T-1391 fault replaced: "missing#599"). So the
   [JOBS] shift-job line (build.cpp detour_job) settles it in one report: each selected own character's standing job count (the order
   system's +0x90) right before and right after the engine's addJobSelectedCharacters 0x7F4EF0, whether one of its standing jobs already
   named that building, and the building's power and town facts.
   JobAddStep(before, after, hadOnTarget): before / after the standing counts (-1 unread); hadOnTarget 1 = a standing job named the
   building before the call */
const int kJaUnread = 0, kJaAdded = 1, kJaAlready = 2, kJaRefused = 3, kJaFewer = 4;
inline int JobAddStep(int before, int after, int hadOnTarget)
{
    if (before < 0 || after < 0) return kJaUnread;
    if (after > before) return kJaAdded;
    if (after < before) return kJaFewer;
    return (hadOnTarget != 0) ? kJaAlready : kJaRefused;
}
inline const char* JobAddWord(int step)
{
    switch (step)
    {
    case kJaUnread: return "unread";
    case kJaAdded: return "added";
    case kJaAlready: return "not added - a standing job on this building was already there";
    case kJaRefused: return "NOT ADDED - the engine took no job (refused inside addJobSelectedCharacters)";
    case kJaFewer: return "fewer standing jobs after the call (one was replaced or removed)";
    }
    return "?";
}
const long long kJobAddLineCap = 100;   /* shift-job lines a launch; past it the calls are counted only */
inline int JobAddSayDue(long long n) { return (n >= 1 && n <= kJobAddLineCap) ? 1 : 0; }

} // namespace gzpower

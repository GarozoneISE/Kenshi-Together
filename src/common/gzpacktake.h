/* src/common/gzpacktake.h - THE ADD OF A TAKEN ITEM ON THE TAKER'S SIDE: WHERE IT GOES, AND WHAT THE SETTLE DOES WITH ITS ANSWER.
 *
 * THE REPORT (host log 2026-12-08, lines 5800-5850). The host shift+right-clicked 10 meat ('42334-changes_otto.mod', three box stacks
 * x4, x4, x2) out of the friend's food box into the pack worn by uid 19461 (the gz-pack-take road). All ten requests 737549124..133
 * settled "outcome=yes ... escrow copy is destroyed", but only 124..130 had the "T-889 take ... IN line written before the placement;
 * placed at x,y" line, and the player counted 6 meat.
 *   What the log proves: the missing IN lines are NOT failed adds. That line is capped by HovSay (the first 20, then every 100th) on a
 *   counter shared with the gives built here (HovOwnerIn, which counts silently), and the later takes 137 / 140 / 144 / 149 / 151, all
 *   settled yes, have no IN line either. The settle's "yes" needs our half done (coopshow::SettleOutcome: ourHalfDone 0 is
 *   "ourHalfFailed"), and the "mmo6 ledger line: IN role=requester" of 131 / 132 / 133 is written only when the add answered placed
 *   (ItOwnHandOver completed = ok). So the ten adds answered placed; where four of them went afterwards is not in the log.
 *   What was still wrong: a failed add said nothing at all (HovTakerInDone(placed 0) drops the line silently, ItTakerAdd destroys the
 *   new object silently), a full pack had no road but "not placed", and the capped IN line read like a failure.
 *
 * THE RULES (this header is their pure part; items.cpp ItTakerAdd / HovTakerAddLined the engine part).
 *   1. Where the built item goes (AddEnd): the square the request recorded in the destination section; else that section's first free
 *      square (ItPlace's relocation - never over another item, never a merge); else, ONLY for a pack worn by this game's own character,
 *      the wearer's own main inventory (its first free square, the same no-merge rule); else nowhere - the object is destroyed (it
 *      was never anybody's) and the add answers not placed.
 *   2. The settle follows the add's own answer (SettleAfterAdd): placed - the held copy (the escrow lifted out of the holder's window
 *      here) is destroyed and PLACED ok=1 goes to the holder; not placed - the held copy goes back into the holder's window here
 *      (coopshow kStBack) and PLACED ok=0 has the holder put its own kept item back. A take is never settled "yes" without an add.
 *   3. A failed add is said, capped (SayDue); the capped IN line says once where its cap starts (InCapNoteDue), so a take with no IN
 *      line is not mistaken for a failed one again.
 *
 * Pure: no engine, no Windows header. Shared by the plugin (items.cpp) and the offline suite (src/coop-test). C++03. */
#pragma once

#include <string>

namespace gzpacktake {

/* ---- 1. where the built item goes ---- */
/* the wearer's own inventory takes the item only when the destination is a pack (a bag path) worn by our own character - never a box,
   never a character's own section (ItPlace's relocation already searched that whole section) - and the wearer's main section was read */
inline int SpillAllowed(int isPack, int isBox, int wearerMainFound)
{
    return (isPack != 0 && isBox == 0 && wearerMainFound != 0) ? 1 : 0;
}
const int kAeNone = 0, kAeCell = 1, kAeFreeSquare = 2, kAeWearer = 3, kAeMerged = 4;
/* merged: the merge add (a take onto our own stack, owner 212) took it; placeAnswer: ItPlace in the destination section (1 the asked
   square, 2 another free square, 0 none, <0 faulted); spillAnswer: ItPlace in the wearer's main section (same values), asked only when
   allowed and the destination took nothing. A fault is never "placed". */
inline int AddEnd(int merged, int placeAnswer, int spillAllowed, int spillAnswer)
{
    if (merged != 0) return kAeMerged;
    if (placeAnswer == 1) return kAeCell;
    if (placeAnswer == 2) return kAeFreeSquare;
    if (spillAllowed != 0 && (spillAnswer == 1 || spillAnswer == 2)) return kAeWearer;
    return kAeNone;
}
inline int AddPlaced(int end) { return (end != kAeNone) ? 1 : 0; }
inline const char* AddEndWord(int end)
{
    switch (end)
    {
    case kAeCell: return "at the square the request recorded";
    case kAeFreeSquare: return "at another free square of the same section";
    case kAeWearer: return "in the wearer's own inventory (the pack had no free square)";
    case kAeMerged: return "onto our own matching stack";
    default: return "NOT placed";
    }
}

/* ---- 2. the settle follows the add ---- */
const int kSaDestroyHeld = 1, kSaPutBack = 2;
inline int SettleAfterAdd(int addPlaced) { return (addPlaced != 0) ? kSaDestroyHeld : kSaPutBack; }
/* the PLACED answer the holder gets: exactly the add's own answer */
inline int PlacedAnswer(int addPlaced) { return (addPlaced != 0) ? 1 : 0; }

/* ---- 3. the lines ---- */
const long long kSayFirst = 20;
inline int SayDue(long long n) { return (n >= 1 && (n <= kSayFirst || (n % 100) == 0)) ? 1 : 0; }
/* the IN line's cap note: once, at the first IN line that is not written */
inline int InCapNoteDue(long long n, int saidAlready) { return (saidAlready == 0 && n > kSayFirst && (n % 100) != 0) ? 1 : 0; }

/* ---- 4. the watch: what takes a taken item away again (items.cpp PtWatch*, by object identity) ----
   The second report (log lines 9300-9400, the friend's campfire '16848-nodes_otto1.mod...' out 0,0): takes 174 / 175 (units off a stack
   that stays) and 176 (the whole stack) were all built here - their ledger IN lines are written at their confirms (10712.998, 10713.157,
   10713.454); the two held-units takes then settled "yes-noSplit" 10 s later (the holder's split of a box that follows its record only
   never comes; only the box is re-asked - nothing is taken off our side there) - and the player saw the meat appear in the pack and then
   go. Nothing in the log says what removed it, so every object a take builds is watched for kWatchMs: its destroy (with the caller's own
   text), its removal from a section (guarded = a mod road), the engine's eat of it. */
const unsigned int kWatchMs = 300000;   /* 5 minutes */
const int kPwDestroyed = 1, kPwRemoved = 2, kPwRemovedGuarded = 4, kPwEaten = 8;
const int kWhoNone = 0, kWhoMod = 1, kWhoEngine = 2;
/* who took it: a removal under this game's own applying guard, or a destroy whose text is one of the mod's own ("coop ...", "T-...") is
   the MOD; an eat, an unguarded removal (the player's drag, the engine) or a destroy with any other text is the ENGINE / the player */
inline int WatchModText(const char* why)
{
    if (why == 0) return 0;
    if (why[0] == 'T') return (why[1] == '-') ? 1 : 0;
    return (why[0] == 'c' && why[1] == 'o' && why[2] == 'o' && why[3] == 'p') ? 1 : 0;
}
inline int WatchWho(int ev, const char* why)
{
    if (ev == 0) return kWhoNone;
    if ((ev & kPwRemovedGuarded) != 0) return kWhoMod;
    if ((ev & kPwDestroyed) != 0 && WatchModText(why) != 0) return kWhoMod;
    return kWhoEngine;
}
inline const char* WatchWhoWord(int who)
{
    if (who == kWhoMod) return "BY THE MOD (one of this game's own roads) - a taken item must never be taken away again on the mod's behalf";
    if (who == kWhoEngine) return "by the engine or the player (an eat, a use, a move)";
    return "?";
}
inline std::string WatchEventWords(int ev)
{
    std::string s;
    if ((ev & kPwRemovedGuarded) != 0) s += "removed from its section under the mod's own guard";
    if ((ev & kPwRemoved) != 0) { if (!s.empty()) s += ", "; s += "removed from its section (not guarded)"; }
    if ((ev & kPwEaten) != 0) { if (!s.empty()) s += ", "; s += "EATEN"; }
    if ((ev & kPwDestroyed) != 0) { if (!s.empty()) s += ", "; s += "DESTROYED"; }
    if (s.empty()) s = "nothing";
    return s;
}

}   /* namespace gzpacktake */

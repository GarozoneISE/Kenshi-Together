#pragma once
// gz-respawn (2026-12-07): WHY A TOWN GROUP WITH PEOPLE MISSING IS NOT REBUILT - the game's own marker rule, explained.
// The pure half, ONE header compiled into the plugin (towngen.cpp: the 5-day walk and `townres show`) and the offline suite.
//
// THE REPORT: "the barmen still have not respawned". Two bar keepers (template 'Barman' 1187-gamedata.base) died on the host on
// 2026-12-07: uid 40, leader of 'Ninjas Marchands_0' (town 44424-rebirth.mod, area 21,31) and uid 16, leader of 'Ninjas Marchands_1'
// (Le Hub 18919-Newwworld.mod, bar building 3384-TwoStorey.mod@20,32). Neither squad was wiped out (2 and 3 guards alive), so no
// WIPE-OUT, no DELETE and no deleted bit touched them; both towns' 5-day walks ran (rebuilt=0). Their squad template
// 44422-rebirth.mod has "regenerates" 0 (in Rebirth only gate guards regenerate; in gamedata.base none), so the game rebuilds such a
// group only when its marker 0x929150 picks it (townrebuild.h MarkOne): at least 60% of its original size missing AND the missing
// count within the town's regrow budget. One barman of four missing is 25%: the game itself never rebuilds that group.
//
// This header names, for one node of the marker's pass, the FIRST test of MarkOne that failed (MarkerWhy mirrors MarkerPass
// statement for statement, so its picks are exactly MarkerPass's - the suite checks that), the missing count the 60% share needs,
// and whether a line is worth saying. MarkerWhy changes nothing that is picked: the rule, the budget and the 120-hour period stay
// the game's (and towns2's). The KEEPER RULE further down is the one addition the owner approved (2026-12-07): a resident trader
// group whose keeper is dead is picked too. Since 2026-12-08 (THE KEEPER WALK, further down) it has its own cadence and sight rule.
#include "townrebuild.h"
#include <cstdlib>
#include <cstdio>

namespace gzrespawn {

// The first MarkOne test that failed (kPicked: none did - the marker picks the node)
enum Why
{
    kPicked = 0,       // picked (the 60% share within the budget, or a resident group whose recipe regenerates)
    kNotCounted,       // the node's handle does not resolve to a group (the engine's count skips it)
    kNotWhole,         // Platoon+0xC0 is not the null item type (a group split off / not whole)
    kSlaveGroup,       // Platoon+0xD8 == 0 (a slave group: never refreshed)
    kNoneMissing,      // nobody missing (orig - living <= 0)
    kShareShort,       // fewer than 60% of the original size missing, and the recipe does not regenerate (or a patrol)
    kBudgetShort,      // 60% missing, but more than the town's regrow budget has room for
    kTownDead,         // the town is dead (population manager byte +8): the marker never runs
    kWhyCount
};

inline const char* WhyName(int w)
{
    static const char* const n[kWhyCount] = { "picked", "notCounted", "notWhole", "slaveGroup", "noneMissing", "shareShort", "budgetShort", "townDead" };
    return (w >= 0 && w < kWhyCount) ? n[w] : "?";
}

// The smallest missing count m (1..orig) with orig x 0.6 <= m in the engine's double compare (MarkOne's share test); 0 when
// orig <= 0 (nothing can be missing).
inline int ShareNeed(int orig)
{
    if (orig <= 0) return 0;
    for (int m = 1; m <= orig; ++m)
        if ((double)orig * coopt2::kMarkerShare <= (double)m) return m;
    return orig;
}

// The room the budget leaves at this point of the pass, in MarkOne's own types: (int)(budget - (float)total)
inline int BudgetRoom(float budget, int total) { return (int)(budget - (float)total); }

// One node as MarkOne decides it, naming the first failed test. *total grows exactly as MarkOne grows it (only on a pick);
// *room (may be 0) gets the budget room the node saw.
inline int WhyOne(const coopt2::MarkIn& g, float budget, int allowRegen, int* total, int* room)
{
    if (room != 0) *room = BudgetRoom(budget, *total);
    if (g.counted == 0) return kNotCounted;
    if (g.whole == 0) return kNotWhole;
    if (g.canRefresh == 0) return kSlaveGroup;
    const int missing = g.orig - g.living;
    if (!(0 < missing)) return kNoneMissing;
    const bool share = ((double)g.orig * coopt2::kMarkerShare <= (double)missing);
    const bool fits = (missing <= (int)(budget - (float)*total));
    if (!((share && fits) || (allowRegen != 0 && g.regenerates != 0))) return share ? kBudgetShort : kShareShort;
    *total += missing;
    return kPicked;
}

// The whole pass, as MarkerPass: residents (nr, budget br, regenerating recipes allowed) then patrols (np, budget bp). Writes the
// Why of each node into whyRes / whyPat and the room it saw into roomRes / roomPat (either may be 0). Returns the picks - always
// MarkerPass's count, and whyX[i] == kPicked exactly where MarkerPass marks node i. *totalOut (may be 0): MarkerPass's running
// total after its last node - the keeper rule (below) starts from it, so it never takes budget room a marker pick used.
inline int MarkerWhyTotal(const coopt2::MarkIn* res, int nr, float br, const coopt2::MarkIn* pat, int np, float bp, int townDead,
                          unsigned char* whyRes, unsigned char* whyPat, int* roomRes, int* roomPat, int* totalOut)
{
    int total = 0, picked = 0;
    if (totalOut != 0) *totalOut = 0;
    if (townDead != 0)
    {
        for (int i = 0; i < nr; ++i) { whyRes[i] = (unsigned char)kTownDead; if (roomRes != 0) roomRes[i] = 0; }
        for (int i = 0; i < np; ++i) { whyPat[i] = (unsigned char)kTownDead; if (roomPat != 0) roomPat[i] = 0; }
        return 0;
    }
    for (int i = 0; i < np; ++i) if (pat[i].counted != 0) total += pat[i].living;
    for (int i = 0; i < nr; ++i) if (res[i].counted != 0) total += res[i].living;
    for (int i = 0; i < nr; ++i)
    {
        const int w = WhyOne(res[i], br, 1, &total, roomRes != 0 ? &roomRes[i] : 0);
        whyRes[i] = (unsigned char)w; if (w == kPicked) ++picked;
    }
    for (int i = 0; i < np; ++i)
    {
        const int w = WhyOne(pat[i], bp, 0, &total, roomPat != 0 ? &roomPat[i] : 0);
        whyPat[i] = (unsigned char)w; if (w == kPicked) ++picked;
    }
    if (totalOut != 0) *totalOut = total;
    return picked;
}
inline int MarkerWhy(const coopt2::MarkIn* res, int nr, float br, const coopt2::MarkIn* pat, int np, float bp, int townDead,
                     unsigned char* whyRes, unsigned char* whyPat, int* roomRes, int* roomPat)
{
    return MarkerWhyTotal(res, nr, br, pat, np, bp, townDead, whyRes, whyPat, roomRes, roomPat, 0);
}

// 1 = the walk says a line for this node: a group the marker did not pick that has somebody missing and could be picked one day
// (a counted, whole, non-slave group in a living town) - the "why is my shop keeper not back" line. The engine's own mark
// (Platoon+0x118, a regenerating group whose leader died) is a pick of its own: engineMarked 1 = no line.
inline int SayNotPicked(int why, int engineMarked)
{
    if (engineMarked != 0) return 0;
    return (why == kShareShort || why == kBudgetShort) ? 1 : 0;
}

// ---- THE KEEPER RULE (owner decision 2026-12-07 - NOT the game's rule) ------------------------------------------------------------
// A resident TRADER group (its squad template's "is trader" = 1) none of whose living members is made from one of its template's
// "leader" entries has lost its keeper (the barman, the shop keeper), even if its guards live. Such a group is rebuilt whole from its
// recipe through towns2's own sleep-and-wake (the guards and the stock re-roll as the template says). The group is counted, whole and
// not a slave group, the town is not dead, and the walk's refusals after a pick (coopt2::GroupVerdict: dead, asleep, none alive,
// uniques, sub-squads, jailed, carried, player, not held) and the not-run-here rule apply unchanged. Patrols are never picked by it.
// KeeperOne / KeeperPass below are the 2026-12-07 form (inside the 5-day walk, from the marker's final budget total); since 2026-12-08
// the rule runs in its OWN walk (THE KEEPER WALK, at the end of this header) - KeeperDeadWhy is the shared fact test.
enum KeeperWhy
{
    kKpPicked = 0,       // picked by the keeper rule
    kKpNotResident,      // a patrol (the rule is for resident groups)
    kKpTownDead,         // the town is dead: nothing is picked
    kKpAlreadyPicked,    // the marker or the engine's own mark already picked it (one pick, the game's)
    kKpNotCounted,       // the node does not resolve to a group
    kKpNotWhole,         // not whole (Platoon+0xC0)
    kKpSlaveGroup,       // a slave group (Platoon+0xD8 == 0)
    kKpNotTrader,        // the template's "is trader" is 0 (or absent): the rule does not apply
    kKpNoLeaderEntry,    // the template has no "leader" entry: no keeper to miss
    kKpAsleep,           // the group is asleep: its people are not loaded, so whether its keeper lives cannot be told (not said)
    kKpUnread,           // a fact could not be read (the flag, the leader entries, or the living members' templates)
    kKpKeeperLives,      // a living member is made from a leader entry: the keeper is alive
    kKpBudgetShort,      // the keeper is dead, but the town's regrow budget has no room for the group's missing count
    kKpWhyCount
};

inline const char* KeeperWhyName(int w)
{
    static const char* const n[kKpWhyCount] = { "picked", "notResident", "townDead", "alreadyPicked", "notCounted", "notWhole", "slaveGroup",
                                                "notTrader", "noLeaderEntry", "asleep", "unread", "keeperLives", "budgetShort" };
    return (w >= 0 && w < kKpWhyCount) ? n[w] : "?";
}

// What the plugin read of one group for the rule; -1 = not read
struct KeeperFacts
{
    int trader;          // the squad template's "is trader" (1 / 0 - a missing key is 0, the engine's answer)
    int leaderEntries;   // the template's "leader" list entries that resolve to a character template
    int awake;           // 1 the group is awake (its people loaded), 0 asleep
    int keeperLiving;    // living members whose own template (Character+0x40) is one of those entries (awake groups only)
};
inline KeeperFacts KeeperFactsNone() { KeeperFacts k; k.trader = -1; k.leaderEntries = -1; k.awake = -1; k.keeperLiving = -1; return k; }

// 1 = a squad template's reference list named "leader" (the list whose entries make the group's leader - the keeper of a shop or bar)
inline int IsLeaderList(const char* name, unsigned long long len)
{
    if (name == 0 || len != 6) return 0;
    const char* k = "leader";
    for (int j = 0; j < 6; ++j) if (name[j] != k[j]) return 0;
    return 1;
}

// The budget the rule asks for a group: its missing count, at least 1 (the keeper - a group whose original size reads no larger than
// its living count still lost him)
inline int KeeperNeed(const coopt2::MarkIn& g) { const int m = g.orig - g.living; return m > 0 ? m : 1; }

// The rule's fact test for one group, budget aside: kKpPicked = the keeper is dead and the group may be rebuilt by the rule; else the
// first test that failed (townDead, notCounted, notWhole, slaveGroup, notTrader, noLeaderEntry, unread, asleep, keeperLives).
inline int KeeperDeadWhy(const coopt2::MarkIn& g, const KeeperFacts& k, int townDead)
{
    if (townDead != 0) return kKpTownDead;
    if (g.counted == 0) return kKpNotCounted;
    if (g.whole == 0) return kKpNotWhole;
    if (g.canRefresh == 0) return kKpSlaveGroup;
    if (k.trader < 0) return kKpUnread;
    if (k.trader == 0) return kKpNotTrader;
    if (k.leaderEntries < 0) return kKpUnread;
    if (k.leaderEntries == 0) return kKpNoLeaderEntry;
    if (k.awake < 0) return kKpUnread;
    if (k.awake == 0) return kKpAsleep;
    if (k.keeperLiving < 0) return kKpUnread;
    if (k.keeperLiving > 0) return kKpKeeperLives;
    return kKpPicked;
}

// One resident node. *total grows by KeeperNeed on a pick (the next group sees the smaller room); *room (may be 0) = the room it saw.
inline int KeeperOne(const coopt2::MarkIn& g, const KeeperFacts& k, int resident, int townDead, int alreadyPicked, float budget, int* total, int* room)
{
    if (room != 0) *room = BudgetRoom(budget, *total);
    if (resident == 0) return kKpNotResident;
    if (townDead != 0) return kKpTownDead;
    if (alreadyPicked != 0) return kKpAlreadyPicked;
    const int w = KeeperDeadWhy(g, k, 0);
    if (w != kKpPicked) return w;
    const int need = KeeperNeed(g);
    if (need > (int)(budget - (float)*total)) return kKpBudgetShort;
    *total += need;
    return kKpPicked;
}

// The rule over the resident list, after the marker's pass: res / kf / alreadyPicked (1 = the marker or the engine's mark picked node
// i) for nr nodes, the residents' budget br, and the marker's final total (MarkerWhyTotal). Writes each node's KeeperWhy into why and
// the room it saw into room (may be 0). Returns the keeper picks.
inline int KeeperPass(const coopt2::MarkIn* res, const KeeperFacts* kf, const unsigned char* alreadyPicked, int nr, float br, int townDead,
                      int totalAfterMarker, unsigned char* why, int* room)
{
    int total = totalAfterMarker, picked = 0;
    for (int i = 0; i < nr; ++i)
    {
        const int w = KeeperOne(res[i], kf[i], 1, townDead, alreadyPicked[i], br, &total, room != 0 ? &room[i] : 0);
        why[i] = (unsigned char)w; if (w == kKpPicked) ++picked;
    }
    return picked;
}

// The walk's pick for one group: the marker's, the engine's own mark, or the keeper rule's. 1 = picked (GroupVerdict then decides).
inline int WalkPicked(int byMarker, int engineMark, int byKeeper) { return (byMarker != 0 || engineMark != 0 || byKeeper != 0) ? 1 : 0; }

// 1 = the walk says a keeper-rule line for a resident group it did not pick: a trader group whose keeper is dead and the budget has no
// room, or a group whose facts could not be read (its keeper cannot be told).
inline int KeeperSayNotPicked(int why) { return (why == kKpBudgetShort || why == kKpUnread) ? 1 : 0; }

// THE CASE THAT CANNOT BE SETTLED OFFLINE: the engine may take a group out of its town's lists when its leader dies (the population
// manager's remove 0x795F90; townrebuild.h). The walk reads only the lists, so it would never see that group. The plugin therefore also
// looks at every AWAKE group whose home town (Ownerships+0x30) is this town: one that is on neither list, is a trader group and has
// lost its keeper. 1 = such a group. Since 2026-12-08 the keeper walk (below) rebuilds it the same way as a listed one - the mark and
// the engine's own sleep-and-wake need no list (setupCheck 0x4FF040 consumes the mark at the wake, list or not) - with every refusal
// (a group the engine declared dead, +0x1F0, is refused by GroupVerdict: the engine is done with it). No list entry is written: the
// mod knows no engine call that adds a group to a town's list, and the lists are the engine's hash containers.
inline int OffListKeeperLost(int homeIsTown, int onLists, const KeeperFacts& k)
{
    return (homeIsTown != 0 && onLists == 0 && k.trader == 1 && k.leaderEntries > 0 && k.awake == 1 && k.keeperLiving == 0) ? 1 : 0;
}

// ---- THE KEEPER WALK (owner decisions 2026-12-08) -----------------------------------------------------------------------------------
// The report: players are always in the Hub, and its dead keepers never came back - the keeper rule ran only inside the 5-day walk,
// and that walk refuses any pick with a player within coopt2::kSightUnits (500 m: the whole town). Now:
// 1. SIGHT: a keeper pick waits only while a PLAYER CHARACTER (this game's own or a copy of another player's) stands INSIDE the group's
//    home building or JUST IN FRONT of it (KeeperNearHome): the building's box (Building+0x27C, its world Ogre box: centre, half-size)
//    on the ground plane, each half-size held within [kKeeperHomeMinHalf, kKeeperHomeMaxHalf], grown by kKeeperHomeMarginUnits on
//    every side; a box not loaded yet reads as a circle of kKeeperHomeNoBoxUnits around the building's position. A group with no
//    home building keeps the full sight rule (coopt2::kSightUnits). Every other pick (the 60% marker, the engine's mark) keeps the
//    full sight rule, unchanged.
// 2. DELAY: the holder notes the in-game hour a group is first seen keeper-dead (per group id, in its memory) and rebuilds it once
//    kKeeperDelayHours have passed and the conditions hold (KeeperDue); it looks every kKeeperCheckHours in-game hours per town
//    (KeeperCheckDue). A rebuild asked and not seen to bring the keeper back is not asked again before another kKeeperDelayHours.
// 3. OFF-LIST groups (OffListKeeperLost) go the same road.
// THE BUDGET IS NOT APPLIED to the keeper walk: the rebuild restores the group to its own recipe (never more people than the group
// had), and the marker's room arithmetic (the residents' budget against the living of BOTH lists) can be below the keeper's need in a
// town with many patrols, which would hold the keeper back for good. The room is still computed and said on the lines.
const double kKeeperDelayHours = 24.0;          // 1 in-game day after the death is first noticed
const double kKeeperDelayMaxHours = 24.0;       // the TEST lever's ceiling (`townres keeperdelay <hours>`)
const double kKeeperCheckHours = 2.0;           // the keeper walk's look, per town
const float  kKeeperHomeMarginUnits = 50.0f;    // 5 m around the box: the doorway, the porch, the step in front (10 units = 1 m)
const float  kKeeperHomeMinHalf = 50.0f;        // a box under 5 m half-size reads as 5 m (a stall)
const float  kKeeperHomeMaxHalf = 600.0f;       // a box over 60 m half-size is not one building's: held at 60 m
const float  kKeeperHomeNoBoxUnits = 250.0f;    // 25 m around the building's position while its box is not loaded

// 1 = the building's box (centre x,y,z, half-size x,y,z) is a real one: every half-size above 0 and finite, the centre finite
inline int KeeperBoxReal(const float* box)
{
    if (box == 0) return 0;
    for (int i = 0; i < 6; ++i) if (!(box[i] == box[i]) || box[i] > 1.0e7f || box[i] < -1.0e7f) return 0;
    return (box[3] > 0.0f && box[4] > 0.0f && box[5] > 0.0f) ? 1 : 0;
}
inline float KeeperHalf(float h) { return h < kKeeperHomeMinHalf ? kKeeperHomeMinHalf : (h > kKeeperHomeMaxHalf ? kKeeperHomeMaxHalf : h); }

// The home test: 1 = a player character stands in or in front of the home building (or the player table could not be read whole:
// np < 0 - read as there); 0 = none; -1 = no home building (hasB 0): the caller keeps the full sight rule. box may be 0 (not read).
inline int KeeperNearHome(const float* plx, const float* plz, int np, int hasB, float bx, float bz, const float* box)
{
    if (hasB == 0) return -1;
    if (np < 0) return 1;
    if (KeeperBoxReal(box) != 0)
    {
        const float hx = KeeperHalf(box[3]) + kKeeperHomeMarginUnits, hz = KeeperHalf(box[5]) + kKeeperHomeMarginUnits;
        for (int i = 0; i < np; ++i)
        {
            const float dx = plx[i] - box[0], dz = plz[i] - box[2];
            if (dx <= hx && dx >= -hx && dz <= hz && dz >= -hz) return 1;
        }
        return 0;
    }
    return coopt2::WithinAny(plx, plz, np, &bx, &bz, 1, kKeeperHomeNoBoxUnits) != 0 ? 1 : 0;
}

// 1 = the town's keeper walk looks now: forced (the TEST verb), never looked, the clock went back, or kKeeperCheckHours passed
inline int KeeperCheckDue(double lastCheck, double now, int forced)
{
    if (now < 0.0) return 0;
    if (forced != 0 || lastCheck < 0.0 || now < lastCheck) return 1;
    return (now - lastCheck >= kKeeperCheckHours) ? 1 : 0;
}

// Where a keeper-dead group stands on its delay. since: the hour it was first seen keeper-dead (-1 = not yet); lastAsk: the hour its
// last rebuild was asked (-1 = never); delay: kKeeperDelayHours (or the TEST lever's)
enum KeeperDueStep { kKdFirst = 0, kKdClockBack, kKdTooSoon, kKdRetryWait, kKdDue, kKdSteps };
inline const char* KeeperDueName(int s)
{
    static const char* const n[kKdSteps] = { "firstSeen", "clockBack", "tooSoon", "retryWait", "due" };
    return (s >= 0 && s < kKdSteps) ? n[s] : "?";
}
inline int KeeperDue(double since, double lastAsk, double now, double delay)
{
    if (since < 0.0) return kKdFirst;
    if (now < since) return kKdClockBack;
    if (now - since < delay) return kKdTooSoon;
    if (lastAsk >= 0.0 && now >= lastAsk && now - lastAsk < delay) return kKdRetryWait;
    return kKdDue;
}
// The hours left before a group is due (0 when due)
inline double KeeperHoursLeft(double since, double lastAsk, double now, double delay)
{
    double left = 0.0;
    if (since >= 0.0 && now >= since && now - since < delay) left = delay - (now - since);
    if (lastAsk >= 0.0 && now >= lastAsk && now - lastAsk < delay && delay - (now - lastAsk) > left) left = delay - (now - lastAsk);
    return left;
}

// What the keeper walk does with a keeper-dead group. dueStep: KeeperDue; verdict: coopt2::GroupVerdict with `seen` from the home
// test (only read when due - pass coopt2::kNotMarked otherwise); asleepAct: coopt2::AsleepAct for an asleep group (else kQueue).
enum KeeperAct { kKaRebuild = 0, kKaMarkAsleep, kKaFirstSeen, kKaTooSoon, kKaRetryWait, kKaPlayerHome, kKaRefused, kKaClockBack, kKaActs };
inline const char* KeeperActName(int a)
{
    static const char* const n[kKaActs] = { "rebuild", "markAsleep", "firstSeen", "tooSoon", "retryWait", "playerHome", "refused", "clockBack" };
    return (a >= 0 && a < kKaActs) ? n[a] : "?";
}
inline int KeeperActOf(int dueStep, int verdict, int asleepAct)
{
    if (dueStep == kKdFirst) return kKaFirstSeen;
    if (dueStep == kKdClockBack) return kKaClockBack;
    if (dueStep == kKdTooSoon) return kKaTooSoon;
    if (dueStep == kKdRetryWait) return kKaRetryWait;
    if (verdict == coopt2::kQueue) return kKaRebuild;
    if (verdict == coopt2::kSeen) return kKaPlayerHome;
    if (verdict == coopt2::kAsleep) return asleepAct == coopt2::kQueue ? kKaMarkAsleep : kKaRefused;
    return kKaRefused;
}
// 1 = the group's noted hour is kept after this walk: the keeper is still dead (kKpPicked), or it cannot be told now (asleep,
// unread); 0 = dropped (the keeper lives, the group is no longer the rule's, or the town is dead)
inline int KeeperKeepNote(int keeperWhy)
{
    return (keeperWhy == kKpPicked || keeperWhy == kKpAsleep || keeperWhy == kKpUnread) ? 1 : 0;
}

// An in-game hour as "hour 1234.50 (day 51 10:30)" - day = whole days since hour 0 (the line says when the death was noticed)
inline std::string KeeperHourText(double h)
{
    if (!(h == h) || h < 0.0) return "hour ?";
    const long long day = (long long)(h / 24.0);
    const double inDay = h - (double)day * 24.0;
    int hh = (int)inDay, mm = (int)((inDay - (double)hh) * 60.0 + 0.5);
    if (mm >= 60) { mm -= 60; ++hh; }
    if (hh >= 24) { hh = 23; mm = 59; }
    char b[80];
    _snprintf(b, sizeof(b) - 1, "hour %.2f (day %lld %02d:%02d)", h, day, hh, mm);
    b[sizeof(b) - 1] = 0;
    return std::string(b);
}

// TEST-ONLY lever `townres keeperdelay <hours 0-24> | keeperdelay show` (args without the verb word): 1 = set (*hours), 2 = show,
// 0 = not this lever's words or a bad number. Players never change it: kKeeperDelayHours.
inline int KeeperDelayParse(const std::string& args, double* hours)
{
    std::string t[3]; int n = 0;
    {
        std::string cur;
        for (size_t i = 0; i <= args.size(); ++i)
        {
            const char ch = (i < args.size()) ? args[i] : ' ';
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { if (!cur.empty()) { if (n < 3) t[n] = cur; ++n; cur.clear(); } }
            else cur += ch;
        }
    }
    if (n != 2 || t[0] != "keeperdelay") return 0;
    if (t[1] == "show") return 2;
    char* end = 0;
    const double h = strtod(t[1].c_str(), &end);
    if (end == t[1].c_str() || *end != 0 || !(h == h) || h < 0.0 || h > kKeeperDelayMaxHours) return 0;
    *hours = h;
    return 1;
}

}   // namespace gzrespawn

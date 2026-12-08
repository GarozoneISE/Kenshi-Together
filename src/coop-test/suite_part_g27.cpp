/* src/coop-test/suite_part_g27.cpp - GUARD G27 (2026-12-08): A DEPOSIT THE BOX'S WRITER REFUSES SAYS WHY, AND IS NOT REPLAYED
 * A THOUSAND TIMES.
 *
 * The defect (host log 2026-12-08, 6330.9 to 6400): Rin (the host's character, goal 242 'Se debarrasse de ressources') had Kenshi's
 * own storing put her raw meat into a campfire of the friend's zone (section 'in1', cell 0,0). The friend's game, the box's writer,
 * refused every give of a whole stack (x5) because the fire's input stack had room for fewer units than asked (ItOwnerGive ->
 * ItGiveFullMerge: coopgive::GiveFullAction kFmNoRoom, all or nothing). The escrow came back, the engine tried again at once: 1096
 * refusals in 60 s, the meat "teleporting" between the pack and the fire; the host's log could only say "REFUSED by the game asked".
 * Between two goals the plan read "(none)" and G21 refused the give itself.
 * The rules (src/common/givecount.h, G27 block):
 *   - the writer's refusal reason (kRw*), from its request watch (WatchWhy), on the ITEM_CONFIRM's price field of a refusal with no
 *     trade (WirePrice / WireWhy) - no protocol change;
 *   - the refusal loop: kLoopK refusals of the same (character, box, item) within kLoopWindowMs pause that character's gives with no
 *     click into that box (kLoopPauseMs, doubled, at most kLoopPauseMaxMs); a yes clears it; a click is never paused (PauseVerdict);
 *   - the recent goal: a plan that reads no goal is judged by the storing / work goal that explained the character's give at most
 *     kRecentGoalMs ago (GoalMemo, RecentVerdict).
 * These tests sweep the rules, replay the incident (the old road asks about a thousand times, the new one a handful, and no unit is
 * made or lost on the way), and check the wiring in items.cpp and net/session.cpp.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <string>
#include <cstdio>
#include "suite.h"
#include "../common/givecount.h"

namespace suite {
namespace {

namespace gc = givecount;

std::string G27N(long long v) { char b[32]; std::sprintf(b, "%lld", v); return std::string(b); }
/* a constant read through a call, so /W4 does not call a constant check a constant expression (C4127) */
long long G27V(long long v) { return v; }

/* One replayed minute of the incident. The engine retries a give with no click every stepMs; the writer's input cell holds `cellQty`
   of a stack capped at `cap`; each give asks `ask` units (a whole stack of Rin's). The asker's road: the pause verdict first (no ask
   while paused), else the units are lifted into escrow, the writer answers, a refusal puts the escrow back. Returns the asks sent;
   *conserveBad counts steps where Rin + escrow + box did not hold the starting total. */
int G27ReplayAsks(int useLoop, int stepMs, int seconds, int rinUnits, int cellQty, int cap, int ask, int* conserveBad, int* pausesOut)
{
    gc::LoopRow t[8];
    gc::LoopClear(t, 8);
    const unsigned int uid = 26630u, box = gc::Fnv("16848-nodes_otto1.mod@20,32@-513837,37099,16295"), sid = gc::Fnv("42243-rebirth.mod");
    int rin = rinUnits, escrow = 0, inBox = cellQty, asks = 0, pauses = 0;
    const int total = rin + escrow + inBox;
    *conserveBad = 0;
    unsigned int now = 0xFFFF0000u;   /* the clock wraps inside the minute */
    for (int ms = 0; ms < seconds * 1000; ms += stepMs, now += (unsigned int)stepMs)
    {
        int ng = gc::NoGestureGive(1, 1, 1, 242, 0, 0, 0);   /* goal 242: a storing goal */
        if (useLoop != 0) ng = gc::PauseVerdict(ng, gc::LoopPaused(t, 8, uid, box, sid, now));
        if (ng == gc::kNgPaused || ng == gc::kNgRefuse) continue;   /* refused here: the engine's move undone, nothing asked */
        if (rin < ask) continue;
        rin -= ask; escrow += ask; ++asks;                          /* lifted into the give's escrow, the writer asked */
        const int ok = (cap - inBox >= ask) ? 1 : 0;                /* the writer's all-or-nothing room test (GiveFullAction) */
        if (ok != 0) { inBox += escrow; escrow = 0; if (useLoop != 0) gc::LoopNoteYes(t, 8, uid, box, sid); }
        else
        {
            rin += escrow; escrow = 0;                              /* the escrow goes back */
            if (useLoop != 0 && gc::LoopNoteRefused(t, 8, uid, box, sid, gc::kRwNoRoom, now) != 0u) ++pauses;
        }
        if (rin + escrow + inBox != total) ++*conserveBad;
    }
    if (pausesOut != 0) *pausesOut = pauses;
    return asks;
}

}   /* namespace */

/* G27: the writer's reason - watch mapping, names, the wire's price field (both directions, an older game on either side) */
void t_g27_refuse_why()
{
    if (G27V(gc::kRwWatchN) != 21) Fail("G27 why: the watch has 21 counters (items.cpp kReqWhyN)");
    /* the watch order: index i is reason i + 1 */
    if (gc::WatchWhy(0, 0, 0, 0, 0, 0) != gc::kRwBadDir || gc::WatchWhy(3, 0, 0, 0, 0, 1) != gc::kRwBusy
        || gc::WatchWhy(7, 0, 0, 0, 0, 0) != gc::kRwNotHolder || gc::WatchWhy(9, 0, 0, 0, 0, 0) != gc::kRwPolicy
        || gc::WatchWhy(20, 0, 0, 0, 0, 1) != gc::kRwShadowed)
        Fail("G27 why: a watch counter maps to the wrong reason");
    /* placeFailed told apart: the incident's no room on the stack, no square at all, or plain */
    if (gc::WatchWhy(16, 1, 0, 6, 0, 1) != gc::kRwNoRoom) Fail("G27 why: a box give whose stack had no room for every unit is not noRoom");
    if (gc::WatchWhy(16, 0, 1, 6, 0, 1) != gc::kRwNoSquare) Fail("G27 why: no free square and no stack is not noFreeSquare");
    if (gc::WatchWhy(16, 0, 0, 6, 0, 1) != gc::kRwPlaceFailed) Fail("G27 why: a plain place failure is not placeFailed");
    if (gc::WatchWhy(12, 1, 0, 1, 0, 1) != gc::kRwNoItem) Fail("G27 why: the no-room mark leaks onto another reason");
    /* nothing rose */
    if (gc::WatchWhy(-1, 0, 0, 11, 1, 1) != gc::kRwTheft) Fail("G27 why: the theft refusal is not named");
    if (gc::WatchWhy(-1, 0, 0, 3, 0, 1) != gc::kRwOther) Fail("G27 why: a refusal code with no counter is not 'other'");
    if (gc::WatchWhy(-1, 0, 0, 0, 0, 1) != gc::kRwAfterMove) Fail("G27 why: a refusal after the cell was reached is not 'after the move'");
    if (gc::WatchWhy(-1, 0, 0, 0, 0, 0) != gc::kRwNotReached) Fail("G27 why: a box that did not resolve is not 'notReached'");
    if (gc::WatchWhy(21, 0, 0, 0, 0, 0) != gc::kRwNotReached) Fail("G27 why: an index past the watch is read as a counter");
    /* names: every reason has its own, the incident's says stack limit */
    for (int w = 0; w < gc::kRwCount; ++w)
    {
        const std::string nm = gc::RefuseWhyName(w);
        if (nm.empty() || nm == "unknown reason") Fail("G27 why: reason " + G27N(w) + " has no name");
        for (int v = 0; v < w; ++v) if (nm == gc::RefuseWhyName(v)) Fail("G27 why: reasons " + G27N(v) + " and " + G27N(w) + " share a name");
    }
    if (std::string(gc::RefuseWhyName(gc::kRwNoRoom)).find("stack limit") == std::string::npos) Fail("G27 why: noRoom does not say stack limit");
    if (std::string(gc::RefuseWhyName(gc::kRwCount)) != "unknown reason" || std::string(gc::RefuseWhyName(-1)) != "unknown reason")
        Fail("G27 why: an out-of-range reason is named");
    /* the wire: a refusal with no trade carries the reason in the price field; everything else keeps its price */
    for (int w = 1; w < gc::kRwCount; ++w)
    {
        const int onWire = gc::WirePrice(0, 0, 0, w);
        if (onWire != w || gc::WireWhy(0, 0, onWire) != w) Fail("G27 wire: reason " + G27N(w) + " does not survive the price field");
    }
    if (gc::WirePrice(0, 0, 0, 0) != 0 || gc::WireWhy(0, 0, 0) != 0) Fail("G27 wire: no reason must stay a 0 price (what an older writer sends)");
    if (gc::WirePrice(1, 0, 0, 25) != 0 || gc::WireWhy(1, 0, 25) != 0) Fail("G27 wire: an ok carries a reason");
    if (gc::WirePrice(0, 1, 0, 25) != 0 || gc::WireWhy(0, 2, 25) != 0) Fail("G27 wire: a trade's refusal carries a reason in its price");
    if (gc::WirePrice(1, 1, 150, 0) != 150 || gc::WirePrice(1, 2, 90, 25) != 90) Fail("G27 wire: a settled price is not sent as it is");
    if (gc::WirePrice(0, 0, 0, gc::kRwCount) != 0 || gc::WirePrice(0, 0, 0, -3) != 0) Fail("G27 wire: an out-of-range reason is sent");
    if (gc::WireWhy(0, 0, gc::kRwCount) != 0 || gc::WireWhy(0, 0, -1) != 0) Fail("G27 wire: an out-of-range price is read as a reason");
    /* an older decoder refuses a negative price and nothing else about it: every reason is a small positive number */
    for (int w = 0; w < gc::kRwCount; ++w) if (gc::WirePrice(0, 0, 0, w) < 0) Fail("G27 wire: a reason an older game would refuse as a negative price");
}

/* G27: the refusal loop - K in the window pauses, fewer or slower does not, a pause doubles and is capped, a yes clears, a click is
   never paused, other characters / boxes / items are not touched, the clock may wrap */
void t_g27_loop()
{
    if (G27V(gc::kLoopK) != 3 || G27V(gc::kLoopWindowMs) != 10000 || G27V(gc::kLoopPauseMs) != 30000 || G27V(gc::kLoopPauseMaxMs) != 120000)
        Fail("G27 loop: K 3 in 10 s, a 30 s pause, at most 120 s");
    gc::LoopRow t[4];
    gc::LoopClear(t, 4);
    const unsigned int u = 7u, b = gc::Fnv("box A"), s = gc::Fnv("meat");
    unsigned int now = 1000u;
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now) != 0u || gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now + 100u) != 0u)
        Fail("G27 loop: fewer than K refusals pause");
    if (gc::LoopPaused(t, 4, u, b, s, now + 200u) != 0) Fail("G27 loop: paused before K");
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now + 200u) != 30000u) Fail("G27 loop: the K-th refusal in the window does not pause 30 s");
    if (gc::LoopPaused(t, 4, u, b, s, now + 201u) == 0 || gc::LoopPaused(t, 4, u, b, s, now + 30199u) == 0) Fail("G27 loop: not paused during the pause");
    if (gc::LoopPaused(t, 4, u, b, s, now + 30200u) != 0) Fail("G27 loop: still paused after 30 s");
    /* refusals still in flight during the pause neither lengthen nor restart it */
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now + 300u) != 0u || gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now + 400u) != 0u
        || gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, now + 500u) != 0u)
        Fail("G27 loop: a refusal during the pause starts another");
    if (gc::LoopPaused(t, 4, u, b, s, now + 30200u) != 0) Fail("G27 loop: a refusal in flight lengthened the pause");
    /* others are not paused */
    if (gc::LoopPaused(t, 4, 8u, b, s, now + 1000u) != 0 || gc::LoopPaused(t, 4, u, gc::Fnv("box B"), s, now + 1000u) != 0
        || gc::LoopPaused(t, 4, u, b, gc::Fnv("ore"), now + 1000u) != 0)
        Fail("G27 loop: another character, box or item is paused");
    /* the verdict: only an allowing verdict becomes paused; a click (not judged) and a refusal stand */
    if (gc::PauseVerdict(gc::kNgStore, 1) != gc::kNgPaused || gc::PauseVerdict(gc::kNgJob, 1) != gc::kNgPaused
        || gc::PauseVerdict(gc::kNgTarget, 1) != gc::kNgPaused || gc::PauseVerdict(gc::kNgOwn, 1) != gc::kNgPaused
        || gc::PauseVerdict(gc::kNgRecent, 1) != gc::kNgPaused)
        Fail("G27 loop: an allowed give with no click into a paused box is not paused");
    if (gc::PauseVerdict(gc::kNgNotJudged, 1) != gc::kNgNotJudged) Fail("G27 loop: a click is paused");
    if (gc::PauseVerdict(gc::kNgRefuse, 1) != gc::kNgRefuse) Fail("G27 loop: a refusal is turned into a pause");
    if (gc::PauseVerdict(gc::kNgStore, 0) != gc::kNgStore) Fail("G27 loop: a give is paused with no pause");
    if (gc::NoGestureGive(0, 1, 1, 242, 0, 0, 0) != gc::kNgNotJudged) Fail("G27 loop: a click is judged by the no-gesture rule");
    /* after the pause: a new window; the next pause is 60 s, then 120 s, then capped */
    unsigned int t2 = now + 31000u;
    gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2); gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 1u);
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 2u) != 60000u) Fail("G27 loop: the second pause is not 60 s");
    t2 += 61000u;
    gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2); gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 1u);
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 2u) != 120000u) Fail("G27 loop: the third pause is not 120 s");
    t2 += 121000u;
    gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2); gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 1u);
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 2u) != 120000u) Fail("G27 loop: a pause grows past 120 s");
    /* a yes clears the row: no pause, and the next pause is short again */
    gc::LoopNoteYes(t, 4, u, b, s);
    if (gc::LoopPaused(t, 4, u, b, s, t2 + 10u) != 0) Fail("G27 loop: a yes does not end the pause");
    t2 += 200u;
    gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2); gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 1u);
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, t2 + 2u) != 30000u) Fail("G27 loop: after a yes the pause does not start at 30 s again");
    /* slower than the window: never a pause */
    gc::LoopClear(t, 4);
    for (int i = 0; i < 10; ++i)
        if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, 5000u + (unsigned int)i * 6000u) != 0u && i < 2)
            Fail("G27 loop: two refusals pause");
    gc::LoopClear(t, 4);
    for (int i = 0; i < 10; ++i)
        if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwNoRoom, 5000u + (unsigned int)i * 10001u) != 0u)
            Fail("G27 loop: refusals further apart than the window pause (" + G27N(i) + ")");
    /* the clock wraps */
    gc::LoopClear(t, 4);
    const unsigned int w0 = (unsigned int)G27V(0xFFFFFF00LL);
    gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwBusy, w0); gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwBusy, w0 + 100u);
    if (gc::LoopNoteRefused(t, 4, u, b, s, gc::kRwBusy, w0 + 200u) != 30000u) Fail("G27 loop: a window across the clock's wrap does not pause");
    if (gc::LoopPaused(t, 4, u, b, s, w0 + 1000u) == 0 || gc::LoopPaused(t, 4, u, b, s, w0 + 30201u) != 0) Fail("G27 loop: a pause across the wrap is wrong");
    if (t[gc::LoopFind(t, 4, u, b, s)].lastWhy != gc::kRwBusy) Fail("G27 loop: the row does not keep the last reason");
    /* a full table takes its oldest row */
    gc::LoopClear(t, 4);
    for (unsigned int k = 0; k < 4u; ++k) gc::LoopNoteRefused(t, 4, 100u + k, b, s, gc::kRwNoRoom, 1000u + k);
    gc::LoopNoteRefused(t, 4, 200u, b, s, gc::kRwNoRoom, 2000u);
    if (gc::LoopFind(t, 4, 100u, b, s) >= 0 || gc::LoopFind(t, 4, 101u, b, s) < 0 || gc::LoopFind(t, 4, 200u, b, s) < 0)
        Fail("G27 loop: a full table does not replace its oldest row");
    if (gc::LoopNoteRefused(t, 0, u, b, s, gc::kRwNoRoom, 1u) != 0u) Fail("G27 loop: an empty table pauses");
}

/* G27: the recent goal - a plan that reads no goal within 3 s of a storing / work goal stands; later, another character, or a real
   goal that explains nothing does not */
void t_g27_recent_goal()
{
    if (G27V(gc::kRecentGoalMs) != 3000) Fail("G27 goal: the memory lasts 3 s");
    gc::GoalMemo m[4];
    gc::GoalMemoClear(m, 4);
    int ty = 0;
    if (gc::GoalMemoRecent(m, 4, 26630u, 100u, &ty) != 0) Fail("G27 goal: an empty memory remembers");
    /* the incident: goal 242 explains the give (kNgStore), 0.4 s later the plan reads none */
    gc::GoalMemoNote(m, 4, 26630u, gc::kNgStore, 242, 6331000u);
    const int none = gc::NoGestureGive(1, 1, 0, 0, 0, 0, 0);
    if (none != gc::kNgRefuse) Fail("G27 goal: G21's refusal of no goal moved");
    const int rec = gc::GoalMemoRecent(m, 4, 26630u, 6331400u, &ty);
    if (rec == 0 || ty != 242) Fail("G27 goal: the storing goal of 0.4 s ago is not remembered");
    if (gc::RecentVerdict(none, 0, 0, rec) != gc::kNgRecent) Fail("G27 goal: no goal between two goals is still refused (G21's '(none)')");
    if (gc::RecentVerdict(gc::NoGestureGive(1, 1, 1, 0, 0, 0, 0), 1, 0, rec) != gc::kNgRecent) Fail("G27 goal: a goal of type 0 is not read as no goal");
    if (gc::GoalMemoRecent(m, 4, 26630u, 6334000u, &ty) == 0) Fail("G27 goal: forgotten before 3 s");
    if (gc::GoalMemoRecent(m, 4, 26630u, 6334001u, &ty) != 0) Fail("G27 goal: remembered after 3 s");
    if (gc::RecentVerdict(none, 0, 0, 0) != gc::kNgRefuse) Fail("G27 goal: no goal and no memory stands");
    if (gc::GoalMemoRecent(m, 4, 99u, 6331400u, &ty) != 0) Fail("G27 goal: another character inherits the goal");
    /* a real goal that explains nothing is not rescued by the memory */
    const int other = gc::NoGestureGive(1, 1, 1, 5, 0, 0, 0);
    if (other != gc::kNgRefuse || gc::RecentVerdict(other, 1, 5, 1) != gc::kNgRefuse) Fail("G27 goal: a real goal that explains nothing is allowed");
    /* only a storing goal or a held job is remembered */
    gc::GoalMemoClear(m, 4);
    gc::GoalMemoNote(m, 4, 5u, gc::kNgTarget, 26, 1000u);
    gc::GoalMemoNote(m, 4, 6u, gc::kNgOwn, 30, 1000u);
    gc::GoalMemoNote(m, 4, 7u, gc::kNgRefuse, 0, 1000u);
    gc::GoalMemoNote(m, 4, 0u, gc::kNgStore, 242, 1000u);
    if (gc::GoalMemoRecent(m, 4, 5u, 1100u, 0) != 0 || gc::GoalMemoRecent(m, 4, 6u, 1100u, 0) != 0 || gc::GoalMemoRecent(m, 4, 7u, 1100u, 0) != 0
        || gc::GoalMemoRecent(m, 4, 0u, 1100u, 0) != 0)
        Fail("G27 goal: something other than a storing goal or a held job is remembered");
    gc::GoalMemoNote(m, 4, 8u, gc::kNgJob, 87, 1000u);
    if (gc::GoalMemoRecent(m, 4, 8u, 1100u, &ty) == 0 || ty != 87) Fail("G27 goal: a held job (Clank's 87) is not remembered");
    /* a newer note of the same character refreshes it; a full table takes its oldest */
    gc::GoalMemoNote(m, 4, 8u, gc::kNgStore, 242, 3500u);
    if (gc::GoalMemoRecent(m, 4, 8u, 6000u, &ty) == 0 || ty != 242) Fail("G27 goal: a newer goal does not refresh the memory");
    gc::GoalMemoClear(m, 4);
    for (unsigned int k = 0; k < 4u; ++k) gc::GoalMemoNote(m, 4, 10u + k, gc::kNgStore, 242, 1000u + k);
    gc::GoalMemoNote(m, 4, 20u, gc::kNgStore, 242, 1010u);
    if (gc::GoalMemoRecent(m, 4, 10u, 1011u, 0) != 0 || gc::GoalMemoRecent(m, 4, 20u, 1011u, 0) == 0) Fail("G27 goal: a full memory does not replace its oldest");
    /* the words */
    if (std::string(gc::NoGestureWordG27(gc::kNgRecent)).find("moment ago") == std::string::npos
        || std::string(gc::NoGestureWordG27(gc::kNgPaused)).find("paused") == std::string::npos
        || std::string(gc::NoGestureWordG27(gc::kNgStore)) != gc::NoGestureWord(gc::kNgStore))
        Fail("G27 goal: the verdict words");
}

/* G27: the incident replayed - a minute of the engine retrying a whole-stack give into a capped, part-full cell. The old road asks
   about a thousand times; the new one a handful; no unit is made or lost on either; a cell with room still takes the give at once */
void t_g27_replay()
{
    int bad = 0, pauses = 0;
    const int oldAsks = G27ReplayAsks(0, 55, 60, 40, 3, 5, 5, &bad, 0);
    if (bad != 0) Fail("G27 replay: the old road made or lost a unit");
    if (oldAsks < 1000) Fail("G27 replay: the bench does not show the old loop (" + G27N(oldAsks) + " asks)");
    const int newAsks = G27ReplayAsks(1, 55, 60, 40, 3, 5, 5, &bad, &pauses);
    if (bad != 0) Fail("G27 replay: the new road made or lost a unit");
    /* 3 asks, a 30 s pause, 3 asks, a 60 s pause (past the minute) */
    if (newAsks != 6 || pauses != 2) Fail("G27 replay: a minute of refusals asks " + G27N(newAsks) + " times with " + G27N(pauses) + " pauses (want 6 and 2)");
    /* a cell with room takes the give the first time: the loop never gets in the way of a deposit that fits */
    const int fitAsks = G27ReplayAsks(1, 55, 2, 10, 0, 50, 5, &bad, &pauses);
    if (bad != 0 || fitAsks != 2 || pauses != 0) Fail("G27 replay: a deposit that fits is held back (" + G27N(fitAsks) + " asks, " + G27N(pauses) + " pauses)");
}

/* G27: the wiring - the writer names its reason on every refusal of ApplyItemRequest; the asker logs it, counts the loop, and asks the
   pause and the recent goal before it judges a give with no click; the reason rides the confirm's price field */
void t_g27_wiring()
{
    std::string it = T313ReadFile("../coop-plugin/items.cpp");
    std::string se = T313ReadFile("../coop-plugin/net/session.cpp");
    std::string ih = T313ReadFile("../coop-plugin/items.h");
    it.erase(std::remove(it.begin(), it.end(), '\r'), it.end());
    se.erase(std::remove(se.begin(), se.end(), '\r'), se.end());
    ih.erase(std::remove(ih.begin(), ih.end(), '\r'), ih.end());
    if (it.empty() || se.empty() || ih.empty()) { Fail("G27 wiring: items.cpp, items.h or net/session.cpp not readable"); return; }
    /* the writer: every answer of ApplyItemRequest goes through ItSendConfirmW, which sets the reason from the watch */
    const size_t ar = it.find("void ApplyItemRequest(const ItemRequestMsg& r, unsigned int fromPeer)\n{");
    const size_t arEnd = (ar == std::string::npos) ? std::string::npos : it.find("\n}\n", ar);
    if (ar == std::string::npos || arEnd == std::string::npos) { Fail("G27 wiring: ApplyItemRequest not found"); return; }
    const std::string body = it.substr(ar, arEnd - ar);
    if (body.find("ItSendConfirm(cf)") != std::string::npos) Fail("G27 wiring: an answer of ApplyItemRequest goes out without its reason");
    size_t n = 0;
    for (size_t at = body.find("ItSendConfirmW(cf, qw)"); at != std::string::npos; at = body.find("ItSendConfirmW(cf, qw)", at + 1)) ++n;
    if (n < 12) Fail("G27 wiring: ApplyItemRequest has " + G27N((long long)n) + " answers with their reason (want 12)");
    if (body.find("qw.Full(gfull.act);") == std::string::npos) Fail("G27 wiring: the box give's no-room road is not told to the watch");
    const size_t sw = it.find("bool ItSendConfirmW(ItemConfirmMsg& cf, const ItReqRecvWatch& qw)");
    if (sw == std::string::npos || sw > ar || it.find("if (cf.ok == 0 && cf.refuseWhy == 0) cf.refuseWhy = qw.WireWhy();", sw) == std::string::npos
        || it.find("REFUSED here: ", sw) > ar)
        Fail("G27 wiring: ItSendConfirmW does not set and log the reason");
    if (it.find("return givecount::WatchWhy(swkeycap::FirstRise(c0, d, kReqWhyN)") == std::string::npos) Fail("G27 wiring: the watch does not name the reason");
    /* the asker: the loop noted before the refusal branch, the reason in its lines */
    const size_t ac = it.find("void ApplyItemConfirm(const ItemConfirmMsg& cf, unsigned int fromPeer)");
    const size_t ln = (ac == std::string::npos) ? std::string::npos : it.find("givecount::LoopNoteRefused(g_g27Loop, kG27LoopRows", ac);
    const size_t ly = (ac == std::string::npos) ? std::string::npos : it.find("givecount::LoopNoteYes(g_g27Loop, kG27LoopRows", ac);
    const size_t rb = (ac == std::string::npos) ? std::string::npos : it.find("        if (p.takeOneConsume != 0) ++g_t1ConsumeRefused;", ac);
    if (ln == std::string::npos || ly == std::string::npos || rb == std::string::npos || ln > rb || ly > rb)
        Fail("G27 wiring: ApplyItemConfirm does not note the refusal loop (and its yes) before the refusal branch");
    if (it.find("+ \" REFUSED by the game asked: \" + g27Why + \" (sender key \"") == std::string::npos) Fail("G27 wiring: the asker's refusal line does not name the reason");
    /* the no-click judgement: G21's verdict, then the recent goal, then the pause, before the refusal */
    const size_t ct = it.find("void ItCrossTransfer(int dir, const ItEntry& src");
    const size_t ng = (ct == std::string::npos) ? std::string::npos : it.find("givecount::NoGestureGive(1, fromChar", ct);
    const size_t rv = (ct == std::string::npos) ? std::string::npos : it.find("givecount::RecentVerdict(ng0, pl.hasCur, pl.cur.type, g27Recent)", ct);
    const size_t pv = (ct == std::string::npos) ? std::string::npos : it.find("const int ng = givecount::PauseVerdict(ngMemo, g27Paused);", ct);
    const size_t hp = (ct == std::string::npos) ? std::string::npos : it.find("if (ng == givecount::kNgPaused)", ct);
    const size_t rf = (ct == std::string::npos) ? std::string::npos : it.find("if (ng == givecount::kNgRefuse)", ct);
    const size_t gm = (ct == std::string::npos) ? std::string::npos : it.find("givecount::GoalMemoNote(g_g27Goal, kG27GoalRows, mineUid, ng0, pl.cur.type, g27Now);", ct);
    if (ng == std::string::npos || rv == std::string::npos || pv == std::string::npos || hp == std::string::npos || rf == std::string::npos
        || gm == std::string::npos || !(ng < rv && rv < pv && pv < hp && hp < rf && gm < rf))
        Fail("G27 wiring: ItCrossTransfer does not ask the recent goal and the pause between G21's verdict and its refusal");
    if (it.find("giveCount[sentLive,escrowCount,ngAllowed,ngRefused,republished,loopPauses,loopHeld,recentGoal,whyGot]=") == std::string::npos)
        Fail("G27 wiring: the report does not carry the giveCount counters");
    /* the wire */
    if (se.find("PutU32(&b, (unsigned int)givecount::WirePrice(c.ok, wireTrade, c.price, c.refuseWhy));") == std::string::npos)
        Fail("G27 wiring: the confirm does not put the reason in its price field");
    if (se.find("c.refuseWhy = givecount::WireWhy(c.ok, c.trade, c.price);") == std::string::npos) Fail("G27 wiring: the confirm reader does not read the reason");
    if (ih.find("int refuseWhy;") == std::string::npos) Fail("G27 wiring: ItemConfirmMsg has no refuseWhy");
}

}   /* namespace suite */

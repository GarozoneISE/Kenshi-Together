/* src/coop-test/suite_part_g28.cpp - GUARD G28 (2026-12-08): THE DEAD BARMAN OF THE BASE REBELLE COMES BACK WHEN THE ZONE'S HOLDER IS
 * NOT THE GAME THAT RUNS HIS GROUP, AND THE KEEPER WALK SAYS WHY IT WAITS.
 *
 * The defect: the barman of the Base Rebelle (town 44424-rebirth.mod, area 21,31, group 'Ninjas Marchands_0', 4.6 m from the 20/21
 * border) died and never came back. The keeper walk (gzrespawn.h, towngen.cpp) ran only on the game that holds the town's zone, and
 * rebuilt only a group that game runs: the holder stopped at "not run here", the game that runs the group returned silently at
 * held != 1. Several exits said nothing, T2Line's gate key was "[TOWNS2] town " for every town (one town silenced the others), and a
 * note was dropped the first walk its group was not seen.
 * The rules (src/common/gzrespawn.h, G28 block): the runner's off-zone walk notes and, once due, GIVES the group to the holder by the
 * existing forced hand-over (KeeperSplitStep, KeeperGiveWanted, KeeperOtherHolds), at most once per delay; notes are kept 48 h
 * (KeeperNoteForget); every exit has a [KEEPERWATCH] step (KeeperWatchBefore / OfSplit / OfAct), one line per town and group every
 * 6 in-game hours or at once on a change (KeeperWatchDue, KeeperWatchLine); T2Line's key is the town and the group (LineKeyText).
 * These tests sweep the rules, replay the two games hour by hour (the old road never rebuilds, the new one within the delay plus two
 * looks), and check the wiring in towngen.cpp, handoff.cpp and incidentlog.h.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <string>
#include <cstdio>
#include "suite.h"
#include "../common/gzrespawn.h"
#include "../common/incidentlog.h"

namespace suite {
namespace {

namespace gr = gzrespawn;

std::string G28D(double v) { char b[48]; std::sprintf(b, "%.2f", v); return std::string(b); }

/* One game's note in the replay (GzKpNote's fields the rules read) */
struct G28Note { double since, lastAsk, seenAt, giveAt; G28Note() : since(-1.0), lastAsk(-1.0), seenAt(-1.0), giveAt(-1.0) {} };

/* THE TWO GAMES, HOUR BY HOUR. Slots 0 and 1. The barman dies at hour `death`; the group stays awake. Each game looks every
   kKeeperCheckHours (game 1 one hour after game 0). holderAt(h) / seenBy(g, h): who holds the zone, and whether game g sees the group at
   its look. The hand-over pass runs every hour on the runner: a give wanted whose target is the holder is sent; the holder refuses the
   first `refusals` sends (a refusal backs off until the next give), then takes the group (the runner changes). The holder rebuilds at a
   DUE look of a group it runs. Returns the hour of the rebuild (-1 none within `until`); *gives / *sends / *wrongTarget count. */
struct G28Replay
{
    int holder0, holderSwitchTo; double switchAt;   /* the holder before / after switchAt (-1 = never switches) */
    int runner;                                     /* the game that runs the group at the start */
    double death, until; int refusals;
    double unseenFrom, unseenTo; int unseenGame;    /* game unseenGame does not see the group at looks in [unseenFrom, unseenTo) */
    G28Replay() : holder0(0), holderSwitchTo(-1), switchAt(-1.0), runner(1), death(100.0), until(400.0), refusals(0), unseenFrom(-1.0), unseenTo(-1.0), unseenGame(-1) {}
};
double G28Run(const G28Replay& r, int* gives, int* sends, int* wrongTarget, double* firstGive)
{
    G28Note note[2];
    int run = r.runner, refusedLeft = r.refusals;
    double lastSentGive = -1.0;
    *gives = 0; *sends = 0; *wrongTarget = 0; *firstGive = -1.0;
    const double delay = gr::kKeeperDelayHours;
    for (double h = r.death; h <= r.until; h += 1.0)
    {
        const int holder = (r.switchAt >= 0.0 && h >= r.switchAt) ? r.holderSwitchTo : r.holder0;
        for (int g = 0; g < 2; ++g)
        {
            const int phase = (int)(h - r.death) % (int)gr::kKeeperCheckHours;
            if (phase != g) continue;   /* game g looks at h when (h - death) % 2 == g */
            const int seen = !(g == r.unseenGame && h >= r.unseenFrom && h < r.unseenTo);
            G28Note& n = note[g];
            if (!seen)
            {   /* the walk end: a note whose group was not seen this walk */
                if (n.since >= 0.0 && gr::KeeperNoteForget(n.seenAt, h) != 0) n = G28Note();
                continue;
            }
            if (n.since < 0.0) { n.since = h; n.seenAt = h; continue; }   /* firstSeen */
            n.seenAt = h;
            const int due = gr::KeeperDue(n.since, n.lastAsk, h, delay);
            if (due != gr::kKdDue) continue;
            if (g == holder)
            {
                const int split = gr::KeeperSplitStep(1, run == g ? 1 : 0, 0, n.giveAt, h, delay);
                if (split == gr::kKsHere) return h;   /* queued for its rebuild: the keeper comes back */
                continue;   /* awaitGive */
            }
            const int other = gr::KeeperOtherHolds(1, holder, g, 1);
            const int split = gr::KeeperSplitStep(0, run == g ? 1 : 0, other, n.giveAt, h, delay);
            if (split == gr::kKsGive) { n.giveAt = h; ++*gives; if (*firstGive < 0.0) *firstGive = h; }
        }
        /* the runner's hand-over pass (SquadPassOne): its own give, still wanted, to the zone's holder only */
        const int gv = run;
        if (gv != holder && gr::KeeperGiveWanted(note[gv].giveAt, h) != 0 && note[gv].giveAt != lastSentGive)
        {
            const int target = holder;   /* the receiver the hand-over picks: the holder first */
            if (target == gv) { ++*wrongTarget; continue; }
            ++*sends; lastSentGive = note[gv].giveAt;   /* one send per give: a refusal backs off until the next give */
            if (refusedLeft > 0) --refusedLeft;
            else run = target;   /* taken whole: the holder runs the group now */
        }
    }
    return -1.0;
}

}   /* namespace */

void t_g28_split()
{
    const double d = gr::kKeeperDelayHours;
    /* held here */
    if (gr::KeeperSplitStep(1, 1, 0, -1.0, 100.0, d) != gr::kKsHere) Fail("G28 split: held and run here is not rebuilt here");
    if (gr::KeeperSplitStep(1, 0, 0, -1.0, 100.0, d) != gr::kKsAwaitGive) Fail("G28 split: held here, run elsewhere does not wait for the runner's give");
    /* not held here */
    if (gr::KeeperSplitStep(0, 0, 1, -1.0, 100.0, d) != gr::kKsNotOurs) Fail("G28 split: neither held nor run here is not notOurs");
    if (gr::KeeperSplitStep(0, 1, -1, -1.0, 100.0, d) != gr::kKsNoMap) Fail("G28 split: no fresh map gives");
    if (gr::KeeperSplitStep(0, 1, -2, -1.0, 100.0, d) != gr::kKsHolderAway) Fail("G28 split: a holder not in the world receives");
    if (gr::KeeperSplitStep(0, 1, 0, -1.0, 100.0, d) != gr::kKsNoHolder) Fail("G28 split: nobody else holding gives");
    if (gr::KeeperSplitStep(0, 1, 1, -1.0, 100.0, d) != gr::kKsGive) Fail("G28 split: run here, another in-world game holds: not given");
    /* the give: wanted 2 h, then not again before the delay */
    if (gr::KeeperSplitStep(0, 1, 1, 100.0, 101.0, d) != gr::kKsGiving) Fail("G28 split: a give asked an hour ago is not still giving");
    if (gr::KeeperSplitStep(0, 1, 1, 100.0, 102.0, d) != gr::kKsGiveWait) Fail("G28 split: a give asked 2 h ago is still giving");
    if (gr::KeeperSplitStep(0, 1, 1, 100.0, 123.9, d) != gr::kKsGiveWait) Fail("G28 split: a give is asked again before the delay");
    if (gr::KeeperSplitStep(0, 1, 1, 100.0, 124.0, d) != gr::kKsGive) Fail("G28 split: a give is not asked again after the delay");
    if (gr::KeeperSplitStep(0, 1, 1, 130.0, 120.0, d) != gr::kKsGive) Fail("G28 split: a clock gone back does not ask again");
    if (gr::KeeperGiveWanted(100.0, 100.0) != 1 || gr::KeeperGiveWanted(100.0, 101.99) != 1) Fail("G28 give: not wanted inside its window");
    if (gr::KeeperGiveWanted(100.0, 102.0) != 0 || gr::KeeperGiveWanted(-1.0, 100.0) != 0 || gr::KeeperGiveWanted(100.0, 99.0) != 0) Fail("G28 give: wanted outside its window");
    /* the holder as the give sees it */
    if (gr::KeeperOtherHolds(0, 0, 1, 1) != -1) Fail("G28 holder: a stale map is not -1");
    if (gr::KeeperOtherHolds(1, -1, 1, 1) != 0 || gr::KeeperOtherHolds(1, 1, 1, 1) != 0) Fail("G28 holder: nobody, or this game, is not 0");
    if (gr::KeeperOtherHolds(1, 0, 1, 0) != -2 || gr::KeeperOtherHolds(1, 0, 1, -1) != -2) Fail("G28 holder: a holder not in the world is not -2");
    if (gr::KeeperOtherHolds(1, 0, 1, 1) != 1) Fail("G28 holder: another in-world holder is not 1");
    for (int s = 0; s < gr::kKsSplits; ++s) if (std::string(gr::KeeperSplitName(s)) == "?") Fail("G28 split: a step has no name");
}

void t_g28_watch()
{
    /* notes kept 48 h unseen */
    if (gr::KeeperNoteForget(100.0, 147.9) != 0) Fail("G28 note: dropped before 48 h unseen");
    if (gr::KeeperNoteForget(100.0, 148.0) != 1 || gr::KeeperNoteForget(-1.0, 100.0) != 1 || gr::KeeperNoteForget(100.0, 99.0) != 1) Fail("G28 note: kept past 48 h, never seen, or a clock gone back");
    /* the watch's cadence */
    if (gr::KeeperWatchDue(-1.0, 1, 100.0) != 1) Fail("G28 watch: the first line is not written");
    if (gr::KeeperWatchDue(100.0, 1, 105.9) != 0) Fail("G28 watch: the same step written again before 6 h");
    if (gr::KeeperWatchDue(100.0, 1, 106.0) != 1) Fail("G28 watch: the same step not written after 6 h");
    if (gr::KeeperWatchDue(100.0, 0, 100.5) != 1) Fail("G28 watch: a changed step not written at once");
    int lines = 0; double at = -1.0; int last = -1;
    for (double h = 0.0; h < 48.0; h += 2.0)
    {
        const int step = (h < 24.0) ? gr::kKwTooSoon : gr::kKwAwaitGive;
        if (gr::KeeperWatchDue(at, last == step ? 1 : 0, h) != 0) { ++lines; at = h; last = step; }
    }
    if (lines != 8) Fail("G28 watch: 48 h with one change are not 8 lines (" + I(lines) + ")");
    /* every exit has a step */
    gr::KeeperFacts dead; dead.trader = 1; dead.leaderEntries = 1; dead.awake = 1; dead.keeperLiving = 0;
    gr::KeeperFacts alive = dead; alive.keeperLiving = 1;
    if (gr::KeeperDeadSeen(dead) != 1 || gr::KeeperDeadSeen(alive) != 0) Fail("G28 watch: KeeperDeadSeen");
    if (gr::KeeperWatchBefore(gr::kKpKeeperLives, 0, 1, 1, gr::kKdDue) != gr::kKwKeeperAlive || gr::KeeperWatchBefore(gr::kKpKeeperLives, 0, 0, 1, gr::kKdDue) != gr::kKwNone)
        Fail("G28 watch: keeper alive with / without a note");
    if (gr::KeeperWatchBefore(gr::kKpNotWhole, 1, 0, 1, gr::kKdDue) != gr::kKwNotWhole || gr::KeeperWatchBefore(gr::kKpNotWhole, 0, 0, 1, gr::kKdDue) != gr::kKwNone) Fail("G28 watch: notWhole");
    if (gr::KeeperWatchBefore(gr::kKpSlaveGroup, 1, 0, 1, gr::kKdDue) != gr::kKwSlaveGroup) Fail("G28 watch: slaveGroup");
    if (gr::KeeperWatchBefore(gr::kKpNotTrader, 0, 0, 1, gr::kKdDue) != gr::kKwNone) Fail("G28 watch: a group not a trader's has a line");
    if (gr::KeeperWatchBefore(gr::kKpPicked, 1, 0, 0, gr::kKdFirst) != gr::kKwIdUnread) Fail("G28 watch: idUnread");
    if (gr::KeeperWatchBefore(gr::kKpUnread, 0, 1, 1, gr::kKdDue) != gr::kKwFactsUnread) Fail("G28 watch: factsUnread");
    if (gr::KeeperWatchBefore(gr::kKpAsleep, 0, 0, 1, gr::kKdDue) != gr::kKwNone) Fail("G28 watch: asleep never noted has a line");
    if (gr::KeeperWatchBefore(gr::kKpPicked, 1, 0, 1, gr::kKdFirst) != gr::kKwFirstSeen) Fail("G28 watch: firstSeen");
    if (gr::KeeperWatchBefore(gr::kKpPicked, 1, 1, 1, gr::kKdTooSoon) != gr::kKwTooSoon || gr::KeeperWatchBefore(gr::kKpPicked, 1, 1, 1, gr::kKdRetryWait) != gr::kKwRetryWait
        || gr::KeeperWatchBefore(gr::kKpPicked, 1, 1, 1, gr::kKdClockBack) != gr::kKwClockBack || gr::KeeperWatchBefore(gr::kKpPicked, 1, 1, 1, gr::kKdDue) != gr::kKwDue)
        Fail("G28 watch: the delay's steps");
    if (gr::KeeperWatchOfSplit(gr::kKsAwaitGive) != gr::kKwAwaitGive || gr::KeeperWatchOfSplit(gr::kKsGive) != gr::kKwGive || gr::KeeperWatchOfSplit(gr::kKsNotOurs) != gr::kKwNotOurs
        || gr::KeeperWatchOfSplit(gr::kKsNoHolder) != gr::kKwNoHolder || gr::KeeperWatchOfSplit(gr::kKsHere) != gr::kKwDue)
        Fail("G28 watch: the split's steps");
    if (gr::KeeperWatchOfAct(gr::kKaRefused, coopt2::kNotHeld, 1) != gr::kKwNotHeld) Fail("G28 watch: THE BORDER CASE (notHeld) is not named");
    if (gr::KeeperWatchOfAct(gr::kKaRebuild, coopt2::kQueue, 1) != gr::kKwQueued || gr::KeeperWatchOfAct(gr::kKaPlayerHome, coopt2::kSeen, 1) != gr::kKwPlayerHome
        || gr::KeeperWatchOfAct(gr::kKaMarkAsleep, coopt2::kAsleep, 0) != gr::kKwMarkFailed || gr::KeeperWatchOfAct(gr::kKaRefused, coopt2::kDead, 1) != gr::kKwRefused)
        Fail("G28 watch: the act's steps");
    for (int s = 0; s < gr::kKwSteps; ++s) if (std::string(gr::KeeperWatchName(s)) == "?") Fail("G28 watch: step " + I(s) + " has no name");
    /* the hours */
    if (gr::KeeperDueHour(100.0, -1.0, 24.0) != 124.0 || gr::KeeperDueHour(100.0, 130.0, 24.0) != 154.0 || gr::KeeperDueHour(-1.0, -1.0, 24.0) != -1.0) Fail("G28 watch: KeeperDueHour");
    if (gr::KeeperWatchNext(gr::kKwTooSoon, 110.0, 100.0, -1.0, -1.0, 24.0) != 124.0) Fail("G28 watch: next of tooSoon is not the due hour");
    if (gr::KeeperWatchNext(gr::kKwGiveWait, 130.0, 100.0, -1.0, 124.0, 24.0) != 148.0) Fail("G28 watch: next of giveWait is not the next give");
    if (gr::KeeperWatchNext(gr::kKwAwaitGive, 130.0, 100.0, -1.0, -1.0, 24.0) != 130.0 + gr::kKeeperCheckHours) Fail("G28 watch: next of a waiting step is not the next look");
}

void t_g28_line()
{
    gr::KeeperWatchIn w;
    w.town = "Base Rebelle"; w.sid = "44424-rebirth.mod"; w.group = "Ninjas Marchands_0"; w.list = "resident"; w.ax = 21; w.ay = 31; w.held = 0; w.holderSlot = 0; w.runner = 1;
    w.kf.trader = 1; w.kf.leaderEntries = 1; w.kf.awake = 1; w.kf.keeperLiving = 0; w.noted = 100.0; w.due = 124.0; w.now = 124.0; w.home = -1; w.step = gr::kKwGive; w.next = 126.0;
    const std::string want = "[KEEPERWATCH] town='Base Rebelle' sid=44424-rebirth.mod area=21,31 held=0 holderSlot=0 group=Ninjas Marchands_0 list=resident runner=slot 1"
                             " trader=1 leaders=1 awake=1 keeperLiving=0 noted=hour 100.00 (24.00 h ago) due=hour 124.00 home=? step=give next=hour 126.00";
    const std::string got = gr::KeeperWatchLine(w);
    if (got != want) Fail("G28 line: the [KEEPERWATCH] line is not the agreed format:\n  got  " + got + "\n  want " + want);
    gr::KeeperWatchIn u; u.town = "X"; u.sid = "s"; u.group = "g"; u.list = "offList"; u.step = gr::kKwZoneNotLive; u.held = -2;
    const std::string g2 = gr::KeeperWatchLine(u);
    if (g2.find(" runner=slot ? ") == std::string::npos || g2.find(" noted=none due=none ") == std::string::npos || g2.find(" step=zoneNotLive next=hour ?") == std::string::npos)
        Fail("G28 line: unknown fields are not said as unknown: " + g2);
    /* the incident log keeps it */
    if (!swincident::IsIncidentLine(false, got.c_str(), got.size())) Fail("G28 line: a [KEEPERWATCH] line is not an incident line");
    const std::string notIt = "[TOWNS2] town 'Base Rebelle' keeper walk (gz-respawn): not walked";
    if (swincident::IsIncidentLine(false, notIt.c_str(), notIt.size())) Fail("G28 line: an ordinary [TOWNS2] line became an incident line");
    /* T2Line's gate key: one key per town and group, the same key for the same group's lines */
    const std::string a1 = "[TOWNS2] town 'Base Rebelle' resident 3 id=Ninjas Marchands_0 living=2/4 -> keeper rule (gz-respawn): waiting";
    const std::string a2 = "[TOWNS2] town 'Base Rebelle' resident 3 id=Ninjas Marchands_0 living=2/4 -> keeper rule (gz-respawn): queued";
    const std::string b1 = "[TOWNS2] town 'Le Hub' resident 1 id=Ninjas Marchands_1 living=3/4 -> keeper rule (gz-respawn): waiting";
    const std::string c1 = "[TOWNS2] town 'Base Rebelle' resident 4 id=Gardes_2 living=1/4 -> keeper rule (gz-respawn): waiting";
    const std::string t1 = "[TOWNS2] town 'Base Rebelle' keeper walk (gz-respawn): not walked (versionWait)";
    const std::string t2 = "[TOWNS2] town 'Le Hub' keeper walk (gz-respawn): not walked (versionWait)";
    if (gr::LineKeyText(a1) != gr::LineKeyText(a2)) Fail("G28 key: two lines of one group have two keys");
    if (gr::LineKeyText(a1) == gr::LineKeyText(b1)) Fail("G28 key: two towns share a key (one town silences the other): " + gr::LineKeyText(a1));
    if (gr::LineKeyText(a1) == gr::LineKeyText(c1)) Fail("G28 key: two groups of one town share a key");
    if (gr::LineKeyText(t1) == gr::LineKeyText(t2)) Fail("G28 key: two towns' walk lines share a key");
    if (gr::LineKeyText(t1) == gr::LineKeyText(a1)) Fail("G28 key: a town line and a group line share a key");
    if (gr::LineKeyText("") != "" || gr::LineKeyText("plain 12") != "plain ") Fail("G28 key: a line with no tag or quote");
}

void t_g28_replay()
{
    int gives = 0, sends = 0, wrong = 0; double firstGive = -1.0;
    const double d = gr::kKeeperDelayHours, look = gr::kKeeperCheckHours;
    /* THE BASE REBELLE: game 0 holds the zone, game 1 runs the group; the barman dies at hour 100 */
    G28Replay base;
    const double r1 = G28Run(base, &gives, &sends, &wrong, &firstGive);
    if (r1 < 0.0) Fail("G28 replay: the barman of the Base Rebelle is never rebuilt (zone held by game 0, group run by game 1)");
    else if (r1 > base.death + d + 2.0 * look + 1.0) Fail("G28 replay: rebuilt only at hour " + G28D(r1) + " (died at " + G28D(base.death) + ", delay " + G28D(d) + ")");
    if (gives != 1 || sends != 1) Fail("G28 replay: the group was not given exactly once (gives " + I(gives) + ", sends " + I(sends) + ")");
    if (wrong != 0) Fail("G28 replay: a give went to a game that is not the holder");
    if (firstGive >= 0.0 && firstGive < base.death + d) Fail("G28 replay: given before its delay (hour " + G28D(firstGive) + ")");
    /* the holder refuses twice: one give per delay, never a loop */
    G28Replay ref = base; ref.refusals = 2;
    const double r2 = G28Run(ref, &gives, &sends, &wrong, &firstGive);
    if (r2 < 0.0) Fail("G28 replay: after two refusals the group is never given again");
    if (sends != 3) Fail("G28 replay: two refusals then a take are not three sends (" + I(sends) + ")");
    if (r2 >= 0.0 && r2 < base.death + 3.0 * d) Fail("G28 replay: a refused give was asked again before the delay (rebuilt at hour " + G28D(r2) + ")");
    G28Replay never = base; never.refusals = 1000; never.until = base.death + 10.0 * d;
    G28Run(never, &gives, &sends, &wrong, &firstGive);
    if (gives > 10 || sends > 10) Fail("G28 replay: an always-refusing holder gets more than one give per day (" + I(gives) + " gives, " + I(sends) + " sends in 10 days)");
    /* held and run by one game: rebuilt at its own due, nothing given */
    G28Replay same = base; same.runner = 0;
    const double r3 = G28Run(same, &gives, &sends, &wrong, &firstGive);
    if (r3 < 0.0 || r3 > base.death + d + look || gives != 0 || sends != 0) Fail("G28 replay: held and run by one game is not rebuilt at its due without a give");
    /* the hold changes hands at hour 110 (game 1, the runner, holds now): its own note of hour 101 stands, no restart */
    G28Replay sw = base; sw.holderSwitchTo = 1; sw.switchAt = 110.0;
    const double r4 = G28Run(sw, &gives, &sends, &wrong, &firstGive);
    if (r4 < 0.0 || r4 > base.death + d + look + 1.0) Fail("G28 replay: a hold that changed hands restarted the delay (rebuilt at hour " + G28D(r4) + ")");
    /* the runner does not see the group for 12 h (its zone was not live): its note is kept, the give is not pushed back 24 h */
    G28Replay uns = base; uns.unseenGame = 1; uns.unseenFrom = 104.0; uns.unseenTo = 116.0;
    const double r5 = G28Run(uns, &gives, &sends, &wrong, &firstGive);
    if (r5 < 0.0 || firstGive > base.death + d + look + 1.0) Fail("G28 replay: a note dropped while its group was not seen pushed the give back (first give at hour " + G28D(firstGive) + ")");
}

void t_g28_wiring()
{
    const std::string tg = T313ReadFile("../coop-plugin/towngen.cpp");
    const std::string ho = T313ReadFile("../coop-plugin/handoff.cpp");
    const std::string il = T313ReadFile("../common/incidentlog.h");
    if (tg.empty() || ho.empty() || il.empty()) { Fail("G28 wiring: a source is not readable"); return; }
    /* the off-zone walk runs before the return at held != 1 */
    const size_t hb = tg.find("    if (held != 1)\r\n");
    const size_t hb2 = hb != std::string::npos ? hb : tg.find("    if (held != 1)\n");
    const size_t aw = tg.find("        GzKeeperAway(town, tn, tp, key, tid, tsec.x, tsec.y, held, flagsOk);");
    const size_t ck = tg.find("    ++g_t2Checks;");
    if (hb2 == std::string::npos || aw == std::string::npos || ck == std::string::npos || !(hb2 < aw && aw < ck)) Fail("G28 wiring: the off-zone keeper walk is not called inside Towns2Check's held != 1 branch");
    if (tg.find("    g_gzKpAway = 1;\r\n    GzKeeperWalk(town, tn, tp, tid, sx, sy, now, A);") == std::string::npos && tg.find("    g_gzKpAway = 1;\n    GzKeeperWalk(town, tn, tp, tid, sx, sy, now, A);") == std::string::npos)
        Fail("G28 wiring: the off-zone walk does not run GzKeeperWalk with g_gzKpAway = 1 on its own record");
    /* in GzKeeperOne: the off-zone branch before the holder's not-run-here test, which now names its exit */
    const size_t ko = tg.find("static void GzKeeperOne(");
    const size_t ad = tg.find("    if (g_gzKpAway != 0) { GzKeeperAwayDue(tn, tid, sx, sy, wid, list, idx, G, kf, n, now, delay, lead); return; }");
    const size_t rh = ko == std::string::npos ? ko : tg.find("\n    if (T2RunsHere(G.platoon, &ru, &ot) == 0)", ko);   /* the keeper walk's own (the 5-day walk has one too, deeper) */
    if (ko == std::string::npos || ad == std::string::npos || rh == std::string::npos || !(ko < ad && ad < rh)) Fail("G28 wiring: the off-zone branch does not come before the not-run-here test in GzKeeperOne");
    const size_t ws = tg.find("GzKeeperWalk(void* town");
    if (ko != std::string::npos && ws != std::string::npos && ko < ws)
    {
        const std::string body = tg.substr(ko, ws - ko);
        size_t n = 0; for (size_t p = body.find("GzKwSay("); p != std::string::npos; p = body.find("GzKwSay(", p + 1)) ++n;
        if (n < 14) Fail("G28 wiring: GzKeeperOne names fewer exits than it has (" + I((int)n) + " GzKwSay)");
        if (body.find("gzrespawn::KeeperSplitStep(1, 0, g_gzKwOther, n.giveAt, now, delay)") == std::string::npos) Fail("G28 wiring: the holder's not-run-here exit is not named awaitGive");
    }
    const size_t gd = tg.find("static void GzKeeperAwayDue(");
    const size_t gd2 = gd == std::string::npos ? gd : tg.find("\n}", gd);
    if (gd == std::string::npos || gd2 == std::string::npos) Fail("G28 wiring: GzKeeperAwayDue not found");
    else
    {
        const std::string b = tg.substr(gd, gd2 - gd);
        if (b.find("gzrespawn::KeeperSplitStep(0, runs, g_gzKwOther, n.giveAt, now, delay)") == std::string::npos || b.find("g_gzKpGive[G.platoon] = g;") == std::string::npos)
            Fail("G28 wiring: the off-zone due group does not ask the give through KeeperSplitStep");
        if (b.find("g_t2Queue") != std::string::npos || b.find("q.keeper") != std::string::npos || b.find("net::") != std::string::npos || b.find("Send") != std::string::npos)
            Fail("G28 wiring: the off-zone walk queues a rebuild or sends a message of its own (no new message: the existing hand-over gives)");
    }
    if (tg.find("gzrespawn::KeeperGiveWanted(it->second.at, now) == 0 || T2Wid(platoon) != it->second.wid") == std::string::npos) Fail("G28 wiring: the give is not checked for its window and its group id");
    if (tg.find("namespace coop { int TownGenKeeperGiveSlot(void* platoon) { return GzKeeperGiveSlotOf(platoon); } }") == std::string::npos) Fail("G28 wiring: the give is not exported to handoff.cpp");
    /* the watch: the town-level exits, the records wait, the note kept 48 h, the gate key, the incident rule */
    if (tg.find("GzKwTown(tn, key, tid, sx, sy, held, now, gzrespawn::kKwZoneNotLive)") == std::string::npos || tg.find("GzKwTown(tn, key, tid, tsec.x, tsec.y, 1, now, gzrespawn::kKwRecordsWait)") == std::string::npos
        || tg.find("why == \"flagsUnread\" ? gzrespawn::kKwFlagsUnread : (why == \"versionWait\" ? gzrespawn::kKwVersionWait : gzrespawn::kKwTownNotAlive)") == std::string::npos)
        Fail("G28 wiring: a town-level exit of the keeper walk is silent");
    if (tg.find("it->second.walk != serial && gzrespawn::KeeperNoteForget(it->second.seenAt, now) != 0") == std::string::npos) Fail("G28 wiring: a note is dropped the first walk its group is not seen");
    if (tg.find("DebugLog(gzrespawn::KeeperWatchLine(in));") == std::string::npos || tg.find("if (gzrespawn::KeeperWatchDue(w.at, w.step == step ? 1 : 0, now) == 0) return;") == std::string::npos)
        Fail("G28 wiring: the [KEEPERWATCH] line is not written through its cadence");
    if (tg.find("const std::string gk = gzrespawn::LineKeyText(s);") == std::string::npos || tg.find("\"[TOWN] t2 line\", LogKeyOf(gk), LogKeyText(gk))") == std::string::npos
        || tg.find("\"[TOWN] t2 line\", LogKindKey(s), 0)") != std::string::npos)
        Fail("G28 wiring: T2Line's gate key is still shared by every town");
    if (il.find("{ \"[KEEPERWATCH]\", \"\" }") == std::string::npos) Fail("G28 wiring: the incident log has no [KEEPERWATCH] rule");
    /* handoff.cpp SquadPassOne: the give passes the sticky keep, goes only to the holder, through the existing forced road */
    const size_t sp = ho.find("static void SquadPassOne(");
    const size_t kg = ho.find("    const int gzGive = isSquad ? TownGenKeeperGiveSlot(sv.platoon) : -1;");
    const size_t kk = ho.find("    else if (keepHere == 1) { g_keepNoted.erase(key); g_niwNoted.erase(key); return; }");
    const size_t rf = ho.find("const int nr = ReceiversFor(os, ox, oz, std::vector<int>(), &rcv, &holderSeen, &notInWorld, &notKeep);");
    const size_t tc = ho.find("    if (gzGive >= 0 && (nr <= 0 || rcv[0] != gzGive)) return;");
    const size_t sx = ho.find("if (!net::SendXfer(key, p.reason, &p.members[0], (int)p.members.size(), p.targetSlot, p.lentWhole | p.worldWhole)) return;");
    const size_t ft = ho.find("{ ForcedTry f; f.target = target; f.x = os.x; f.y = os.y; f.refused = 0; g_forcedTry[key] = f; }");
    if (sp == std::string::npos || kg == std::string::npos || kk == std::string::npos || rf == std::string::npos || tc == std::string::npos || sx == std::string::npos || ft == std::string::npos
        || !(sp < kg && kg < kk && kk < rf && rf < tc && tc < sx && sx < ft))
        Fail("G28 wiring: SquadPassOne does not read the give before its sticky keep, check the holder after the receivers, then send by the forced road with its back-off");
}

}   /* namespace suite */

/* src/coop-test/suite_part_worktrace.cpp - THE OFFLINE SUITE: the work and follow tracer (2026-12-08, LOG ONLY).
 *
 * The rules: src/common/worktrace.h (which goal changes are written, the spacing, a drop given back, the zone of a key, the mod's
 * recent events). The wiring: spawn.cpp WorkTraceTick / WorkTraceToken, coop.cpp's pump, and the event notes in gamecalls.cpp,
 * ai_spike.cpp and handoff.cpp.
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for.
 */
#include <string>
#include "suite.h"
#include "../common/worktrace.h"

namespace suite {

/* which goal changes are written: work goals (old or new), 10 minutes after the last work goal, and a goal on another player's copy */
void t_worktrace_filter()
{
    using namespace worktrace;
    if (IsWorkTask(87) != 1 || IsWorkTask(242) != 1 || IsWorkTask(26) != 1 || IsWorkTask(125) != 1) Fail("worktrace filter: a work goal is not a work goal");
    if (IsWorkTask(0) != 0 || IsWorkTask(-87) != 0 || IsWorkTask(32) != 0) Fail("worktrace filter: a goal that is not work is taken as work");
    const unsigned int t = 4000000000u;   /* close to the tick count's wrap */
    if (Traced(0, 87, 0, 0, t, 0, 0) != 1) Fail("worktrace filter: a new work goal is not written");
    if (Traced(87, 0, 1, t, t, 0, 0) != 1) Fail("worktrace filter: leaving a work goal is not written");
    if (Traced(32, 5, 1, t, t + 599000u, 0, 0) != 1) Fail("worktrace filter: a goal change 599 s after work is not written");
    if (Traced(32, 5, 1, t, t + 600000u, 0, 0) != 0) Fail("worktrace filter: a goal change 10 minutes after work is still written");
    if (Traced(32, 5, 1, t, t + 400000000u, 0, 0) != 0) Fail("worktrace filter: the wrap of the tick count keeps an old worker traced");   /* past the wrap: 400 000 s later */
    if (Traced(32, 5, 0, 0, t, 0, 0) != 0) Fail("worktrace filter: a character that never worked is written");
    if (Traced(0, 9, 0, 0, t, 0, 1) != 1 || Traced(9, 0, 0, 0, t, 1, 0) != 1) Fail("worktrace filter: a goal on another player's copy (new or lost) is not written");
}

/* spacing: 12 lines per character per minute, the rest counted and said once on the next written line; a new window starts afresh */
void t_worktrace_gate()
{
    using namespace worktrace;
    Gate g; GateClear(&g);
    const unsigned int t0 = 4294960000u;   /* the window crosses the tick count's wrap */
    int written = 0;
    for (int i = 0; i < 30; ++i) written += GateTake(&g, t0 + (unsigned int)i * 1000u, kLinesPerMin);
    if (written != kLinesPerMin) Fail("worktrace gate: one minute let through " + std::string(written == 0 ? "nothing" : "a wrong number of lines"));
    if (g.skipped != 30 - kLinesPerMin || g.skippedAll != 30 - kLinesPerMin) Fail("worktrace gate: the skipped lines are not counted");
    if (GateTake(&g, t0 + 60000u, kLinesPerMin) != 1) Fail("worktrace gate: the next minute's first line is not written");
    if (GateSkippedTake(&g) != 30 - kLinesPerMin || g.skipped != 0) Fail("worktrace gate: the written line does not take the skipped count");
    if (g.skippedAll != 30 - kLinesPerMin) Fail("worktrace gate: the total skipped is lost");
    /* a several-hour game: one change a second for 4 hours is at most 12 a minute */
    Gate h; GateClear(&h);
    long long w = 0;
    for (unsigned int s = 0; s < 4u * 3600u; ++s) w += GateTake(&h, s * 1000u + 1u, kLinesPerMin);
    if (w > 4LL * 60LL * kLinesPerMin || w < 4LL * 60LL * kLinesPerMin - kLinesPerMin) Fail("worktrace gate: four hours do not give 12 lines a minute");
    if (h.skippedAll + w != 4LL * 3600LL) Fail("worktrace gate: a line is neither written nor counted");
}

/* the carried units: a drop, a pick-up, and a give back (a rise within 6 s of a drop, by no more than the dropped units) */
void t_worktrace_carry()
{
    using namespace worktrace;
    if (CarryStep(30, 30, 0, 0) != kCarrySame) Fail("worktrace carry: no change is a change");
    if (CarryStep(30, 0, 0, 0) != kCarryDown) Fail("worktrace carry: a drop is not a drop");
    if (CarryStep(0, 30, 2000u, 30) != kCarryBack) Fail("worktrace carry: 30 units back 2 s after a drop of 30 is not a give back");
    if (CarryStep(0, 30, 7000u, 30) != kCarryUp) Fail("worktrace carry: a pick-up 7 s after a drop is called a give back");
    if (CarryStep(0, 31, 2000u, 30) != kCarryUp) Fail("worktrace carry: more than the dropped units is called a give back");
    if (CarryStep(0, 5, 2000u, 0) != kCarryUp) Fail("worktrace carry: a rise with no drop before is called a give back");
    if (CarryStep(-1, 5, 0, 0) != kCarryUnread || CarryStep(5, -1, 0, 0) != kCarryUnread) Fail("worktrace carry: an unread count is a change");
}

/* the zone of a position key: '<record>@<x>,<y>@<pos>' */
void t_worktrace_keysector()
{
    using namespace worktrace;
    int x = 0, y = 0;
    if (KeySector("42249-gamedata.base@20,31@1234,56,789", &x, &y) != 1 || x != 20 || y != 31) Fail("worktrace key: the report's key does not read 20,31");
    if (KeySector("42249-gamedata.base@-3,-12@0", &x, &y) != 1 || x != -3 || y != -12) Fail("worktrace key: a negative zone does not read");
    if (KeySector("rec@7,8", &x, &y) != 1 || x != 7 || y != 8) Fail("worktrace key: a key ending at the zone does not read");
    if (KeySector("no zone here", &x, &y) != 0 || KeySector("rec@20;31@", &x, &y) != 0 || KeySector("rec@,31@", &x, &y) != 0
        || KeySector("rec@20,31x", &x, &y) != 0 || KeySector(0, &x, &y) != 0) Fail("worktrace key: a malformed key reads");
}

/* the mod's recent events: those of the last 0.4 s, for this character (pointer, order system or uid) or for anyone, newest first */
void t_worktrace_recent()
{
    using namespace worktrace;
    static Ring r;   /* zero-initialised: empty */
    int a = 0, b = 0, ts = 0;
    const unsigned int t = 4294967000u;   /* across the wrap */
    Event out[8];
    if (Recent(r, t, &a, &ts, 5, out, 8) != 0) Fail("worktrace recent: an empty ring has events");
    RingPut(&r, t - 1000u, kEvSelection, 0, 0, 7);   /* too old */
    RingPut(&r, t - 300u, kEvSelection, 0, 0, 7);    /* anyone */
    RingPut(&r, t - 200u, kEvGateOn, &b, 0, 0);      /* another character */
    RingPut(&r, t - 100u, kEvDropOrders, &ts, 0, 0); /* this character's order system */
    RingPut(&r, t + 100u, kEvLead, 0, 0, 9);         /* wraps past 0: 100 ms after now - not before the change */
    RingPut(&r, t - 50u, kEvLead, 0, 5, 9);          /* this uid */
    const int n = Recent(r, t, &a, &ts, 5, out, 8);
    if (n != 3) { Fail("worktrace recent: the wrong events are kept for the character"); return; }
    if (out[0].kind != kEvLead || out[1].kind != kEvDropOrders || out[2].kind != kEvSelection || out[2].arg != 7) Fail("worktrace recent: not newest first, or an arg lost");
    for (int i = 0; i < kRingSize + 5; ++i) RingPut(&r, t - 900u, kEvGateOff, &a, 0, 0);   /* the ring wraps: only old events remain */
    if (Recent(r, t, &a, &ts, 5, out, 8) != 0) Fail("worktrace recent: an overwritten event is still found");
    if (Recent(r, t - 850u, &a, &ts, 5, out, 2) != 2) Fail("worktrace recent: the cap is not kept");
}

/* wiring: the tracer runs on the pump, reads only, writes its lines through the gates, and the mod's events are noted */
void t_worktrace_wiring()
{
    const std::string sp = T313ReadFile("../coop-plugin/spawn.cpp");
    const std::string co = T313ReadFile("../coop-plugin/coop.cpp");
    const std::string gc = T313ReadFile("../coop-plugin/gamecalls.cpp");
    const std::string ai = T313ReadFile("../coop-plugin/ai_spike.cpp");
    const std::string ho = T313ReadFile("../coop-plugin/handoff.cpp");
    if (sp.empty() || co.empty() || gc.empty() || ai.empty() || ho.empty()) { Fail("worktrace wiring: a source could not be read"); return; }
    if (co.find("coop::WorkTraceTick();") == std::string::npos) Fail("worktrace wiring: the tracer is not on the pump");
    const size_t tk = sp.find("void WorkTraceTick()");
    const size_t tkEnd = tk == std::string::npos ? tk : sp.find("std::string WorkTraceToken()", tk);
    if (tk == std::string::npos || tkEnd == std::string::npos) { Fail("worktrace wiring: WorkTraceTick / WorkTraceToken missing"); return; }
    const std::string body = sp.substr(tk, tkEnd - tk);
    if (body.find("net::IsUidMine(uid)") == std::string::npos || body.find("IsPlayerFactionPod(c) != 1") == std::string::npos)
        Fail("worktrace wiring: the tracer does not keep to this game's own player-faction characters");
    if (body.find("worktrace::Traced(") == std::string::npos || body.find("worktrace::CarryStep(") == std::string::npos)
        Fail("worktrace wiring: the tracer does not ask the filter or the carry rule");
    if (body.find("DebugLog(") != std::string::npos) Fail("worktrace wiring: a line is written around the gates");
    const size_t say = sp.find("void WtSay(WtChar& st");
    if (say == std::string::npos || sp.find("worktrace::GateTake(&st.gate, now, worktrace::kLinesPerMin)", say) == std::string::npos
        || sp.find("worktrace::GateTake(&g_wtGlobal, now, worktrace::kGlobalPerMin)", say) == std::string::npos)
        Fail("worktrace wiring: the lines do not go through both gates");
    /* reads only: no engine write, no order given, nothing dropped, in the tracer's own block */
    const size_t blk = sp.find("/* ===================== WORKTRACE (2026-12-08, LOG ONLY)");
    const size_t blkEnd = blk == std::string::npos ? blk : sp.find("/* the [M1] REPORT token */", blk);
    if (blk == std::string::npos || blkEnd == std::string::npos) { Fail("worktrace wiring: the tracer's block is not found"); return; }
    const std::string all = sp.substr(blk, blkEnd - blk);
    const char* banned[] = { "issueOrder", "dropAllOrders()", "dropGoals()", "resetOrders()", "dropStandingJobs()", "giveOrder", "setSquadLeader", "SuppressCharacter", "addItem", "removeItem" };
    for (int i = 0; i < (int)(sizeof(banned) / sizeof(banned[0])); ++i)
        if (all.find(banned[i]) != std::string::npos) Fail(std::string("worktrace wiring: the tracer calls ") + banned[i]);
    if (sp.find("<< WorkTraceToken()") == std::string::npos) Fail("worktrace wiring: the REPORT token is missing");
    if (gc.find("coop::WorkTraceEvent(worktrace::kEvDropOrders, this, 0, 0);") == std::string::npos
        || gc.find("coop::WorkTraceEvent(worktrace::kEvDropGoals, this, 0, 0);") == std::string::npos
        || gc.find("coop::WorkTraceEvent(worktrace::kEvResetOrders, this, 0, 0);") == std::string::npos
        || gc.find("coop::WorkTraceEvent(worktrace::kEvDropJobs, this, 0, 0);") == std::string::npos)
        Fail("worktrace wiring: the mod's own order drops are not noted");
    if (ai.find("WorkTraceEvent(worktrace::kEvGateOn, c, 0, 0);") == std::string::npos || ai.find("WorkTraceEvent(worktrace::kEvGateOff, c, 0, 0);") == std::string::npos)
        Fail("worktrace wiring: the decision gate is not noted");
    if (ho.find("WorkTraceEvent(worktrace::kEvLead, 0, 0, acting);") == std::string::npos) Fail("worktrace wiring: the squad leader event is not noted");
}

}   /* namespace suite */

/* src/coop-test/suite_part_walkstop.cpp - GUARD G26 (2026-12-08): A PLAYER'S COPY NO LONGER STOPS ON ITS OWNER'S NEWEST POINT
 * WHILE THE OWNER WALKS.
 *
 * The defect (seen in play, the host watching his friend's walking character): "a few steps, a split second's stop, a few
 * steps", mostly at 1x. The never-past halt (replicate.cpp FollowDriveStep) stopped a player's copy the frame it came level
 * with N, the owner's newest reported point, and started it again only once N lay kRestartAhead (6 u) ahead. The copy replays
 * the owner D behind; at 1x the delay is clamped at kDelayMaxSec (0.3 s) while an owner game under 80 fps reports less often
 * than every 0.15 s, so N's age (up to one report interval plus the delivery jitter) reaches D and the copy catches N - every
 * report at 40 fps, on any late report at 60 fps. The rule (src/common/followplay.h, NeverPastLimit): on a player's copy whose
 * owner moves and stated no stop, the limit is N carried on along h at the owner's speed for N's age, at most
 * LimitLeadCapSec; the stated stop point and an owner that stands keep the old limits.
 * These tests sweep:
 *   - the limit: the stop point, N without a lead, the lead and its caps (time, distance), values that are not numbers;
 *   - a replay of the walk (the plugin's steps: Push, the clock offset, TargetAt, the pace and catch-up shape, the halt and
 *     restart rules): an owner walking at 1x, its game at 40 and 60 fps, jittered deliveries - the old limit halts the copy,
 *     the new one never does (the red); an owner that stops and says so - the copy stands at the stop point, never past it;
 *     an owner that falls silent - never past N; a copy driven too fast - held, never ahead of the owner's real position;
 *   - the measure (WalkStopWatch): a stop is counted with its cause and length, noise and an owner that stops are not, one
 *     line at most every 30 s;
 *   - the wiring in replicate.cpp: the limit, the measure, its [WALKSTOP] line and the report counters.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <limits>
#include <string>
#include <cstdio>
#include "suite.h"
#include "../common/followplay.h"

namespace suite {
namespace {

/* One replayed walk along +x. */
struct WsSim
{
    double ivl;        /* the owner's report interval (s): 12 frames of its game */
    double latBase;    /* the fastest delivery (s) */
    double jit;        /* the delivery's spread above it (s) */
    float  v;          /* the owner's speed (u/s) */
    float  copyMul;    /* the copy's own gait against the owner's (the engine walks it a little faster or slower) */
    bool   steer;      /* the pace and the catch-up hold the copy near the replay target */
    bool   lead;       /* the G26 limit (false: the old limit, N) */
    double stopAt;     /* the owner stops at this time (< 0: never) */
    bool   sendStop;   /* ... and says so */
    double dur;
};
struct WsOut
{
    int halts; double maxHaltSec; float maxAhead; float maxPastStop; float endX; float stopX;
    long long wsStops, wsNeverPast;
};

/* The sim's deterministic spread: frac(k x the golden ratio), in [0, 1). */
double WsFrac(int k) { const double x = (double)k * 0.6180339887498949; return x - (double)(long long)x; }

WsOut WsRun(const WsSim& s)
{
    using namespace followplay;
    WsOut o; o.halts = 0; o.maxHaltSec = 0.0; o.maxAhead = -1.0e9f; o.maxPastStop = -1.0e9f; o.endX = 0.0f; o.wsStops = 0; o.wsNeverPast = 0;
    const double dt = 1.0 / 60.0;
    const double D = PlaybackDelay(s.ivl);
    const float S = s.stopAt >= 0.0 ? s.v * (float)s.stopAt : 0.0f;
    o.stopX = S;
    Track trk; TrackClear(&trk);
    ClockOff clk; ClockReset(&clk);
    double off = 0.0;
    int nextK = 0;
    float c = 0.0f, spdPrev = 0.0f;
    bool started = false, halted = false, stopHeld = false;
    double haltAt = 0.0, restartAt = -1.0, lastLeave = -100.0;
    WalkStopWatch ws; WalkStopReset(&ws);
    for (double now = 0.0; now < s.dur; now += dt)
    {
        /* the reports that have arrived, in order (the spread stays under one interval) */
        for (;;)
        {
            const double tk = nextK * s.ivl;
            const double arr = tk + s.latBase + s.jit * WsFrac(nextK);
            if (arr > now) break;
            const double tPrev = nextK > 0 ? tk - s.ivl : 0.0;
            const double eK = (s.stopAt >= 0.0 && tk > s.stopAt) ? s.stopAt : tk;
            const double eP = (s.stopAt >= 0.0 && tPrev > s.stopAt) ? s.stopAt : tPrev;
            Sample sm; sm.x = s.v * (float)eK; sm.y = 0.0f; sm.z = 0.0f;
            sm.vx = nextK > 0 ? (float)((s.v * eK - s.v * eP) / s.ivl) : 0.0f; sm.vz = 0.0f; sm.t = tk;
            sm.still = !(sm.vx > 0.01f);
            Push(&trk, sm);
            off = ClockOffsetUpdate(&clk, arr, tk);
            ++nextK;
        }
        if (s.sendStop && s.stopAt >= 0.0 && now >= s.stopAt + 2.0 * dt + s.latBase + s.jit) stopHeld = true;
        const float ownerX = s.v * (float)((s.stopAt >= 0.0 && now > s.stopAt) ? s.stopAt : now);
        if (trk.n <= 0) continue;
        const Sample& nw = TrackNewest(trk);
        const bool ownerMoving = !nw.still;
        const bool fMoving = !stopHeld && ownerMoving;
        if (ownerMoving) started = true;
        Sample t;
        TargetAt(trk, now - off - D, kExtrapMaxSec, &t);
        const float e = t.x - c;
        float hx = 1.0f, hz = 0.0f, vRep = 0.0f;
        if (!RouteHeading(trk, &hx, &hz, &vRep)) { hx = 1.0f; hz = 0.0f; vRep = 0.0f; }
        const double age = (now - off) - nw.t;
        float lx = 0.0f, lz = 0.0f;
        NeverPastLimit(stopHeld, S, 0.0f, nw.x, 0.0f, s.lead && fMoving, 1.0f, 0.0f, vRep, age, LimitLeadCapSec(D, s.ivl), 1.0f, &lx, &lz);
        /* the halt and the restart, as FollowDriveStep */
        if (halted && !stopHeld && NeverPastRestart(c, 0.0f, lx, lz, 1.0f, 0.0f))
        {
            halted = false; restartAt = now + 0.1;   /* a fresh path: about 0.1 s before the engine walks it */
            const double h = now - haltAt; if (h > o.maxHaltSec) o.maxHaltSec = h;
        }
        if (!halted && spdPrev > 0.5f && NeverPastHalt(c, 0.0f, lx, lz, 1.0f, 0.0f))
        {
            halted = true; haltAt = now; ++o.halts; lastLeave = now;
        }
        float spd = 0.0f;
        if (halted) { if (stopHeld && S - c > kStopArriveDist) spd = s.v; }
        else if (!started || now < restartAt) spd = 0.0f;
        else if (stopHeld) spd = c < S ? s.v : 0.0f;
        else if (!fMoving) spd = c < nw.x - 0.25f ? s.v : 0.0f;   /* walks to N and arrives */
        else
        {
            spd = s.v * s.copyMul;
            if (s.steer)
            {
                if (e > 0.75f) { float b = s.v + e / 2.0f; if (b > s.v * 1.4f) b = s.v * 1.4f; if (b > spd) spd = b; }
                spd *= PaceFactor(e);
            }
        }
        c += spd * (float)dt;
        if (started && fMoving) { const float a = c - ownerX; if (a > o.maxAhead) o.maxAhead = a; }
        if (s.stopAt >= 0.0) { const float p = c - S; if (p > o.maxPastStop) o.maxPastStop = p; }
        double ms = 0.0;
        const int cause = WalkStopCause(halted, stopHeld, now - lastLeave, false);
        if (WalkStopStep(&ws, now, ownerMoving, spd, cause, vRep, (nw.x - c), 1.0f, &ms)) {}
        spdPrev = spd;
    }
    o.endX = c;
    o.wsStops = ws.n; o.wsNeverPast = ws.nCause[kWsNeverPast];
#ifdef WS_DEBUG
    std::printf("sim ivl=%.3f lead=%d mul=%.2f steer=%d stopAt=%.1f send=%d: halts=%d maxHalt=%.3f maxAhead=%.2f pastStop=%.2f end=%.1f S=%.1f ws=%lld/%lld\n",
                s.ivl, s.lead ? 1 : 0, s.copyMul, s.steer ? 1 : 0, s.stopAt, s.sendStop ? 1 : 0, o.halts, o.maxHaltSec, o.maxAhead, o.maxPastStop, o.endX, o.stopX, o.wsStops, o.wsNeverPast);
#endif
    return o;
}

WsSim WsWalk(double ivl, bool lead)
{
    WsSim s;
    s.ivl = ivl; s.latBase = 0.03; s.jit = 0.06; s.v = 27.0f; s.copyMul = 1.03f; s.steer = true; s.lead = lead;
    s.stopAt = -1.0; s.sendStop = false; s.dur = 20.0;
    return s;
}

}   /* namespace */

void t_walkstop_limit()
{
    using namespace followplay;
    float lx = 0.0f, lz = 0.0f;
    /* the stated stop point, lead or not */
    NeverPastLimit(true, 7.0f, 8.0f, 100.0f, 0.0f, true, 1.0f, 0.0f, 27.0f, 0.2, 0.3, 1.0f, &lx, &lz);
    if (lx != 7.0f || lz != 8.0f) Fail("G26 limit: with a stop stated the limit is not the stop point");
    /* no lead: N exactly (an NPC copy, an owner that stands) */
    NeverPastLimit(false, 0.0f, 0.0f, 100.0f, 5.0f, false, 1.0f, 0.0f, 27.0f, 0.2, 0.3, 1.0f, &lx, &lz);
    if (lx != 100.0f || lz != 5.0f) Fail("G26 limit: with no lead the limit is not N");
    /* the lead: N + h x v x age */
    NeverPastLimit(false, 0.0f, 0.0f, 100.0f, 0.0f, true, 0.0f, 1.0f, 27.0f, 0.2, 0.3, 1.0f, &lx, &lz);
    if (!(lx == 100.0f && lz > 5.39f && lz < 5.41f)) Fail("G26 limit: a walker's limit 0.2 s after N is not 5.4 u on along h");
    /* the time cap */
    NeverPastLimit(false, 0.0f, 0.0f, 100.0f, 0.0f, true, 1.0f, 0.0f, 27.0f, 2.0, 0.3, 1.0f, &lx, &lz);
    if (!(lx > 108.09f && lx < 108.11f)) Fail("G26 limit: the lead is not capped at the cap's time");
    /* the distance cap, widened by the game speed */
    NeverPastLimit(false, 0.0f, 0.0f, 0.0f, 0.0f, true, 1.0f, 0.0f, 1000.0f, 0.5, 0.6, 1.0f, &lx, &lz);
    if (!(lx > 29.99f && lx < 30.01f)) Fail("G26 limit: a bad speed moves the limit further than kLimitLeadMaxDist");
    NeverPastLimit(false, 0.0f, 0.0f, 0.0f, 0.0f, true, 1.0f, 0.0f, 1000.0f, 0.5, 0.6, 2.0f, &lx, &lz);
    if (!(lx > 59.99f && lx < 60.01f)) Fail("G26 limit: the distance cap is not widened by the game speed");
    /* values that are not numbers, a speed or an age of 0 or less: N */
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const double dnan = std::numeric_limits<double>::quiet_NaN();
    NeverPastLimit(false, 0.0f, 0.0f, 50.0f, 0.0f, true, 1.0f, 0.0f, nan, 0.2, 0.3, 1.0f, &lx, &lz);
    if (lx != 50.0f) Fail("G26 limit: a speed that is not a number moves the limit");
    NeverPastLimit(false, 0.0f, 0.0f, 50.0f, 0.0f, true, 1.0f, 0.0f, 27.0f, dnan, 0.3, 1.0f, &lx, &lz);
    if (lx != 50.0f) Fail("G26 limit: an age that is not a number moves the limit");
    NeverPastLimit(false, 0.0f, 0.0f, 50.0f, 0.0f, true, 1.0f, 0.0f, 27.0f, -0.1, 0.3, 1.0f, &lx, &lz);
    if (lx != 50.0f) Fail("G26 limit: a negative age moves the limit (back behind N)");
    NeverPastLimit(false, 0.0f, 0.0f, 50.0f, 0.0f, true, 1.0f, 0.0f, -27.0f, 0.2, 0.3, 1.0f, &lx, &lz);
    if (lx != 50.0f) Fail("G26 limit: a negative speed moves the limit");
    /* the cap: max(D, I), at most kLimitLeadMaxSec; a bad delay is the default one */
    if (LimitLeadCapSec(0.3, 0.2) != 0.3) Fail("G26 cap: max(0.3, 0.2) is not 0.3");
    if (LimitLeadCapSec(0.3, 0.45) != 0.45) Fail("G26 cap: an interval longer than the delay is not the cap");
    if (LimitLeadCapSec(0.3, 3.0) != kLimitLeadMaxSec) Fail("G26 cap: a long interval is not capped at kLimitLeadMaxSec");
    if (LimitLeadCapSec(dnan, dnan) != kDelayDefaultSec) Fail("G26 cap: values that are not numbers do not give the default delay");
    /* a copy level with the lead's limit halts; one v x D short of it does not */
    NeverPastLimit(false, 0.0f, 0.0f, 100.0f, 0.0f, true, 1.0f, 0.0f, 27.0f, 0.2, 0.3, 1.0f, &lx, &lz);
    if (!NeverPastHalt(lx - 0.1f, 0.0f, lx, lz, 1.0f, 0.0f)) Fail("G26 limit: a copy level with the lead's limit does not halt");
    if (NeverPastHalt(lx - 27.0f * 0.3f, 0.0f, lx, lz, 1.0f, 0.0f)) Fail("G26 limit: a copy one delay behind the lead's limit halts");
}

void t_walkstop_replay()
{
    /* THE RED: the old limit halts a copy whose owner walks steadily at 1x (its game at 40 fps: I = 0.3 s; at 60 fps: 0.2 s) */
    const WsOut old40 = WsRun(WsWalk(0.3, false));
    const WsOut old60 = WsRun(WsWalk(0.2, false));
    if (old40.halts < 5 || old60.halts < 2)
    {
        char b[200]; _snprintf_s(b, sizeof(b), _TRUNCATE, "G26 replay: the record of the defect no longer holds (old limit halts: 40 fps %d, 60 fps %d)", old40.halts, old60.halts);
        Fail(b);
    }
    if (old40.wsNeverPast < 1) Fail("G26 replay: the measure does not see the old limit's stops as cause never-past");
    /* THE RULE: the same walks, no halt and no stop counted */
    const double ivls[4] = { 0.1, 0.2, 0.3, 0.45 };
    for (int i = 0; i < 4; ++i)
    {
        const WsOut n = WsRun(WsWalk(ivls[i], true));
        if (n.halts != 0 || n.wsStops != 0)
        {
            char b[220]; _snprintf_s(b, sizeof(b), _TRUNCATE, "G26 replay: an owner walking at 1x (report every %.2f s) still halts its copy (%d halts, %lld stops counted, longest %.2f s)",
                                     ivls[i], n.halts, n.wsStops, n.maxHaltSec);
            Fail(b);
        }
        if (n.maxAhead > 0.5f) Fail("G26 replay: a steered copy runs ahead of its owner's real position");
    }
    /* 2x / 3x (owner reports every 6 / 4 frames of a 60 fps game, the owner's speed per real second doubled / tripled) */
    { WsSim s = WsWalk(0.1, true); s.v = 54.0f; const WsOut n = WsRun(s); if (n.halts != 0) Fail("G26 replay: a 2x walk halts its copy"); }
    { WsSim s = WsWalk(0.0667, true); s.v = 81.0f; const WsOut n = WsRun(s); if (n.halts != 0) Fail("G26 replay: a 3x walk halts its copy"); }

    /* NEGATIVE 1: the owner stops and says so - the copy stands on the stop point, never past it, new limit as old */
    for (int r = 0; r < 2; ++r)
    {
        WsSim s = WsWalk(r == 0 ? 0.2 : 0.3, true); s.stopAt = 5.0; s.sendStop = true; s.dur = 8.0;
        const WsOut n = WsRun(s);
        if (n.maxPastStop > 0.01f) Fail("G26 replay: a copy walks past its owner's stated stop point");
        if (!(n.endX > n.stopX - 1.0f)) Fail("G26 replay: a copy does not reach its owner's stated stop point");
    }
    /* NEGATIVE 2: the owner stands (its reports turn still) and its stop message never comes. At 60 fps the still report
       arrives before the copy reaches the owner's last point: never past it. At 40 fps the last moving report (the one sent
       just after the body stopped, on the stop point) is carried on until the still one comes - bounded by the lead's cap,
       v x max(D, I): the stop message, sent 2 frames after the body stops, is what keeps a copy on the point. */
    {
        WsSim s = WsWalk(0.2, true); s.stopAt = 5.0; s.sendStop = false; s.dur = 8.0;
        const WsOut n = WsRun(s);
        if (n.maxPastStop > followplay::kPastSlack) Fail("G26 replay: a copy whose owner stood still walks past the owner's last point");
        s.ivl = 0.3;
        const WsOut m = WsRun(s);
        const float bound = s.v * (float)followplay::LimitLeadCapSec(followplay::PlaybackDelay(0.3), 0.3);
        if (m.maxPastStop > bound) Fail("G26 replay: with its stop message lost, a copy passes its owner's last point by more than the lead's cap");
    }
    /* NEGATIVE 3: a copy that would run ahead (its gait 1.5 x, no pace) is held - never visibly ahead of its owner */
    for (int r = 0; r < 2; ++r)
    {
        WsSim s = WsWalk(r == 0 ? 0.2 : 0.3, true); s.copyMul = 1.5f; s.steer = false;
        const WsOut n = WsRun(s);
        if (n.halts < 1) Fail("G26 replay: a copy running ahead of its owner is never held");
        if (n.maxAhead > 1.0f) Fail("G26 replay: a copy running ahead of its owner gets more than 1 u past the owner's real position");
    }
}

void t_walkstop_watch()
{
    using namespace followplay;
    WalkStopWatch w; WalkStopReset(&w);
    double ms = 0.0, now = 100.0;
    const double dt = 1.0 / 60.0;
    /* standing at the start of a walk (never seen walking): no stop */
    for (int i = 0; i < 30; ++i) { now += dt; if (WalkStopStep(&w, now, true, 0.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms)) Fail("G26 watch: a copy not yet walking counts a stop"); }
    /* walking, then 0.3 s standing at N, then walking: one stop, cause never-past, about 300 ms */
    for (int i = 0; i < 30; ++i) { now += dt; WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms); }
    bool counted = false;
    for (int i = 0; i < 18; ++i) { now += dt; if (WalkStopStep(&w, now, true, 0.0f, kWsNeverPast, 27.0f, 0.3f, 1.0f, &ms)) counted = true; }
    for (int i = 0; i < 3; ++i) { now += dt; if (WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms)) counted = true; }
    if (!counted || w.n != 1 || w.nCause[kWsNeverPast] != 1 || !(w.maxMs > 280.0 && w.maxMs < 320.0))
        Fail("G26 watch: a 0.3 s stop at N while the owner walks is not counted once, cause never-past, about 300 ms");
    if (!WalkStopLineDue(w, now)) Fail("G26 watch: the first stop does not make a line due");
    WalkStopLineDone(&w, now);
    if (WalkStopLineDue(w, now + 1.0)) Fail("G26 watch: a line is due with no stop in its window");
    /* one frame at 0 (noise): no stop */
    now += dt; WalkStopStep(&w, now, true, 0.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms);
    now += dt; WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms);
    if (w.n != 1) Fail("G26 watch: one still frame counts as a stop");
    /* a stop the owner's own stop ends (the owner no longer walks): dropped */
    for (int i = 0; i < 18; ++i) { now += dt; WalkStopStep(&w, now, true, 0.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms); }
    for (int i = 0; i < 18; ++i) { now += dt; WalkStopStep(&w, now, false, 0.0f, kWsStop, 0.0f, 0.0f, 1.0f, &ms); }
    for (int i = 0; i < 18; ++i) { now += dt; WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms); }
    if (w.n != 1) Fail("G26 watch: the end of the owner's walk counts as a brief stop");
    /* a pause (frames 2 s apart) drops the open stop */
    for (int i = 0; i < 6; ++i) { now += dt; WalkStopStep(&w, now, true, 0.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms); }
    now += 2.0; WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms);
    if (w.n != 1) Fail("G26 watch: a pause counts as a stop");
    /* a second stop (path wait) 1 s later: counted, but the line waits for 30 s after the last one */
    for (int i = 0; i < 12; ++i) { now += dt; WalkStopStep(&w, now, true, 0.0f, kWsPathWait, 27.0f, 5.0f, 2.0f, &ms); }
    now += dt; WalkStopStep(&w, now, true, 27.0f, kWsOther, 27.0f, 5.0f, 1.0f, &ms);
    if (w.n != 2 || w.nCause[kWsPathWait] != 1 || w.wn != 1 || w.wMaxM != 2.0f) Fail("G26 watch: a path-wait stop is not counted in the window with its game speed");
    if (WalkStopLineDue(w, now)) Fail("G26 watch: a second line comes within 30 s");
    if (!WalkStopLineDue(w, w.lineAt + kWsLineSec + 0.01)) Fail("G26 watch: no line 30 s after the last one with a stop in the window");
    /* the cause's order */
    if (WalkStopCause(true, false, 99.0, true) != kWsNeverPast) Fail("G26 cause: held at the limit is not never-past");
    if (WalkStopCause(true, true, 99.0, false) != kWsStop) Fail("G26 cause: held at a stated stop is not stop");
    if (WalkStopCause(false, false, 0.5, true) != kWsPathLeave) Fail("G26 cause: a stop just after a path leave is not path-leave");
    if (WalkStopCause(false, false, 5.0, true) != kWsPathWait) Fail("G26 cause: a stop waiting on a path is not path-wait");
    if (WalkStopCause(false, false, 5.0, false) != kWsOther) Fail("G26 cause: anything else is not other");
}

void t_walkstop_wiring()
{
    const std::string rp = T313ReadFile("../coop-plugin/replicate.cpp");
    const size_t fn = rp.find("static bool FollowDriveStep(unsigned int uid, Puppet& p, CharMovement* mv, const Ogre::Vector3& cur,");
    const size_t fnEnd = fn == std::string::npos ? fn : rp.find("// THE PATH OR THE PUSH.", fn);
    if (fn == std::string::npos || fnEnd == std::string::npos) { Fail("G26 wiring: FollowDriveStep's never-past block not found"); return; }
    const size_t lim = rp.find("followplay::NeverPastLimit(p.stopHeld, p.stopX, p.stopZ, p.fNX, p.fNZ, playerCopy && p.fMoving,", fn);
    const size_t rs = rp.find("followplay::NeverPastRestart(cur.x, cur.z, lx, lz, p.fHX, p.fHZ)", fn);
    const size_t ht = rp.find("followplay::NeverPastHalt(cur.x, cur.z, lx, lz, p.fHX, p.fHZ)", fn);
    if (lim > fnEnd || rs > fnEnd || ht > fnEnd || !(lim < rs && lim < ht))
        Fail("G26 wiring: the never-past halt and restart do not read the limit from followplay::NeverPastLimit");
    if (rp.find("const float lx = p.stopHeld ? p.stopX : p.fNX, lz = p.stopHeld ? p.stopZ : p.fNZ;", fn) < fnEnd)
        Fail("G26 wiring: FollowDriveStep still takes N itself as the limit");
    /* the measure */
    if (rp.find("followplay::WalkStopStep(&p.fWalkStop,") == std::string::npos) Fail("G26 wiring: the copy's frames do not feed the walk-stop measure");
    if (rp.find("\"[WALKSTOP] uid=%u stops=%d since=%.0fs meanMs=%.0f maxMs=%.0f cause[neverPast,stop,pathLeave,pathWait,other]=") == std::string::npos) Fail("G26 wiring: no [WALKSTOP] line");
    if (rp.find("followplay::WalkStopLineDue(p.fWalkStop,") == std::string::npos) Fail("G26 wiring: the [WALKSTOP] line is not spaced by WalkStopLineDue");
    if (rp.find(" walkStop[stops,neverPast,stop,pathLeave,pathWait,other,meanMs,maxMs]=") == std::string::npos)
        Fail("G26 wiring: the report's follow fields do not carry the walk-stop counters");
    if (rp.find("p.fLastPathLeaveAt = NowSeconds();") == std::string::npos) Fail("G26 wiring: PathLeave does not note when the copy left its path");
}

}   /* namespace suite */

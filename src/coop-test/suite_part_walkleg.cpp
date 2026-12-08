/* src/coop-test/suite_part_walkleg.cpp - GUARD G23 (2026-12-08): A PLAYER'S COPY NO LONGER WALKS BY FITS ON A LONG WALK.
 *
 * The defect (host's log, uid 4206594, order 25285480): on a long walk the engine lands the route one leg at a time, so the
 * owner's walk end is the end of the leg it walks now - a new one every 2 to 6 s, 350 to 500 u ahead, 35143 down to 32195 u
 * from the ordered point. The copy took each one as its goal; FollowDest made it the path's destination once N came within
 * GoalReachDist of it, and the copy braked and stood on it until N was past it or the next leg's end came: "a few steps, a
 * pause, a few steps". The rule (src/common/followplay.h): an end farther than kWalkLegDist from the ordered point is a leg
 * (WalkEndIsLeg) and WalkEndApply takes no goal from it (kWalkLeg); the walk's last leg, near the ordered point, is the goal.
 * These tests sweep:
 *   - the rule: the log's leg ends are legs, the ends seen at a real walk's end (0 to 41 u, one 89 u) are not;
 *   - the copy's goal: a leg drops the goal (even one held from the same order), the last leg's end is taken, a stop's used-up
 *     goal is left alone, an older order's leg changes nothing, an omitted leg flag keeps the old rule;
 *   - the destination, with the log's numbers: on a leg the copy walks to the keep-walking point past the leg's end, also when
 *     it stands on that end; at the walk's real end the goal is the destination, as before (red if WalkEndIsLeg says no);
 *   - the wiring: ApplyRemoteWalkEnd measures the end against the ordered point, passes the flag, counts and logs the leg.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <limits>
#include <string>
#include "suite.h"
#include "../common/followplay.h"

namespace suite {
namespace {

/* The log's order 25285480: the ordered point lies 35143 u along +x from the first leg's end (the log's fromOrder). */
const float kWlOrderX = 19314.5f + 35143.0f, kWlOrderZ = 47871.7f;

/* The copy's goal after one walk-end block, by the plugin's own steps (replicate.cpp ApplyRemoteWalkEnd). */
int WlApply(followplay::WalkEndCopy* c, unsigned int order, int endHave, float ex, float ez, float ox, float oz,
            bool* spent, float sx, float sz, bool* have, float* gx, float* gz)
{
    const int leg = (endHave != 0 && followplay::WalkEndIsLeg(ex, ez, ox, oz)) ? 1 : 0;
    return followplay::WalkEndApply(c, 1, order, endHave, ex, ez, spent, sx, sz, have, gx, gz, leg);
}

/* A visible player's copy of an owner running +x at 90 u/s, N at nx, the copy at cx (z the leg's). */
followplay::DestIn WlDest(float nx, float cx, float z, bool haveG, float gx, float gz)
{
    followplay::DestIn in;
    in.stopHeld = false; in.sx = in.sz = 0.0f; in.hidden = false; in.ownerMoving = true;
    in.haveN = true; in.nx = nx; in.nz = z; in.haveH = true; in.hx = 1.0f; in.hz = 0.0f; in.v = 90.0f;
    in.haveG = haveG; in.gx = gx; in.gz = gz; in.cx = cx; in.cz = z; in.playerCopy = true;
    return in;
}

}   /* namespace */

void t_walkleg_rule()
{
    using namespace followplay;
    if (!(kWalkLegDist > 89.4f && kWalkLegDist < 300.0f)) Fail("G23 rule: kWalkLegDist must lie above the real ends seen (up to 89 u) and below the legs (300 u and more)");
    /* the log's leg ends, against the order's ordered point */
    if (!WalkEndIsLeg(19314.5f, 47871.7f, kWlOrderX, kWlOrderZ)) Fail("G23 rule: an end 35143 u from the ordered point is not a leg");
    if (!WalkEndIsLeg(22778.1f, 47130.9f, kWlOrderX, kWlOrderZ)) Fail("G23 rule: the log's last leg end (32195 u off) is not a leg");
    if (!WalkEndIsLeg(-51172.3f, 3765.1f, -51172.3f + 1066.7f, 3765.1f)) Fail("G23 rule: a squad member's leg 1067 u off is not a leg");
    /* the real ends seen: on the ordered point, or tens of units off it */
    const float realOff[5] = { 0.0f, 1.4f, 12.3f, 41.2f, 89.4f };
    for (int i = 0; i < 5; ++i)
        if (WalkEndIsLeg(500.0f + realOff[i], 7.0f, 500.0f, 7.0f)) Fail("G23 rule: a walk's real end tens of units from the ordered point is read as a leg");
    if (WalkEndIsLeg(560.0f, 87.0f, 500.0f, 7.0f)) Fail("G23 rule: an end exactly kWalkLegDist off (60, 80) is a leg");
    if (!WalkEndIsLeg(600.5f, 7.0f, 500.0f, 7.0f)) Fail("G23 rule: an end just past kWalkLegDist is not a leg");
    /* a distance that is not a number gives no goal */
    const float notNum = std::numeric_limits<float>::quiet_NaN();
    if (!WalkEndIsLeg(notNum, 7.0f, 500.0f, 7.0f) || !WalkEndIsLeg(500.0f, 7.0f, notNum, 7.0f)) Fail("G23 rule: an end or ordered point that is not a number gives a goal");
}

void t_walkleg_apply()
{
    using namespace followplay;
    WalkEndCopy c; WalkEndCopyReset(&c);
    bool have = false, spent = false; float gx = 0.0f, gz = 0.0f;
    /* the first leg of a new order: no goal, the order adopted */
    if (WlApply(&c, 25285480u, 1, 19314.5f, 47871.7f, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz) != kWalkLeg || have
        || c.haveOrder != 1 || c.order != 25285480u)
        Fail("G23 apply: a leg's end of a new order is taken as the goal, or the order is not adopted");
    /* a goal held from the same order (as the old rule left it) is dropped by the next leg */
    have = true; gx = 19314.5f; gz = 47871.7f;
    if (WlApply(&c, 25285480u, 1, 19671.3f, 47845.8f, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz) != kWalkLeg || have)
        Fail("G23 apply: the same order's next leg keeps the previous leg's end as the goal - the copy would stand on it");
    /* the walk's last leg ends near the ordered point: the goal, as before */
    if (WlApply(&c, 25285480u, 1, kWlOrderX - 6.1f, kWlOrderZ, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz) != kWalkTake || !have
        || gx != kWlOrderX - 6.1f || gz != kWlOrderZ)
        Fail("G23 apply: the walk's real end (6 u from the ordered point) is not the goal");
    /* an older order's leg changes nothing */
    if (WlApply(&c, 25285479u, 1, 0.0f, 0.0f, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz) != kWalkOld || !have || c.order != 25285480u)
        Fail("G23 apply: an older order's leg drops the goal or the order");
    /* a block with no end yet: the flag plays no part (the old rule's kWalkKeep / kWalkClear) */
    if (WlApply(&c, 25285480u, 0, 0.0f, 0.0f, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz) != kWalkKeep || !have)
        Fail("G23 apply: the same order with no end lost its goal");
    /* a leg leaves the stop's used-up goal as it is */
    WalkEndCopy c2; WalkEndCopyReset(&c2);
    bool have2 = false, spent2 = true; float gx2 = 0.0f, gz2 = 0.0f;
    if (WlApply(&c2, 77u, 1, 19314.5f, 47871.7f, kWlOrderX, kWlOrderZ, &spent2, 900.0f, 900.0f, &have2, &gx2, &gz2) != kWalkLeg || have2 || !spent2)
        Fail("G23 apply: a leg clears the goal the owner's last stop used up");
    /* the call without the flag is the old rule (every caller before G23) */
    WalkEndCopy c3; WalkEndCopyReset(&c3);
    bool have3 = false, spent3 = false; float gx3 = 0.0f, gz3 = 0.0f;
    if (WalkEndApply(&c3, 1, 9u, 1, 19314.5f, 47871.7f, &spent3, 0.0f, 0.0f, &have3, &gx3, &gz3) != kWalkTake || !have3)
        Fail("G23 apply: WalkEndApply without the leg flag no longer takes the end");
}

void t_walkleg_dest()
{
    using namespace followplay;
    const float legX = 20124.1f, z = 47794.3f;   /* the log's leg end at 5808.922 */
    /* the copy's goal from that block, by the plugin's steps */
    WalkEndCopy c; WalkEndCopyReset(&c);
    bool have = false, spent = false; float gx = 0.0f, gz = 0.0f;
    WlApply(&c, 25285480u, 1, legX, z, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz);
    float dx = 0.0f, dz = 0.0f;
    /* N 40 u short of the leg's end, the copy 20 u behind N: never the leg's end */
    DestIn in = WlDest(legX - 40.0f, legX - 60.0f, z, have, gx, gz);
    const int k1 = FollowDest(in, &dx, &dz);
    if (k1 != kDestKeep || !(dx > legX)) Fail("G23 dest: approaching a leg's end, the copy's path ends on it (it would brake and stand there)");
    /* the old rule, for the record: that same leg as the goal is the destination - the defect */
    DestIn old = WlDest(legX - 40.0f, legX - 60.0f, z, true, legX, z);
    if (FollowDest(old, &dx, &dz) != kDestGoal || dx != legX) Fail("G23 dest: the record of the defect no longer holds (FollowDest changed: see the guard again)");
    /* standing on the leg's end with N 20 u past it: the old goal keeps it there, the rule sends it on */
    DestIn onLeg = WlDest(legX + 20.0f, legX - 0.2f, z, true, legX, z);
    if (FollowDest(onLeg, &dx, &dz) != kDestGoal) Fail("G23 dest: the record of the defect (a copy held on a leg's end) no longer holds");
    onLeg.haveG = have; onLeg.gx = gx; onLeg.gz = gz;
    if (FollowDest(onLeg, &dx, &dz) != kDestKeep || !(dx > legX + 20.0f)) Fail("G23 dest: a copy on a leg's end is not sent on past N");
    /* the walk's real end: the goal is the destination, as before */
    const float endX = kWlOrderX - 6.1f;
    WlApply(&c, 25285480u, 1, endX, kWlOrderZ, kWlOrderX, kWlOrderZ, &spent, 0.0f, 0.0f, &have, &gx, &gz);
    DestIn fin = WlDest(endX - 40.0f, endX - 60.0f, kWlOrderZ, have, gx, gz);
    if (FollowDest(fin, &dx, &dz) != kDestGoal || dx != endX) Fail("G23 dest: the walk's real end is no longer the copy's destination");
}

void t_walkleg_wiring()
{
    const std::string rp = T313ReadFile("../coop-plugin/replicate.cpp");
    const size_t fn = rp.find("void ApplyRemoteWalkEnd(unsigned int uid, int taskType, float x, float z, const aiplan::WalkEnd* walk)");
    const size_t fnEnd = fn == std::string::npos ? fn : rp.find("// PROBE-START: P123", fn);
    if (fn == std::string::npos || fnEnd == std::string::npos) { Fail("G23 wiring: ApplyRemoteWalkEnd not found"); return; }
    const size_t lg = rp.find("const int leg = (walk->have != 0 && followplay::WalkEndIsLeg(walk->x, walk->z, x, z)) ? 1 : 0;", fn);
    const size_t ap = rp.find("followplay::WalkEndApply(&p.fWalk, 1,", fn);
    const size_t fl = rp.find("&p.goalHave, &p.goalX, &p.goalZ, leg);", fn);
    if (lg > fnEnd || ap > fnEnd || fl > fnEnd || !(lg < ap && ap < fl))
        Fail("G23 wiring: ApplyRemoteWalkEnd does not measure the end against the ordered point and pass the leg flag to WalkEndApply");
    if (rp.find("else if (v == followplay::kWalkLeg) { ++g_walkEndLeg; WalkEndSay(\"recv\", uid, *walk, x, z, \" leg (not the walk's end)\"); }", fn) > fnEnd)
        Fail("G23 wiring: a leg received is not counted and logged");
    if (rp.find("\" walkEnd[sent,recv,old,leg]=\"") == std::string::npos || rp.find("<< \",\" << N2(g_walkEndLeg)") == std::string::npos)
        Fail("G23 wiring: the report line does not carry the leg count");
}

}   /* namespace suite */

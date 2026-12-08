/* src/coop-test/suite_part_lotB.cpp - LOT B OF THE 2026-12-08 ITEM AUDIT: THE TWO-GAME BENCH (guard G8, defect D33).
 *
 * WHAT IT IS. Two games simulated offline - the HOLDER (writes a box) and the TAKER (asks it) - exchanging items by the
 * game-to-game protocol: REQUEST, CONFIRM, PLACED, REVOKE, the 10 s lapse, the escrow, the re-send at link-up, the give's
 * stand window. Every DECISION is taken by the pure headers the plugin itself compiles (coopshow, coopesc, coopgive,
 * gzpacktake); the bench only carries the messages and keeps the counts. No engine, no items.cpp. The flow (who sends what
 * when) is this file's reading of items.cpp (ItShowStart / ApplyItemRequest / ApplyItemConfirm / ApplyItemPlaced /
 * ApplyItemRevoke / ItPendExpire / ItEscrowEdgeCheck), checked against it on 2026-12-08 - a model, said as such.
 *
 * THE INVARIANT. Real items = holder's box + holder's ground + every kept (lifted, escrowed) item of the holder's TAKE rows
 * + taker's pack + every give escrow of the taker. The taker's shown copy of the holder's box is a mirror, never counted.
 *   - at EVERY tick the total is never below the start: no loss, not even for 100 ms;
 *   - at the end the total is the start plus the duplicates, and each duplicate has a named cause: a TAKE escrow handed
 *     back while the taker had placed it (D6, decided 2026-12-08: a double rather than a loss), or a GIVE whose holder copy
 *     stood while the giver took its item back (only when that give's messages were lost, late or cut by a link drop).
 * Faults injected: a message lost with a link drop, a message late, a message twice (the re-send roads), a failed add,
 * a refused put-back, a long link drop, the taker's game quitting, the holder leaving the session.
 *
 * MUTANT SELF-CHECK. The bench carries one switch that puts back the 2026-12-08 defect (the taker answers "placed" whatever
 * its add did): lotb_bench_sees_the_defect runs it and must see the total fall. A bench that cannot go red proves nothing.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <map>
#include <set>
#include <vector>
#include <string>
#include "suite.h"
#include "../common/gzpacktake.h"
#include "../common/rcgive.h"      /* cause-sac (G21): the drain's pairing rules the pack-dump scenario runs */
#include "../common/givecount.h"   /* cause-sac (G21): the give's count and the no-gesture verdict */

namespace suite {
namespace {

const unsigned int kBTick = 100;          /* the bench's tick */
const unsigned int kBLatency = 60;        /* one message's trip on an up link */
const unsigned int kBPendTimeoutMs = coopgive::kGiverLapseMs;   /* items.cpp kPendTimeoutMs is this constant */
const unsigned int kBFirstId = 737549124u;   /* the 2026-12-08 report's first request id */

enum { kBReq = 1, kBConfirm = 2, kBPlaced = 3, kBRevoke = 4, kBKinds = 5 };
enum { kBFNone = 0, kBFDrop = 1, kBFDelay = 2, kBFDup = 3 };
enum { kBTake = 0, kBGive = 1 };

struct BMsg { int kind; int toHolder; unsigned int id; int val; int dir; unsigned int at; unsigned int seq; };
/* the nth message of a kind handed to the link (1-based): dropped (the link drops for ms), late by ms, or delivered twice (ms apart) */
struct BFault { int kind; int nth; int what; unsigned int ms; };
/* a player's gesture on the taker's side. place: the taker's ItPlace answer in the pack (1 asked square, 2 another free square,
   0 none, -1 a fault); spill: the wearer's main section takes it when the pack is full; accept: the holder grants it */
struct BGesture { unsigned int at; int dir; int place; int spill; int accept; };
struct BWindow { unsigned int from, to; };

struct BScenario
{
    int box, pack;
    std::vector<BGesture> g;
    std::vector<BFault> f;
    std::vector<BWindow> down;
    int putBackRefusals;          /* the holder's engine refuses this many put-backs of a kept item */
    unsigned int takerQuitAt;     /* 0 never: the taker's game quits (its lists are gone, the link with it) */
    unsigned int holderLeaveAt;   /* 0 never: the holder leaves the session - every escrow goes back to its box (D6) */
    unsigned int endMs;
    BScenario() : box(10), pack(10), putBackRefusals(0), takerQuitAt(0), holderLeaveAt(0), endMs(600000) {}
};

BGesture Gest(unsigned int at, int dir, int place = 1, int spill = 0, int accept = 1)
{
    BGesture x; x.at = at; x.dir = dir; x.place = place; x.spill = spill; x.accept = accept; return x;
}
BFault Flt(int kind, int nth, int what, unsigned int ms) { BFault x; x.kind = kind; x.nth = nth; x.what = what; x.ms = ms; return x; }
BWindow Win(unsigned int a, unsigned int b) { BWindow w; w.from = a; w.to = b; return w; }

struct BRow   /* the holder's pending row (items.cpp ItOwnerPend) */
{
    int dir, cfSent, escrow, kept, refusals, backPending;
    unsigned int since, quiet, here;
    long gen;
};
struct BPend { int dir; unsigned int sentAt; int escrowAlive; int place, spill; };   /* the taker's request in flight */
struct BLapsed { int dir; int revokedAtLapse; int place, spill; };                 /* items.cpp ItLapsed */
struct BRevokeKeep { unsigned int upMs, lastTry; };

struct Bench
{
    BScenario sc;           /* a copy: no reference or const member (W4's C4512) */
    int mutYesWithoutAdd;   /* the 2026-12-08 defect put back: PLACED ok=1 whatever the add did */
    /* the holder */
    int box, hGround;
    std::map<unsigned int, BRow> rows;
    coopesc::DoneRing done;
    std::set<unsigned int> returned;
    /* the taker */
    int pack;
    std::map<unsigned int, BPend> pend;
    std::map<unsigned int, BLapsed> lapsed;
    coopesc::TakerList tl;
    std::map<unsigned int, BRevokeKeep> revokeKeep;
    /* the link */
    int up, quit;
    long gen;
    unsigned int upSince, seq, now, nextId;
    std::vector<BMsg> wire;
    std::vector<BWindow> downs;
    int sent[kBKinds];
    /* what each game counts (the plugin's own counters' names in the comments) */
    int placedDup, placedAfterReturn, placedUnknown, revokeUnknown, giveStood, escrowReturned, groundPuts, lateTakePlaced,
        lateGiveRemoved, reRevoke, refusedStart, revokeGaveUp, revokeLostInFlight, escrowed, selfCheck;
    /* what really happened (the bench sees both games) */
    std::set<unsigned int> tPlaced, hKeptBack, tGaveBack, hBuilt, hRemoved, tLateRemoved, troubled;
    int initial, minTotal;

    Bench(const BScenario& s, int mut = 0)
        : sc(s), mutYesWithoutAdd(mut), box(s.box), hGround(0), pack(s.pack), up(1), quit(0), gen(1), upSince(0), seq(0), now(0),
          nextId(kBFirstId), downs(s.down),
          placedDup(0), placedAfterReturn(0), placedUnknown(0), revokeUnknown(0), giveStood(0), escrowReturned(0), groundPuts(0),
          lateTakePlaced(0), lateGiveRemoved(0), reRevoke(0), refusedStart(0), revokeGaveUp(0), revokeLostInFlight(0), escrowed(0),
          selfCheck(0)
    {
        for (int k = 0; k < kBKinds; ++k) sent[k] = 0;
        initial = Total();
        minTotal = initial;
    }

    int Total() const
    {
        int t = box + hGround + pack;
        for (std::map<unsigned int, BRow>::const_iterator i = rows.begin(); i != rows.end(); ++i)
            if (i->second.dir == kBTake && i->second.kept != 0) ++t;
        for (std::map<unsigned int, BPend>::const_iterator i = pend.begin(); i != pend.end(); ++i)
            if (i->second.dir == kBGive && i->second.escrowAlive != 0) ++t;
        return t;
    }
    int DupTake() const
    {
        int n = 0;
        for (std::set<unsigned int>::const_iterator i = tPlaced.begin(); i != tPlaced.end(); ++i) if (hKeptBack.count(*i) != 0) ++n;
        return n;
    }
    /* a give the giver took back while the holder's built copy stayed */
    int DupGive(int* untroubled) const
    {
        int n = 0;
        if (untroubled != 0) *untroubled = 0;
        for (std::set<unsigned int>::const_iterator i = tGaveBack.begin(); i != tGaveBack.end(); ++i)
            if (hBuilt.count(*i) != 0 && hRemoved.count(*i) == 0 && tLateRemoved.count(*i) == 0)
            {
                ++n;
                if (untroubled != 0 && troubled.count(*i) == 0) ++*untroubled;
            }
        return n;
    }

    /* ---- the link ---- */
    void Trouble(const BMsg& m) { if (m.kind == kBReq || m.kind == kBConfirm || m.kind == kBRevoke) troubled.insert(m.id); }
    int Send(int kind, int toHolder, unsigned int id, int val, int dir)
    {
        if (up == 0) return 0;   /* not handed to the link */
        ++sent[kind];
        BMsg m; m.kind = kind; m.toHolder = toHolder; m.id = id; m.val = val; m.dir = dir; m.at = now + kBLatency; m.seq = seq++;
        int what = kBFNone;
        unsigned int ms = 0;
        for (size_t i = 0; i < sc.f.size(); ++i) if (sc.f[i].kind == kind && sc.f[i].nth == sent[kind]) { what = sc.f[i].what; ms = sc.f[i].ms; }
        if (what == kBFDrop)
        {   /* handed, then lost: the link drops under it */
            Trouble(m);
            downs.push_back(Win(now, now + ms));
            LinkDown();
            return 1;
        }
        if (what == kBFDelay) { m.at += ms; Trouble(m); }
        wire.push_back(m);
        if (what == kBFDup) { BMsg d = m; d.at += ms; d.seq = seq++; wire.push_back(d); }
        return 1;
    }
    void LinkDown()
    {
        if (up == 0) return;
        up = 0;
        for (size_t i = 0; i < wire.size(); ++i) { Trouble(wire[i]); if (wire[i].kind == kBRevoke) ++revokeLostInFlight; }
        wire.clear();   /* what was in flight is gone with the link */
    }
    void LinkUp()
    {
        up = 1; ++gen; upSince = now;
        for (std::map<unsigned int, BRow>::iterator i = rows.begin(); i != rows.end(); ++i)
            if ((coopesc::EscRowEdge(&i->second.gen, gen, 1, i->second.dir, i->second.cfSent, 0) & coopesc::kEscEdQuiet) != 0)
                i->second.quiet = 0;   /* the quiet clock restarts at every link edge */
    }
    int WantUp() const
    {
        if (quit != 0) return 0;
        for (size_t i = 0; i < downs.size(); ++i) if (downs[i].from <= now && now < downs[i].to) return 0;
        return 1;
    }

    /* ---- the holder ---- */
    /* a kept item goes back: ItRollbackTake's put-back (coopesc::PutBackArm), the kGroundAfter-th refusal at the owner's feet */
    int HolderPutBack(unsigned int id, BRow& r)
    {
        const int placed = (r.refusals < sc.putBackRefusals) ? 0 : 1;
        const int arm = coopesc::PutBackArm(placed, 1);
        if (arm == coopesc::kPbPut) { ++box; r.kept = 0; hKeptBack.insert(id); return 1; }
        if (arm == coopesc::kPbLost) { r.kept = 0; return 1; }   /* the old lost arm: the object is gone - the invariant sees it */
        if (arm != coopesc::kPbKeep) { selfCheck = 1; return 0; }
        ++r.refusals;
        if (coopesc::RefusalAction(r.refusals) == coopesc::kRfGround) { ++hGround; ++groundPuts; r.kept = 0; hKeptBack.insert(id); return 1; }
        r.backPending = 1;
        return 0;
    }
    void HolderRequest(const BMsg& m)
    {
        if (rows.count(m.id) != 0 || done.Has(0, m.id, 0, 0) != 0 || returned.count(m.id) != 0) return;
        BRow r; r.dir = m.dir; r.cfSent = 0; r.escrow = 0; r.kept = 0; r.refusals = 0; r.backPending = 0; r.since = 0; r.quiet = 0; r.here = 0; r.gen = gen;
        if (m.dir == kBTake)
        {
            if (m.val == 0 || box <= 0) { Send(kBConfirm, 0, m.id, 0, m.dir); return; }   /* refused: nothing moves */
            --box; r.kept = 1;   /* lifted out of the box, kept alive in no inventory */
            rows[m.id] = r;
            rows[m.id].cfSent = Send(kBConfirm, 0, m.id, 1, m.dir);
        }
        else
        {
            if (m.val == 0) { Send(kBConfirm, 0, m.id, 0, m.dir); return; }
            ++box; hBuilt.insert(m.id);   /* the give is built into the box at once */
            rows[m.id] = r;
            rows[m.id].cfSent = Send(kBConfirm, 0, m.id, 1, m.dir);
        }
    }
    void HolderPlaced(const BMsg& m)
    {
        std::map<unsigned int, BRow>::iterator it = rows.find(m.id);
        if (m.val == coopgive::kPlacedGiveDone)
        {
            const int found = (it != rows.end()) ? 1 : 0;
            if (coopgive::PlacedDoneAction(m.val, found, found ? it->second.dir : 0, m.id, m.id, 1, 1) == coopgive::kDnClose) rows.erase(it);
            return;
        }
        if (it == rows.end() || it->second.dir != kBTake)
        {
            const int miss = coopesc::PlacedMissAction(done.Has(0, m.id, 0, 0), returned.count(m.id) != 0 ? 1 : 0, 0);
            if (miss == coopesc::kMissDup) ++placedDup;
            else if (miss == coopesc::kMissAfterReturn) ++placedAfterReturn;   /* g_escPlacedAfterReturn: "on BOTH games (D6)" */
            else ++placedUnknown;
            return;
        }
        BRow& r = it->second;
        if (r.backPending != 0) return;
        done.Note(0, m.id);
        if (m.val != 0) { r.kept = 0; rows.erase(it); return; }   /* it landed on the taker: our copy is destroyed */
        if (HolderPutBack(m.id, r) != 0) rows.erase(it);           /* not placed: our kept item goes back */
    }
    void HolderRevoke(const BMsg& m)
    {
        std::map<unsigned int, BRow>::iterator it = rows.find(m.id);
        if (it == rows.end() || coopgive::GiveRowMatch(it->second.dir, m.id, m.id, 1, 1) == coopgive::kGmNone) { ++revokeUnknown; return; }
        --box; hRemoved.insert(m.id);   /* exactly the object built is removed */
        rows.erase(it);
    }
    void HolderTick(unsigned int dt)
    {
        std::vector<unsigned int> gone;
        for (std::map<unsigned int, BRow>::iterator it = rows.begin(); it != rows.end(); ++it)
        {
            const unsigned int id = it->first;
            BRow& r = it->second;
            r.since += dt;
            r.here = coopesc::QuietStep(r.here, dt, up, coopesc::kQuietDtCapMs);   /* the giver is in the world while the link is up */
            if (r.escrow != 0) r.quiet = coopesc::QuietStep(r.quiet, dt, up, coopesc::kQuietDtCapMs);
            if (r.dir == kBTake)
            {
                if (r.backPending != 0) { if (HolderPutBack(id, r) != 0) gone.push_back(id); continue; }
                const int act = coopesc::ExpireAction(0, r.cfSent, r.escrow, r.since, r.quiet, kBPendTimeoutMs, coopesc::kEscrowQuietMs);
                if (act == coopesc::kExpEscrow) { r.escrow = 1; r.quiet = 0; ++escrowed; }
                else if (act == coopesc::kExpRollback) { if (HolderPutBack(id, r) != 0) gone.push_back(id); }
                else if (act == coopesc::kExpReturn)
                {
                    ++escrowReturned; returned.insert(id);
                    if (HolderPutBack(id, r) != 0) gone.push_back(id);
                }
            }
            else
            {
                const unsigned int age = coopgive::OwnerPendAgeMs(1, r.since, r.here);
                const unsigned int win = coopgive::OwnerPendWindowMs(1, kBPendTimeoutMs, coopgive::kOwnerGiveStandMs);
                if (coopesc::ExpireAction(1, r.cfSent, 0, age, 0, win, coopesc::kEscrowQuietMs) == coopesc::kExpStand) { ++giveStood; gone.push_back(id); }
            }
        }
        for (size_t i = 0; i < gone.size(); ++i) rows.erase(gone[i]);
    }
    void HolderLeaves()
    {   /* "this game leaving the session returns it to the owner - a duplicate rather than a loss (D6)" */
        for (std::map<unsigned int, BRow>::iterator it = rows.begin(); it != rows.end(); ++it)
            if (it->second.dir == kBTake && it->second.kept != 0) { ++escrowReturned; returned.insert(it->first); ++box; hKeptBack.insert(it->first); }
        rows.clear();
    }

    /* ---- the taker ---- */
    void TakerStart(const BGesture& g)
    {
        if (up == 0) { ++refusedStart; return; }   /* refused before anything moves (2026-12-08: "the other game is loading") */
        if (coopshow::ShowWanted(0, 0, 0, 0) != 1) selfCheck = 1;   /* a plain move shows at once */
        const unsigned int id = nextId++;
        BPend p; p.dir = g.dir; p.sentAt = now; p.escrowAlive = 0; p.place = g.place; p.spill = g.spill;
        if (g.dir == kBGive)
        {
            if (pack <= 0) return;
            --pack; p.escrowAlive = 1;   /* our item is taken out of our pack into escrow at the move */
        }
        pend[id] = p;
        Send(kBReq, 1, id, g.accept, g.dir);
    }
    int TakerAdd(int place, int spill) const
    {
        const int allowed = gzpacktake::SpillAllowed(1, 0, spill);
        return gzpacktake::AddPlaced(gzpacktake::AddEnd(0, place, allowed, spill != 0 ? 1 : 0));
    }
    void TakerAnswer(unsigned int id, int placed)
    {
        const int ans = mutYesWithoutAdd != 0 ? 1 : gzpacktake::PlacedAnswer(placed);
        const int handed = Send(kBPlaced, 1, id, ans, kBTake);
        tl.Note(id, ans, handed, gen, now);
    }
    void TakerTakeSettle(unsigned int id, int place, int spill)
    {
        const int placed = TakerAdd(place, spill);
        const int act = coopshow::SettleAction(coopshow::kShowTakeItem, 1, placed, 0);
        if ((act == coopshow::kStDestroy ? gzpacktake::kSaDestroyHeld : gzpacktake::kSaPutBack) != gzpacktake::SettleAfterAdd(placed)) selfCheck = 1;
        if (placed != 0) { ++pack; tPlaced.insert(id); }
        TakerAnswer(id, placed);
    }
    void TakerConfirm(const BMsg& m)
    {
        std::map<unsigned int, BPend>::iterator it = pend.find(m.id);
        if (it != pend.end())
        {
            BPend& p = it->second;
            if (p.dir == kBTake)
            {
                if (m.val != 0) TakerTakeSettle(m.id, p.place, p.spill);
                else if (coopshow::SettleAction(coopshow::kShowTakeItem, 0, 0, 0) != coopshow::kStBack) selfCheck = 1;   /* the shown copy goes back */
            }
            else
            {
                const int act = coopshow::SettleAction(coopshow::kShowGive, m.val, 1, 0);
                if (act == coopshow::kStDestroy) { p.escrowAlive = 0; Send(kBPlaced, 1, m.id, coopgive::kPlacedGiveDone, kBGive); }
                else if (act == coopshow::kStBack && coopshow::GiveBackAction(1, 0) == coopshow::kGbCell) { ++pack; p.escrowAlive = 0; }
                else selfCheck = 1;
            }
            pend.erase(it);
            return;
        }
        std::map<unsigned int, BLapsed>::iterator lt = lapsed.find(m.id);
        if (lt == lapsed.end()) return;
        BLapsed& lp = lt->second;
        if (lp.dir == kBTake)
        {   /* the owner holds it in escrow for our answer */
            if (coopesc::LateTakeAction(m.val, 0, 0, 0) == coopesc::kLtPlace) { ++lateTakePlaced; TakerTakeSettle(m.id, lp.place, lp.spill); }
            lapsed.erase(lt);
            return;
        }
        if (lp.revokedAtLapse != 0)
        {   /* our item is back here; a late yes proves the owner's row exists now - the REVOKE goes again */
            if (coopgive::LateYesReRevoke(1, m.val) != 0) { ++reRevoke; TakerRevoke(m.id); }
            return;
        }
        if (coopgive::LateConfirmAction(m.val, 0, 1, 0) == coopgive::kLateGiveRemove) { --pack; ++lateGiveRemoved; tLateRemoved.insert(m.id); }
        lapsed.erase(lt);
    }
    void TakerRevoke(unsigned int id)
    {
        if (Send(kBRevoke, 1, id, 0, kBGive) == 0) { BRevokeKeep k; k.upMs = 0; k.lastTry = now; revokeKeep[id] = k; }   /* ItRevokeListNote */
    }
    void TakerTick(unsigned int dt)
    {
        std::vector<unsigned int> gone;
        for (std::map<unsigned int, BPend>::iterator it = pend.begin(); it != pend.end(); ++it)
        {
            BPend& p = it->second;
            if (now - p.sentAt < kBPendTimeoutMs) continue;
            BLapsed lp; lp.dir = p.dir; lp.revokedAtLapse = 0; lp.place = p.place; lp.spill = p.spill;
            if (p.dir == kBTake)
            {
                if (coopshow::SettleOutcome(0, 0, 1, 0, 0) != coopshow::kSoLapsed || coopshow::SettleAction(coopshow::kShowTakeItem, 0, 0, 0) != coopshow::kStBack)
                    selfCheck = 1;
            }
            else
            {
                if (coopshow::SettleAction(coopshow::kShowGive, 0, 0, 0) != coopshow::kStBack) selfCheck = 1;
                ++pack; p.escrowAlive = 0; tGaveBack.insert(it->first);   /* our item is back in our pack */
                lp.revokedAtLapse = coopgive::LapseRevoke(1, 0, 0, 0, 1);
            }
            lapsed[it->first] = lp;
            gone.push_back(it->first);
        }
        for (size_t i = 0; i < gone.size(); ++i)
        {
            pend.erase(gone[i]);
            if (lapsed[gone[i]].revokedAtLapse != 0) TakerRevoke(gone[i]);
        }
        /* the REVOKEs that could not be handed over: tried every second, kept while the holder is reachable */
        std::vector<unsigned int> rdone;
        for (std::map<unsigned int, BRevokeKeep>::iterator it = revokeKeep.begin(); it != revokeKeep.end(); ++it)
        {
            BRevokeKeep& k = it->second;
            k.upMs = coopesc::QuietStep(k.upMs, dt, up, coopesc::kQuietDtCapMs);
            if (now - k.lastTry < coopgive::kRevokeRetryMs) continue;
            k.lastTry = now;
            const int s = (up != 0) ? Send(kBRevoke, 1, it->first, 0, kBGive) : 0;
            const int act = coopgive::RevokeRetryAction(s, k.upMs, coopgive::kRevokeKeepMs);
            if (act == coopgive::kRvGiveUp) ++revokeGaveUp;
            if (act != coopgive::kRvKeep) rdone.push_back(it->first);
        }
        for (size_t i = 0; i < rdone.size(); ++i) revokeKeep.erase(rdone[i]);
        /* the PLACED answers not known delivered: re-sent after a link-up, dropped after 30 s on a link that stayed up */
        if (up != 0 && now - upSince >= coopesc::kTakerResendDelayMs)
            for (int i = 0; i < coopesc::kTakerCap; ++i)
                if (tl.Due(i, gen, 1) != 0 && Send(kBPlaced, 1, tl.e[i].id, tl.e[i].ok, kBTake) != 0) tl.MarkSent(i, gen, now);
        for (int i = 0; i < coopesc::kTakerCap; ++i) tl.PruneAt(i, gen, up, now, coopesc::kTakerSettleMs);
    }
    void TakerQuits()
    {   /* the taker's game is gone: its lists with it (this bench never quits with a give escrow alive) */
        quit = 1;
        LinkDown();
        for (std::map<unsigned int, BPend>::iterator it = pend.begin(); it != pend.end(); ++it) if (it->second.escrowAlive != 0) selfCheck = 1;
        pend.clear(); lapsed.clear(); tl.Clear(); revokeKeep.clear();
    }

    /* ---- one run ---- */
    void Deliver()
    {
        for (;;)
        {
            int best = -1;
            for (size_t i = 0; i < wire.size(); ++i)
                if (wire[i].at <= now && (best < 0 || wire[i].at < wire[best].at || (wire[i].at == wire[best].at && wire[i].seq < wire[best].seq))) best = (int)i;
            if (best < 0) return;
            const BMsg m = wire[best];
            wire.erase(wire.begin() + best);
            if (m.toHolder != 0)
            {
                if (m.kind == kBReq) HolderRequest(m);
                else if (m.kind == kBPlaced) HolderPlaced(m);
                else if (m.kind == kBRevoke) HolderRevoke(m);
            }
            else TakerConfirm(m);
        }
    }
    Bench& Run()
    {
        size_t next = 0;
        std::vector<BGesture> gs = sc.g;
        for (size_t a = 1; a < gs.size(); ++a)   /* in time order, stable */
            for (size_t b = a; b > 0 && gs[b].at < gs[b - 1].at; --b) { BGesture t = gs[b]; gs[b] = gs[b - 1]; gs[b - 1] = t; }
        for (now = 0; now <= sc.endMs; now += kBTick)
        {
            const int w = WantUp();
            if (w != 0 && up == 0) LinkUp();
            else if (w == 0 && up != 0) LinkDown();
            Deliver();
            while (next < gs.size() && gs[next].at <= now) TakerStart(gs[next++]);
            TakerTick(kBTick);
            HolderTick(kBTick);
            if (sc.takerQuitAt != 0 && now == sc.takerQuitAt) TakerQuits();
            if (sc.holderLeaveAt != 0 && now == sc.holderLeaveAt) HolderLeaves();
            const int t = Total();
            if (t < minTotal) minTotal = t;
        }
        return *this;
    }
};

/* the checks every scenario shares; dupTake / dupGive: the duplicates this scenario expects */
void BenchCheck(const char* name, Bench& b, int dupTake, int dupGive)
{
    const std::string n = std::string("lotb ") + name + ": ";
    if (b.selfCheck != 0) Fail(n + "the bench disagrees with a header it reads (a decision outside its range)");
    if (b.minTotal < b.initial) Fail(n + "an item was LOST: the total fell to " + I(b.minTotal) + " from " + I(b.initial));
    int untroubled = 0;
    const int dg = b.DupGive(&untroubled), dt = b.DupTake();
    if (b.Total() != b.initial + dt + dg) Fail(n + "the end total " + I(b.Total()) + " is not the start " + I(b.initial) + " plus the named duplicates");
    if (dt != dupTake) Fail(n + I(dt) + " TAKE duplicate(s), " + I(dupTake) + " expected");
    if (dg != dupGive) Fail(n + I(dg) + " GIVE duplicate(s), " + I(dupGive) + " expected");
    if (untroubled != 0) Fail(n + "a GIVE duplicate with none of its messages lost, late or cut");
    if (!b.rows.empty() || !b.pend.empty()) Fail(n + "a row is still open at the end (" + I((int)b.rows.size()) + " holder, " + I((int)b.pend.size()) + " taker)");
}

/* a small fixed-seed generator (the same sequence on every build) */
struct BLcg
{
    unsigned int x;
    explicit BLcg(unsigned int seed) : x(seed * 2654435761u + 12345u) {}
    int N(int k) { x = x * 1103515245u + 12345u; return (int)((x >> 8) % (unsigned int)k); }
};

}   /* namespace */

/* no fault: three takes and two gives - each side ends with exactly what moved */
void t_lotb_bench_clean()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake)); s.g.push_back(Gest(1200, kBTake)); s.g.push_back(Gest(1400, kBGive));
    s.g.push_back(Gest(2000, kBTake)); s.g.push_back(Gest(2200, kBGive));
    Bench b(s);
    b.Run();
    BenchCheck("clean", b, 0, 0);
    if (b.box != 9 || b.pack != 11) Fail("lotb clean: three takes and two gives did not move one item net (box " + I(b.box) + ", pack " + I(b.pack) + ")");
    if (b.escrowed != 0 || b.placedDup != 0 || b.giveStood != 0) Fail("lotb clean: a clean run used the escrow, a duplicate answer or a stand");
}
/* a lost CONFIRM: the taker lapses (nothing placed), the holder escrows and hands it back after 5 quiet minutes - no copy, no loss */
void t_lotb_bench_confirm_lost()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake));
    s.f.push_back(Flt(kBConfirm, 1, kBFDrop, 2000));
    Bench b(s);
    b.Run();
    BenchCheck("confirm lost", b, 0, 0);
    if (b.escrowed != 1 || b.escrowReturned != 1 || b.box != 10 || b.pack != 10) Fail("lotb confirm lost: the escrow was not held then handed back");
}
/* a CONFIRM 15 s late: the taker's own 10 s lapsed; the late yes is placed (LateTakeAction) and settles the holder's escrow */
void t_lotb_bench_confirm_late()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake));
    s.f.push_back(Flt(kBConfirm, 1, kBFDelay, 15000));
    Bench b(s);
    b.Run();
    BenchCheck("confirm late", b, 0, 0);
    if (b.lateTakePlaced != 1 || b.escrowed != 1 || b.escrowReturned != 0 || b.box != 9 || b.pack != 11) Fail("lotb confirm late: the late yes did not complete the take");
}
/* a PLACED lost with a link drop: re-sent at the link-up, it settles the holder's row - the escrow never goes back */
void t_lotb_bench_placed_lost()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake));
    s.f.push_back(Flt(kBPlaced, 1, kBFDrop, 2000));
    Bench b(s);
    b.Run();
    BenchCheck("placed lost", b, 0, 0);
    if (b.escrowReturned != 0 || b.box != 9 || b.pack != 11 || b.sent[kBPlaced] < 2) Fail("lotb placed lost: the re-sent PLACED did not settle the take");
}
/* a PLACED delivered twice (the re-send road): the second is a known duplicate, nothing moves */
void t_lotb_bench_placed_twice()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake));
    s.f.push_back(Flt(kBPlaced, 1, kBFDup, 3000));
    Bench b(s);
    b.Run();
    BenchCheck("placed twice", b, 0, 0);
    if (b.placedDup != 1 || b.box != 9 || b.pack != 11) Fail("lotb placed twice: the second PLACED was not counted a duplicate");
}
/* the add fails: a full pack (no spill), a full pack the wearer takes, a fault - only placed adds count, the rest go back */
void t_lotb_bench_add_fails()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake, 0, 0)); s.g.push_back(Gest(1500, kBTake, 0, 1)); s.g.push_back(Gest(2000, kBTake, -1, 0));
    Bench b(s);
    b.Run();
    BenchCheck("add fails", b, 0, 0);
    if (b.box != 9 || b.pack != 11) Fail("lotb add fails: only the wearer's spill is placed; the full pack and the fault go back");
}
/* a refused put-back: three refusals put the item at the holder's feet (RefusalAction); two, and the third try takes it */
void t_lotb_bench_putback_refused()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake, 0, 0));
    s.putBackRefusals = 3;
    Bench b(s);
    b.Run();
    BenchCheck("put-back refused x3", b, 0, 0);
    if (b.hGround != 1 || b.groundPuts != 1 || b.box != 9 || b.pack != 10) Fail("lotb put-back refused x3: not on the ground at the holder's feet");
    BScenario s2 = s;
    s2.putBackRefusals = 2;
    Bench b2(s2);
    b2.Run();
    BenchCheck("put-back refused x2", b2, 0, 0);
    if (b2.hGround != 0 || b2.box != 10) Fail("lotb put-back refused x2: the third try did not put it back in the box");
}
/* a GIVE whose CONFIRM is lost: the giver takes it back at 10 s and REVOKEs; the holder removes what it built */
void t_lotb_bench_give_confirm_lost()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBGive));
    s.f.push_back(Flt(kBConfirm, 1, kBFDrop, 2000));
    Bench b(s);
    b.Run();
    BenchCheck("give confirm lost", b, 0, 0);
    if (b.box != 10 || b.pack != 10 || b.giveStood != 0) Fail("lotb give confirm lost: the REVOKE did not undo the holder's copy");
}
/* a GIVE whose REQUEST is 15 s late: the REVOKE arrives first (unknown), the late yes sends it again, the copy goes */
void t_lotb_bench_give_request_late()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBGive));
    s.f.push_back(Flt(kBReq, 1, kBFDelay, 15000));
    Bench b(s);
    b.Run();
    BenchCheck("give request late", b, 0, 0);
    if (b.revokeUnknown != 1 || b.reRevoke != 1 || b.box != 10 || b.pack != 10) Fail("lotb give request late: the second REVOKE did not undo the late copy");
}
/* a link down for 200 s just after two moves: nothing reaches the holder, the give comes back, nothing is lost */
void t_lotb_bench_long_drop()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake)); s.g.push_back(Gest(1000, kBGive));
    s.down.push_back(Win(1100, 200000));
    Bench b(s);
    b.Run();
    BenchCheck("long drop", b, 0, 0);
    if (b.box != 10 || b.pack != 10) Fail("lotb long drop: an item moved across a dead link");
    BScenario s2;
    s2.g.push_back(Gest(5000, kBTake));
    s2.down.push_back(Win(4000, 9000));
    Bench b2(s2);
    b2.Run();
    if (b2.refusedStart != 1 || b2.box != 10 || b2.pack != 10) Fail("lotb long drop: a move on a down link was not refused before anything moved");
}
/* the ten meat of 2026-12-08: ten takes all placed - ten arrive; three adds failing - seven arrive, three back in the box */
void t_lotb_bench_ten_meat()
{
    BScenario s;
    s.box = 10; s.pack = 0;
    for (int k = 0; k < 10; ++k) s.g.push_back(Gest(1000 + 100 * (unsigned int)k, kBTake));
    Bench b(s);
    b.Run();
    BenchCheck("ten meat", b, 0, 0);
    if (b.pack != 10 || b.box != 0) Fail("lotb ten meat: ten takes did not bring ten");
    BScenario s3 = s;
    for (int k = 7; k < 10; ++k) s3.g[k].place = 0;
    Bench b3(s3);
    b3.Run();
    BenchCheck("ten meat, three adds fail", b3, 0, 0);
    if (b3.pack != 7 || b3.box != 3) Fail("lotb ten meat: three failed adds did not go back to the box (pack " + I(b3.pack) + ", box " + I(b3.box) + ")");
}
/* the bench sees the 2026-12-08 defect: a "yes" sent whatever the add did - the total falls by the three failed adds */
void t_lotb_bench_sees_the_defect()
{
    BScenario s;
    s.box = 10; s.pack = 0;
    for (int k = 0; k < 10; ++k) s.g.push_back(Gest(1000 + 100 * (unsigned int)k, kBTake, k < 7 ? 1 : 0));
    Bench b(s, 1);
    b.Run();
    if (b.minTotal != b.initial - 3 || b.pack != 7 || b.box != 0) Fail("lotb defect: the bench did not see the three meat lost by a yes without an add");
}
/* D6 (decided 2026-12-08): the taker placed, its PLACED was lost, its game quit; the holder leaves - the escrow goes back:
   one duplicate, counted (escrow handed back), never a loss */
void t_lotb_bench_d6_double_not_loss()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBTake));
    s.f.push_back(Flt(kBPlaced, 1, kBFDrop, 600000));
    s.takerQuitAt = 1500;
    s.holderLeaveAt = 60000;
    Bench b(s);
    b.Run();
    BenchCheck("D6", b, 1, 0);
    if (b.escrowReturned != 1 || b.box != 10 || b.pack != 11) Fail("lotb D6: the escrow was not handed back (a double, counted)");
}
/* KNOWN (found by this bench, 2026-12-08, model): a GIVE whose CONFIRM and then whose REVOKE are both lost to link drops. The
   REVOKE was handed to the link, so it is not kept for a re-send (items.cpp keeps only a REVOKE it could NOT hand over); the
   holder's row stands after 20 s and the item is on both games - a double, and no counter on either game names it. Expected
   here as it is today: when that road is fixed this test goes red and is changed to 0. */
void t_lotb_bench_known_revoke_lost()
{
    BScenario s;
    s.g.push_back(Gest(1000, kBGive));
    s.f.push_back(Flt(kBConfirm, 1, kBFDrop, 2000));
    s.f.push_back(Flt(kBRevoke, 1, kBFDrop, 2000));
    Bench b(s);
    b.Run();
    BenchCheck("known: revoke lost", b, 0, 1);
    if (b.giveStood != 1 || b.revokeUnknown != 0 || b.revokeGaveUp != 0) Fail("lotb known revoke lost: the road changed - look again and update the registry");
}
/* the sweep: fixed seeds, random gestures and faults. Gentle (delays under the 30 s a PLACED is kept): never a loss, never a
   TAKE duplicate, a GIVE duplicate only where its messages were disturbed. Hard (delays up to 400 s, longer than every window):
   still never a loss; a TAKE duplicate only with an escrow handed back (the counted D6 road). */
void t_lotb_bench_sweep()
{
    for (int hard = 0; hard < 2; ++hard)
    {
        const int runs = hard ? 150 : 300, maxFaults = hard ? 8 : 4, maxDelayS = hard ? 400 : 25;
        int bad = 0;
        for (int seed = 1; seed <= runs && bad < 5; ++seed)
        {
            BLcg r((unsigned int)seed + (hard ? 100000u : 0u));
            BScenario s;
            s.box = 20; s.pack = 20; s.endMs = hard ? 1500000 : 900000;
            const int ng = 1 + r.N(6);
            static const int places[6] = { 1, 1, 1, 2, 0, -1 };
            for (int i = 0; i < ng; ++i)
            {
                const unsigned int at = 1000 + (unsigned int)r.N(300) * 100;
                const int dir = r.N(2), place = places[r.N(6)], spill = r.N(2), accept = r.N(5) == 0 ? 0 : 1;
                s.g.push_back(Gest(at, dir, place, spill, accept));
            }
            const int nf = r.N(maxFaults);
            for (int i = 0; i < nf; ++i)
            {
                const int kind = 1 + r.N(4);
                int what = 1 + r.N(3);
                if (what == kBFDup && (kind == kBReq || kind == kBConfirm)) what = kBFDelay;   /* only the re-send roads repeat */
                const unsigned int ms = (what == kBFDrop) ? 2000u : 1000u * (unsigned int)(1 + r.N(maxDelayS));
                s.f.push_back(Flt(kind, 1 + r.N(4), what, ms));
            }
            if (r.N(3) == 0) { const unsigned int a = 1000 + (unsigned int)r.N(600) * 100; s.down.push_back(Win(a, a + 1000u * (unsigned int)(1 + r.N(120)))); }
            s.putBackRefusals = r.N(5);
            Bench b(s);
            b.Run();
            int untroubled = 0;
            const int dg = b.DupGive(&untroubled), dt = b.DupTake();
            std::string why;
            if (b.selfCheck != 0) why = "a header decision out of range";
            else if (b.minTotal < b.initial) why = "an item LOST (total " + I(b.minTotal) + " from " + I(b.initial) + ")";
            else if (b.Total() != b.initial + dt + dg) why = "the end total is not the start plus the named duplicates";
            else if (!b.rows.empty() || !b.pend.empty()) why = "a row still open at the end";
            else if (untroubled != 0) why = "a GIVE duplicate with no message of it disturbed";
            else if (hard == 0 && dt != 0) why = "a TAKE duplicate with every delay under the windows";
            else if (dt > b.escrowReturned) why = "a TAKE duplicate without an escrow handed back";
            if (!why.empty()) { ++bad; Fail(std::string("lotb sweep ") + (hard ? "hard" : "gentle") + " seed " + I(seed) + ": " + why); }
        }
    }
}

/* ======== cause-sac (G21, 2026-12-08, src/common/givecount.h): THE PACK DUMP ========
   Five single meat taken into Rin's worn pack (the bench above carries them), then, with no click, Kenshi's own storing moves them back
   into the friend's food box: 606 filed in an empty square, 607 to 609 merged onto it by the engine's addItem (the record's stack holds
   4), 610 in a square of its own. The model below is this file's reading of items.cpp's drain (the pointer pairing, the T-932 let-go,
   the net, the s_giveOurs count) and of ItCrossTransfer / ItShowStart / ApplyItemConfirm for a whole-object give - a model, said as
   such. mode 0: the drain as fixed; mode 1: the drain of 2026-12-08 (asked = the REMOVE's count, the whole object into escrow). */
namespace {

struct DCh { int side; unsigned long long obj, rel; int op, quantity, qtyBefore, inPack; };
DCh Dc(int side, unsigned long long obj, int op, int quantity, int qtyBefore, unsigned long long rel, int inPack)
{
    DCh c; c.side = side; c.obj = obj; c.rel = rel; c.op = op; c.quantity = quantity; c.qtyBefore = qtyBefore; c.inPack = inPack; return c;
}
struct DumpOut { int ourLeft, boxGot, gives, refused, netTook, letGo, lost; std::vector<int> asked; };

/* hasCur, curType, isJob, isOwn, targetsDest: the giver's current goal as ItCrossTransfer reads it (givecount::NoGestureGive). lost: the
   units every REMOVE of ours took out of the giver this pass. */
DumpOut RunDump(const std::vector<DCh>& c, int mode, int hasCur, int curType, int isJob, int isOwn, int targetsDest)
{
    DumpOut o; o.ourLeft = 0; o.boxGot = 0; o.gives = 0; o.refused = 0; o.netTook = 0; o.letGo = 0; o.lost = 0;
    const int n = (int)c.size();
    /* the net (ItRcNetPass): one group of the record; a pack's changes are never the net's */
    std::vector<rcgive::NetChange> nc;
    for (int i = 0; i < n; ++i)
    {
        rcgive::NetChange x; x.side = c[i].side; x.container = c[i].side; x.obj = c[i].obj; x.rel = c[i].rel; x.op = c[i].op;
        x.quantity = c[i].quantity; x.qtyBefore = c[i].qtyBefore; x.inPack = c[i].inPack;
        nc.push_back(x);
    }
    rcgive::NetPlan pl;
    std::vector<int> part(n > 0 ? n : 1, -1);
    if (n > 0 && (rcgive::NetDecide(&nc[0], n, 32, &pl) == rcgive::kNetPair || rcgive::NetSplitGive(&nc[0], n, 32, &part[0]) >= 2)) o.netTook = 1;
    /* the pointer pairing: a REMOVE of ours and a later ADD of theirs carrying the same object */
    std::vector<int> pair(n, -1), used(n, 0);
    for (int i = 0; i < n; ++i)
    {
        if (c[i].op != 1 || c[i].side != rcgive::kSideOurs) continue;
        for (int j = i + 1; j < n; ++j)
            if (used[j] == 0 && c[j].op == 0 && c[j].obj == c[i].obj && c[j].side == rcgive::kSideTheirs) { pair[i] = j; used[j] = 1; break; }
    }
    /* the units the giver loses: every REMOVE of ours */
    for (int i = 0; i < n; ++i) if (c[i].side == rcgive::kSideOurs && c[i].op == 1) o.lost += c[i].quantity;
    for (int i = 0; i < n; ++i)
    {
        if (pair[i] < 0) continue;
        /* the s_giveOurs count, and the let-go's own count (never in a pack) */
        int oursMerged = 0, others = 0;
        for (int k = 0; k < n; ++k)
        {
            if (c[k].op != 2 || c[k].obj != c[i].obj || c[k].side != rcgive::kSideTheirs) continue;
            for (int k2 = 0; k2 < n; ++k2)
            {
                if (k2 == i || c[k2].side != rcgive::kSideOurs || pair[k2] >= 0) continue;
                if (rcgive::LetGoOtherRise(c[k].op, 1, c[k].rel, c[i].obj, c[k2].op, c[k2].obj, c[k2].rel) == 0) continue;
                oursMerged += givecount::RiseUnits(c[k].quantity, c[k].qtyBefore, rcgive::NetLoss(c[k2].op, c[k2].quantity, c[k2].qtyBefore));
                ++others;
                break;
            }
        }
        if (c[i].inPack == 0 && rcgive::GiveLetGoForOthers(1, 1, others) != 0) { ++o.letGo; continue; }   /* the net's (not modelled here) */
        /* the put-back object's count: its last count in their box */
        int live = 0;
        for (int k = 0; k < n; ++k) if (c[k].obj == c[i].obj && c[k].side == rcgive::kSideTheirs && (c[k].op == 0 || c[k].op == 2)) live = c[k].quantity;
        if (mode == 0)
        {
            const int v = givecount::NoGestureGive(1, 1, hasCur, curType, isJob, isOwn, targetsDest);
            if (v == givecount::kNgRefuse) { ++o.refused; o.ourLeft += live; continue; }   /* the put-back stands: all of it back with the giver */
        }
        const int asked = (mode == 0) ? givecount::UnitsAtSend(c[i].quantity, live, oursMerged, 0) : c[i].quantity;
        const int whole = (mode == 0) ? givecount::EscrowWhole(live, asked) : 1;
        ++o.gives;
        o.asked.push_back(asked);
        o.boxGot += asked;                       /* the friend's game builds the asked units */
        o.ourLeft += (whole != 0) ? 0 : live - asked;   /* whole: the escrow is destroyed; else a yes takes exactly the asked units */
    }
    return o;
}
/* the ring of 197.78: 606 filed, 607 to 609 merged onto it (rises tied to them), 610 filed apart - all out of a worn pack */
std::vector<DCh> Dump197(int countBeforeRead)
{
    std::vector<DCh> c;
    c.push_back(Dc(rcgive::kSideOurs, 606, 1, 1, 0, 0, 1)); c.push_back(Dc(rcgive::kSideTheirs, 606, 0, 1, 0, 0, 0));
    for (int k = 0; k < 3; ++k)
    {
        c.push_back(Dc(rcgive::kSideOurs, 607 + k, 1, 1, 0, 0, 1));
        c.push_back(Dc(rcgive::kSideTheirs, 606, 2, 2 + k, countBeforeRead != 0 ? 1 + k : 0, 607 + k, 0));
    }
    c.push_back(Dc(rcgive::kSideOurs, 610, 1, 1, 0, 0, 1)); c.push_back(Dc(rcgive::kSideTheirs, 610, 0, 1, 0, 0, 0));
    return c;
}

}   /* namespace */

/* the pure rules */
void t_lotb_givecount_rules()
{
    using namespace givecount;
    if (RiseUnits(4, 3, 1) != 1 || RiseUnits(4, 0, 1) != 1 || RiseUnits(4, 0, -1) != 0 || RiseUnits(2, 2, 0) != 0) Fail("G21 rules: a rise's units");
    if (UnitsAtSend(1, 4, 3, 0) != 4) Fail("G21 rules: asked 1, held 4, three of ours merged in - the give asks 4 (the 2026-12-08 meat)");
    if (UnitsAtSend(1, 4, 3, 1) != 1) Fail("G21 rules: a stack of theirs folded in - the merge rest road asks only our carried units");
    if (UnitsAtSend(1, 4, 2, 0) != 1 || UnitsAtSend(1, 4, 0, 0) != 1) Fail("G21 rules: a count the merges do not explain is never asked");
    if (UnitsAtSend(3, 3, 0, 0) != 3 || UnitsAtSend(3, 0, 2, 0) != 3 || UnitsAtSend(2, 1, 0, 0) != 2) Fail("G21 rules: an equal or unread count keeps the asked units");
    if (EscrowWhole(4, 1) != 0 || EscrowWhole(1, 4) != 0 || EscrowWhole(4, 4) != 1 || EscrowWhole(0, 4) != 1)
        Fail("G21 rules: only an object holding exactly the asked units goes whole into the escrow (an unread count: today's road)");
    if (IsStoreTask(242) != 1 || IsStoreTask(26) != 0 || IsStoreTask(0) != 0) Fail("G21 rules: 242 'Se debarrasse de ressources' is the storing goal");
    if (NoGestureGive(0, 1, 0, 0, 0, 0, 0) != kNgNotJudged || NoGestureGive(1, 0, 0, 0, 0, 0, 0) != kNgNotJudged)
        Fail("G21 rules: a click, a held drag or a box's give is not judged here");
    if (NoGestureGive(1, 1, 1, 26, 0, 0, 1) != kNgTarget) Fail("G21 rules: 'Pille(26)->bld 882' (197.78) explains a give into box 882");
    if (NoGestureGive(1, 1, 1, 242, 0, 0, 0) != kNgStore) Fail("G21 rules: 'Se debarrasse de ressources(242)' orphan (189.039) explains a storing give");
    if (NoGestureGive(1, 1, 1, 87, 0, 0, 0) != kNgStore) Fail("G21 rules: 'Utilise machine(87)' orphan (Clank at the mine) explains a worker carrying its output to a storage");
    if (NoGestureGive(1, 1, 1, 87, 1, 0, 0) != kNgJob || NoGestureGive(1, 1, 1, 87, 0, 1, 0) != kNgOwn) Fail("G21 rules: a held job, an own goal explain it");
    if (NoGestureGive(1, 1, 0, 0, 0, 0, 0) != kNgRefuse || NoGestureGive(1, 1, 1, 29, 0, 0, 0) != kNgRefuse || NoGestureGive(1, 1, 1, 26, 0, 0, 0) != kNgRefuse)
        Fail("G21 rules: no goal, a move order, a loot order on another container - refused");
    if (RefuseRepublish(4, 1, 1) != 1 || RefuseRepublish(1, 1, 0) != 1 || RefuseRepublish(1, 1, 1) != 0) Fail("G21 rules: the giver's square is said again only when it changed");
    if (SayNth(1) != 1 || SayNth(40) != 1 || SayNth(41) != 0 || SayNth(200) != 1) Fail("G21 rules: the line cap");
}
/* THE EXACT SCENARIO, on the two-game bench: five single takes into the pack (the bench), then the dump of 197.78 */
void t_lotb_pack_dump_merge()
{
    BScenario s;
    s.box = 5; s.pack = 0;
    for (int k = 0; k < 5; ++k) s.g.push_back(Gest(1000 + 100 * (unsigned int)k, kBTake));
    Bench b(s);
    b.Run();
    BenchCheck("pack dump: the five takes", b, 0, 0);
    if (b.pack != 5 || b.box != 0) { Fail("G21 pack dump: the five takes did not bring five (pack " + I(b.pack) + ")"); return; }
    const int before = b.pack + b.box;
    /* the dump: the net does not take a pack's changes, the let-go never runs in a pack - the pointer road fires (as in the log) */
    const std::vector<DCh> c = Dump197(1);
    const DumpOut f = RunDump(c, 0, 1, 26, 0, 0, 1);   /* Rin's goal: Pille(26) on that very box */
    if (f.netTook != 0 || f.letGo != 0 || f.gives != 2) Fail("G21 pack dump: the road is not the log's (two pointer gives, no net, no let-go)");
    if (f.asked.size() != 2 || f.asked[0] != 4 || f.asked[1] != 1) Fail("G21 pack dump: the merged stack's give does not ask its 4 units");
    if (f.lost != before || f.ourLeft + f.boxGot != before) Fail("G21 pack dump: the total is not conserved (" + I(f.ourLeft + f.boxGot) + " of " + I(before) + ")");
    if (f.boxGot != 5 || f.ourLeft != 0) Fail("G21 pack dump: the box did not get the five units");
    /* the 2026-12-08 drain: asked 1 and 1, escrows 4 and 1 destroyed - the bench must see three lost */
    const DumpOut m = RunDump(c, 1, 1, 26, 0, 0, 1);
    if (m.boxGot != 2 || m.ourLeft != 0 || before - (m.ourLeft + m.boxGot) != 3) Fail("G21 pack dump: the model does not see the three meat lost on 2026-12-08");
    /* the rises carry no count before them: their units come from the merged objects' own losses - the same */
    const DumpOut r = RunDump(Dump197(0), 0, 1, 26, 0, 0, 1);
    if (r.ourLeft + r.boxGot != before) Fail("G21 pack dump: rises with no count before them lose units");
    /* the merges not tied to our objects at all: the give asks 1, the object stays and a yes takes exactly 1 - conserved */
    std::vector<DCh> u = Dump197(1);
    for (size_t i = 0; i < u.size(); ++i) if (u[i].op == 2) u[i].rel = 0;
    const DumpOut uo = RunDump(u, 0, 1, 26, 0, 0, 1);
    if (uo.ourLeft + uo.boxGot != before || uo.ourLeft != 3) Fail("G21 pack dump: untied merges - the escrow was not kept to the asked units");
    /* no goal explains it: refused, everything stays with the giver */
    const DumpOut z = RunDump(c, 0, 0, 0, 0, 0, 0);
    if (z.refused != 2 || z.gives != 0 || z.ourLeft != before || z.boxGot != 0) Fail("G21 pack dump: a give with no gesture and no goal was not refused whole");
}
/* the second incident (218 to 220.6): two takes, 663 merged onto 662 by addItem, one give - 2 units must reach the box */
void t_lotb_pack_dump_second()
{
    std::vector<DCh> c;
    c.push_back(Dc(rcgive::kSideOurs, 662, 1, 1, 0, 0, 1)); c.push_back(Dc(rcgive::kSideTheirs, 662, 0, 1, 0, 0, 0));
    c.push_back(Dc(rcgive::kSideOurs, 663, 1, 1, 0, 0, 1)); c.push_back(Dc(rcgive::kSideTheirs, 662, 2, 2, 1, 663, 0));
    const DumpOut f = RunDump(c, 0, 1, 242, 0, 0, 0);
    if (f.gives != 1 || f.boxGot != 2 || f.ourLeft != 0) Fail("G21 second dump: the box did not get both units");
    const DumpOut m = RunDump(c, 1, 1, 242, 0, 0, 0);
    if (m.boxGot != 1 || m.ourLeft != 0) Fail("G21 second dump: the model does not see the one meat lost on 2026-12-08");
}
/* (a) a stack merge inside our own pack is never a give: every change is ours - no net pair, no pointer pair across the line */
void t_lotb_pack_merge_own()
{
    std::vector<DCh> c;
    c.push_back(Dc(rcgive::kSideOurs, 607, 1, 1, 0, 0, 1));
    c.push_back(Dc(rcgive::kSideOurs, 606, 2, 2, 1, 607, 1));
    const DumpOut f = RunDump(c, 0, 0, 0, 0, 0, 0);
    if (f.netTook != 0 || f.gives != 0 || f.refused != 0 || f.boxGot != 0) Fail("G21 own merge: a merge inside our pack became a give");
    rcgive::NetChange nc[2];
    for (int i = 0; i < 2; ++i)
    { nc[i].side = c[i].side; nc[i].container = 0; nc[i].obj = c[i].obj; nc[i].rel = c[i].rel; nc[i].op = c[i].op; nc[i].quantity = c[i].quantity; nc[i].qtyBefore = c[i].qtyBefore; nc[i].inPack = 0; }
    rcgive::NetPlan p;
    if (rcgive::NetDecide(nc, 2, 32, &p) != rcgive::kNetNone) Fail("G21 own merge: the net judged a merge with no change on the other side");
}

/* the rules are the ones items.cpp runs: the drain counts our merged units for every pointer give (a pack's too) and marks its two
   no-click roads; ItCrossTransfer asks UnitsAtSend and judges NoGestureGive; ItShowStart lifts a whole object only by EscrowWhole */
void t_lotb_givecount_wiring()
{
    std::string it = T313ReadFile("../coop-plugin/items.cpp");
    it.erase(std::remove(it.begin(), it.end(), '\r'), it.end());
    if (it.empty()) { Fail("G21 wiring: could not read items.cpp"); return; }
    const size_t ct = it.find("void ItCrossTransfer(int dir, const ItEntry& src");
    const size_t ss = it.find("void ItShowStart(ItPending* p, int dir");
    if (ct == std::string::npos || ss == std::string::npos) { Fail("G21 wiring: ItCrossTransfer / ItShowStart not found"); return; }
    const size_t ctEnd = it.find("\n}\n", ct), ssEnd = it.find("\n}\n", ss);
    const size_t ua = it.find("givecount::UnitsAtSend(src.quantity", ct), ng = it.find("givecount::NoGestureGive(1, fromChar", ct);
    const size_t pq = it.find("if (dir != 0 && giveAsk > 0) p->quantity = giveAsk;", ct);
    const size_t ew = it.find("givecount::EscrowWhole(liveQ, p->quantity)", ss), lift = it.find("void* esc = ItShowLiftPod(srcInv, at, (srcOut != 0) ? 1 : 0);", ss);
    if (ua == std::string::npos || ua > ctEnd || ng == std::string::npos || ng > ctEnd || pq == std::string::npos || pq > ctEnd || pq < ua)
        Fail("G21 wiring: ItCrossTransfer does not ask UnitsAtSend's count or judge a give with no gesture");
    if (ew == std::string::npos || lift == std::string::npos || ew > lift || lift > ssEnd)
        Fail("G21 wiring: ItShowStart lifts a whole object into the escrow without EscrowWhole first");
    const size_t go = it.find("static int s_giveOurs[kRing];"), lg = it.find("static int s_letGo[kRing];");
    if (go == std::string::npos || lg == std::string::npos || go > lg) Fail("G21 wiring: the drain does not count our merged units before the let-go");
    if (it.find("g_ctOursMerged = (s_mine[k] != 0) ? s_giveOurs[k] : 0;") == std::string::npos
        || it.find("g_ctNoGesture = (s_mine[k] != 0 && cur.lever == 0) ? 1 : 0;") == std::string::npos
        || it.find("g_ctNoGesture = (r.net != 0 && r.give != 0) ? 1 : 0;") == std::string::npos)
        Fail("G21 wiring: the pointer pair and the net row do not mark their give as one with no click");
}

}   /* namespace suite */

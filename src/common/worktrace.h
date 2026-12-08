/* worktrace.h - THE WORK AND FOLLOW TRACER (2026-12-08, LOG ONLY): the pure rules behind the [WORKTRACE] lines (spawn.cpp WorkTrace*).
 *
 * WHY. Two reports of 2026-12-08 the log could not explain:
 *   - the host's worker Clank (goal 'Utilise machine(87)' on a mine in 20,31, the zone 20,32 beside it held by the other player) goes
 *     to work while nobody looks at him and walks back and forth when the host looks at him;
 *   - Rin's group ordered to follow the copy of the other player's character loses that order when the host selects Clank.
 * Nothing traced their goal changes, what they carried, where they went to drop it, or what the mod did just before. The tracer
 * writes, for each player-faction character this game runs, every change of its current goal (type and target) while it is "traced",
 * with what it carries, where it stands, who holds both zones, whether it is selected or seen by the camera, and the mod's own
 * events of the last moments (a selection change, a squad leader event, a decision gate, an order or goal list dropped by the mod).
 * It changes nothing in the game.
 *
 * THE RULES (offline-tested, src/coop-test/suite_part_worktrace.cpp):
 *   IsWorkTask   : the goal types of work and storing: 26 Pille (loot a box), 87 Utilise machine, 125 build / repair, 242 Se
 *                  debarrasse de ressources (store resources).
 *   Traced       : a goal change is written when the new or the old goal is a work goal, when the character had a work goal in the
 *                  last kStickyMs (a hauling goal of a type not listed is still seen), or when the new or old goal targets a character
 *                  another game runs (the follow order on a copy).
 *   GateTake     : at most kLinesPerMin lines per character per minute window, and kGlobalPerMin for all; a line not written is
 *                  counted, and the next written line of that character says how many were skipped.
 *   CarryStep    : what a change of the carried units means: picked up, dropped, or GIVEN BACK (it rises again within kBackMs
 *                  after a drop, by no more than the dropped units: the mark of a refused or undone drop).
 *   KeySector    : the zone written in a building's position key ('<record>@<x>,<y>@...').
 *   Ring / Recent: the mod's own events, kept in a small ring with their time; Recent picks those of the last kRecentMs before a
 *                  goal change, for a character (its pointer or its order system) or for anyone (a selection change).
 *
 * PURE: no engine type, no allocation in the ring. C++03 (VS2010 v100).
 */
#ifndef SW_WORKTRACE_H
#define SW_WORKTRACE_H

#include <cstring>

namespace worktrace {

const int kWorkTasks[] = { 26, 87, 125, 242 };
const unsigned int kStickyMs = 600000u;   /* 10 minutes after the last work goal, every goal change of that character is still written */
const int kLinesPerMin = 12;              /* per character, per 60 s window */
const int kGlobalPerMin = 120;            /* all characters together, per 60 s window */
const unsigned int kWindowMs = 60000u;
const unsigned int kBackMs = 6000u;       /* a rise of the carried units this soon after a drop is a give back */
const unsigned int kRecentMs = 400u;      /* the mod's events written with a goal change: those of the last 0.4 s */
const unsigned int kTickMs = 200u;        /* the tracer samples every 0.2 s */
const unsigned int kCarryEveryMs = 2000u; /* the carried units of a traced character are read every 2 s */
const unsigned int kForgetMs = 120000u;   /* a character not seen for 2 minutes is forgotten */

inline int IsWorkTask(int type)
{
    for (int i = 0; i < (int)(sizeof(kWorkTasks) / sizeof(kWorkTasks[0])); ++i)
        if (type > 0 && type == kWorkTasks[i]) return 1;
    return 0;
}

/* everWork: the character had a work goal once (lastWorkMs is then its time). oldCopy / newCopy: the old / new goal targets a character
   another game runs. 1 = write the change. */
inline int Traced(int oldType, int newType, int everWork, unsigned int lastWorkMs, unsigned int nowMs, int oldCopy, int newCopy)
{
    if (IsWorkTask(oldType) != 0 || IsWorkTask(newType) != 0) return 1;
    if (oldCopy != 0 || newCopy != 0) return 1;
    if (everWork != 0 && (unsigned int)(nowMs - lastWorkMs) < kStickyMs) return 1;
    return 0;
}

/* One spacing window. started 0: a fresh gate. skipped: lines not written since the last written one; skippedAll: ever. */
struct Gate { unsigned int winStart; int used; int started; long long skipped; long long skippedAll; };
inline void GateClear(Gate* g) { g->winStart = 0; g->used = 0; g->started = 0; g->skipped = 0; g->skippedAll = 0; }

/* 1 = write (the window's count goes up), 0 = skip (counted). cap: the lines allowed in one window. */
inline int GateTake(Gate* g, unsigned int nowMs, int cap)
{
    if (g->started == 0 || (unsigned int)(nowMs - g->winStart) >= kWindowMs) { g->winStart = nowMs; g->used = 0; g->started = 1; }
    if (g->used >= cap) { ++g->skipped; ++g->skippedAll; return 0; }
    ++g->used;
    return 1;
}
/* the skipped count to write on the line just allowed, and reset */
inline long long GateSkippedTake(Gate* g) { const long long n = g->skipped; g->skipped = 0; return n; }

enum { kCarrySame = 0, kCarryUp = 1, kCarryDown = 2, kCarryBack = 3, kCarryUnread = 4 };
/* before / now: the units carried at the last read and now (-1 = unread). msSinceDown: since the last drop (ignored when downUnits is 0);
   downUnits: the units that drop took. */
inline int CarryStep(int before, int now, unsigned int msSinceDown, int downUnits)
{
    if (before < 0 || now < 0) return kCarryUnread;
    if (now == before) return kCarrySame;
    if (now < before) return kCarryDown;
    if (downUnits > 0 && msSinceDown <= kBackMs && now - before <= downUnits) return kCarryBack;
    return kCarryUp;
}
inline const char* CarryWord(int step)
{
    switch (step)
    {
        case kCarryUp: return "prend";
        case kCarryDown: return "depose";
        case kCarryBack: return "RENDU (remonte juste apres un depot: depot refuse ou annule ?)";
        case kCarryUnread: return "illisible";
        default: return "inchange";
    }
}

/* The zone of a position key '<record>@<x>,<y>@<pos>' (the first '@' field). 1 read, 0 not. */
inline int KeySector(const char* key, int* sx, int* sy)
{
    if (key == 0 || sx == 0 || sy == 0) return 0;
    const char* at = std::strchr(key, '@');
    if (at == 0) return 0;
    const char* p = at + 1;
    int v[2] = { 0, 0 };
    for (int k = 0; k < 2; ++k)
    {
        int neg = 0, digits = 0;
        if (*p == '-') { neg = 1; ++p; }
        while (*p >= '0' && *p <= '9' && digits < 7) { v[k] = v[k] * 10 + (*p - '0'); ++p; ++digits; }
        if (digits == 0) return 0;
        if (neg != 0) v[k] = -v[k];
        if (k == 0) { if (*p != ',') return 0; ++p; }
        else if (*p != '@' && *p != 0) return 0;
    }
    *sx = v[0]; *sy = v[1];
    return 1;
}

/* THE MOD'S OWN EVENTS. who: the character (or its order system) it concerns, 0 = anyone; uid: the mod's uid when known (0 with who 0:
   anyone); arg: a number the line shows (the squad's new leader uid, the first selected uid). */
enum { kEvSelection = 1, kEvLead = 2, kEvGateOn = 3, kEvGateOff = 4, kEvDropOrders = 5, kEvDropGoals = 6, kEvResetOrders = 7,
       kEvDropJobs = 8, kEvKinds = 9 };
inline const char* EvWord(int kind)
{
    switch (kind)
    {
        case kEvSelection: return "selection changee";
        case kEvLead: return "chef d'escouade [LEAD]";
        case kEvGateOn: return "[M2b] SUPPRESSED";
        case kEvGateOff: return "[M2b] RELEASED";
        case kEvDropOrders: return "le mod vide ses ordres (dropAllOrders)";
        case kEvDropGoals: return "le mod vide ses buts (dropGoals)";
        case kEvResetOrders: return "le mod remet ses ordres a zero (resetOrders)";
        case kEvDropJobs: return "le mod vide ses travaux (dropStandingJobs)";
        default: return "?";
    }
}
const int kRingSize = 64;
struct Event { unsigned int ms; int kind; const void* who; unsigned int uid; unsigned int arg; };
struct Ring { Event ev[kRingSize]; unsigned int next; };   /* zero-initialised static: empty */
inline void RingPut(Ring* r, unsigned int ms, int kind, const void* who, unsigned int uid, unsigned int arg)
{
    Event& e = r->ev[r->next % (unsigned int)kRingSize];
    e.ms = ms; e.kind = kind; e.who = who; e.uid = uid; e.arg = arg;
    ++r->next;
}
/* The events of the last kRecentMs before nowMs that concern this character (its pointer c, its order system ts, its uid) or anyone,
   newest first, at most cap, into out. Returns how many. */
inline int Recent(const Ring& r, unsigned int nowMs, const void* c, const void* ts, unsigned int uid, Event* out, int cap)
{
    int n = 0;
    const unsigned int total = r.next < (unsigned int)kRingSize ? r.next : (unsigned int)kRingSize;
    for (unsigned int k = 0; k < total && n < cap; ++k)
    {
        const Event& e = r.ev[(r.next - 1u - k) % (unsigned int)kRingSize];
        if (e.kind <= 0) continue;
        if ((unsigned int)(nowMs - e.ms) > kRecentMs) continue;
        const int mine = (e.who == 0 && e.uid == 0) || (e.who != 0 && (e.who == c || e.who == ts)) || (e.uid != 0 && e.uid == uid);
        if (mine == 0) continue;
        out[n++] = e;
    }
    return n;
}

}   /* namespace worktrace */
#endif

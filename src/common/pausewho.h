/* pausewho.h - guard G22 (2026-12-08): WHO HOLDS THE PAUSE UNDER SLOWEST WINS, SAID IN CHAT. DISPLAY ONLY.
 *
 * THE ASK (the players, 2026-12-08). Under Slowest wins one player's pause stops everybody, and only that player can lift it.
 * Nobody could see who it was: a resume press answered only "The slowest speed picked is used." Now:
 *   - when another player's pause stops the world: "<Name> paused the game." (grey chat, every game in the world);
 *   - a press this world did not use because others hold the pause: "Paused by <Name> - only they can resume."
 *     (two or more: "Paused by A and B - ...", "Paused by A, B and C - ..."); never my own name: when I alone hold it there is
 *     no name to say and the mode's own line stays.
 * Nothing here changes a speed, a vote, a rule or a mode. The world server already decides the world's speed; it now also says
 * which slots' choices are a pause.
 *
 * THE WIRE. A NEW MESSAGE, PAUSE_HOLDERS (world-server message 108, the next after DLG_LOCK 107), down only. MSG_CLOCK keeps its
 * 14 bytes (clockmath.h: THE SHAPE DOES NOT CHANGE). Payload: {u16 count, count x u16 slot}, slots ascending, at most
 * kPauseHoldersMax. Bytes past the list are IGNORED (room for a later field); a shorter payload, a count over the cap or a slot past
 * coopslot's 0..1023 is refused whole. The world server sends it, under Slowest wins only, to every game in the world on each
 * clock pass (1 Hz and at each vote) while the list is not empty, and once more when it becomes empty.
 * NO PROTOCOL BUMP, ON PURPOSE: a game that does not know 108 drops it (store.cpp's PumpLink ladder has no catch-all, an unknown
 * type falls through), and a world server that never sends it leaves this game on the old line. A mixed pair loses only the names.
 *
 * THE GAME'S MEMORY. The list is kept with the link generation and the tick it came at. It is FRESH for kPauseWhoFreshMs (the
 * world server repeats a non-empty list every second): a list from an earlier link or older than that is no list, so a dropped
 * link or a world left and re-entered never names a stale holder, and a holder still there is named again.
 *
 * PURE: no engine, no global, no Windows header; shared by the plugin, the world server and the offline suite. Header only.
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#ifndef COOP_COMMON_PAUSEWHO_H
#define COOP_COMMON_PAUSEWHO_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>
#include <algorithm>
#include "clockmath.h"

namespace pausewho {

const unsigned int kMsgPauseHolders = 108u;      /* world-server numbering; 107 is DLG_LOCK */
const std::size_t  kPauseHoldersMax = 64;        /* slots listed at most (a list past it is cut to the lowest slots) */
const int          kPauseSlotMax    = 1023;      /* slotwire.h coopslot::kSlotMax */
const unsigned int kPauseWhoFreshMs = 3000;      /* a kept list counts this long after it arrived */

/* ---- the world server's side ---- */

/* The slots whose choice is a pause, under `mode`: only Slowest wins names anyone (under the other modes a pause is not one
   player's hold). `inWorldVotes` = (slot, latest choice) for each game IN THE WORLD that has made a choice (a game that never
   chose is not counted, as EffectiveSpeedFrom does not count it). Ascending, no repeat, slots outside 0..1023 left out, at most
   kPauseHoldersMax. */
inline std::vector<int> PauseHoldersFrom(int mode, const std::vector<std::pair<int, float> >& inWorldVotes)
{
    std::vector<int> out;
    if (mode != coopclock::kTimeModeSlowest) return out;
    for (std::size_t i = 0; i < inWorldVotes.size(); ++i)
        if (inWorldVotes[i].second == 0.0f && inWorldVotes[i].first >= 0 && inWorldVotes[i].first <= kPauseSlotMax) out.push_back(inWorldVotes[i].first);
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    if (out.size() > kPauseHoldersMax) out.resize(kPauseHoldersMax);
    return out;
}

/* 1 = send the list on this pass: it is not empty (repeated, so a game entering the world learns it within a second), or it
   differs from the last one sent (the empty list goes once). */
inline int PauseHoldersSendNow(const std::vector<int>& now, const std::vector<int>& lastSent)
{
    return (!now.empty() || now != lastSent) ? 1 : 0;
}

/* {u16 count, count x u16 slot}, little-endian; a slot outside 0..1023 is left out, at most kPauseHoldersMax */
inline std::vector<char> PauseHoldersEncode(const std::vector<int>& slots)
{
    std::vector<int> keep;
    for (std::size_t i = 0; i < slots.size() && keep.size() < kPauseHoldersMax; ++i)
        if (slots[i] >= 0 && slots[i] <= kPauseSlotMax) keep.push_back(slots[i]);
    std::vector<char> b;
    b.reserve(2 + 2 * keep.size());
    const unsigned int n = (unsigned int)keep.size();
    b.push_back((char)(unsigned char)(n & 0xFFu)); b.push_back((char)(unsigned char)((n >> 8) & 0xFFu));
    for (std::size_t i = 0; i < keep.size(); ++i)
    {
        const unsigned int s = (unsigned int)keep[i];
        b.push_back((char)(unsigned char)(s & 0xFFu)); b.push_back((char)(unsigned char)((s >> 8) & 0xFFu));
    }
    return b;
}

/* ---- the game's side ---- */

/* 1 = decoded into *slots (replaced); 0 = refused, *slots untouched: n < 2, a count over kPauseHoldersMax, fewer bytes than the
   count says, or a slot past 1023. Bytes after the list are ignored (a later field). */
inline int PauseHoldersDecode(const char* p, std::size_t n, std::vector<int>* slots)
{
    if (p == 0 || slots == 0 || n < 2) return 0;
    const unsigned int count = (unsigned int)(unsigned char)p[0] | ((unsigned int)(unsigned char)p[1] << 8);
    if (count > kPauseHoldersMax || n < 2 + 2 * (std::size_t)count) return 0;
    std::vector<int> out;
    out.reserve(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        const unsigned int s = (unsigned int)(unsigned char)p[2 + 2 * i] | ((unsigned int)(unsigned char)p[3 + 2 * i] << 8);
        if (s > (unsigned int)kPauseSlotMax) return 0;
        out.push_back((int)s);
    }
    slots->swap(out);
    return 1;
}

struct PauseWhoState
{
    std::vector<int> held;      /* the last list received */
    long             linkGen;   /* the link generation it came on */
    unsigned int     atMs;      /* the tick (GetTickCount, wraps; only differences are taken) it came at */
    int              have;      /* 0 = nothing received yet */
};
inline void PauseWhoReset(PauseWhoState* st) { if (st == 0) return; st->held.clear(); st->linkGen = 0; st->atMs = 0u; st->have = 0; }

/* the kept list, if it still counts: received on this link generation and at most kPauseWhoFreshMs ago; else empty */
inline std::vector<int> PauseWhoFresh(const PauseWhoState& st, long linkGen, unsigned int nowMs)
{
    if (!st.have || st.linkGen != linkGen || nowMs - st.atMs > kPauseWhoFreshMs) return std::vector<int>();
    return st.held;
}

/* the holders other than me (mySlot < 0 = no slot yet: nobody is left out) */
inline std::vector<int> PauseWhoOthers(const std::vector<int>& holders, int mySlot)
{
    std::vector<int> out;
    for (std::size_t i = 0; i < holders.size(); ++i) if (holders[i] != mySlot) out.push_back(holders[i]);
    return out;
}

/* A PAUSE_HOLDERS arrived. Returns the slots to announce ("<Name> paused the game."): those in the new list, not me, and not in
   the kept list while it still counted. The new list is kept. */
inline std::vector<int> PauseWhoArrive(PauseWhoState* st, const std::vector<int>& slots, int mySlot, long linkGen, unsigned int nowMs)
{
    std::vector<int> out;
    if (st == 0) return out;
    const std::vector<int> before = PauseWhoFresh(*st, linkGen, nowMs);
    for (std::size_t i = 0; i < slots.size(); ++i)
        if (slots[i] != mySlot && std::find(before.begin(), before.end(), slots[i]) == before.end()
            && std::find(out.begin(), out.end(), slots[i]) == out.end()) out.push_back(slots[i]);
    st->held = slots; st->linkGen = linkGen; st->atMs = nowMs; st->have = 1;
    return out;
}

/* 1 = a "paused the game" line is said: Slowest wins, with a world open in this game */
inline int PausedLineShown(int mode, int worldOpen) { return (mode == coopclock::kTimeModeSlowest && worldOpen) ? 1 : 0; }

/* "A" / "A and B" / "A, B and C"; "" for none */
inline std::string NameList(const std::vector<std::string>& names)
{
    std::string s;
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        if (i > 0) s += (i + 1 == names.size()) ? " and " : ", ";
        s += names[i];
    }
    return s;
}

/* "<names> paused the game."; "" for none */
inline std::string PausedGameLine(const std::vector<std::string>& names)
{
    if (names.empty()) return std::string();
    return NameList(names) + " paused the game.";
}

/* "Paused by <names> - only they can resume."; "" for none */
inline std::string PausedByLine(const std::vector<std::string>& names)
{
    if (names.empty()) return std::string();
    return "Paused by " + NameList(names) + " - only they can resume.";
}

/* The line for a press the world did not use. Under Slowest wins, with the world paused and other players holding the pause
   (`otherNames`, me left out), it names them; otherwise the mode's own line (coopclock::SpeedNotTakenLine; "" for Latest choice
   wins and for a byte no mode has). */
inline std::string NotTakenLineFor(int mode, float worldSpeed, const std::vector<std::string>& otherNames)
{
    if (mode == coopclock::kTimeModeSlowest && worldSpeed == 0.0f && !otherNames.empty()) return PausedByLine(otherNames);
    return std::string(coopclock::SpeedNotTakenLine(mode));
}

/* 1 = that line may be said now: never said yet, or a different line from the last one said (a new holder is news), or the
   same line kSpeedLineGapMs (30 s) ago or more. "" is never said. */
inline int NotTakenLineDue(int saidBefore, const std::string& lastLine, unsigned int lastSaidMs, const std::string& line, unsigned int nowMs)
{
    if (line.empty()) return 0;
    if (!saidBefore || line != lastLine) return 1;
    return coopclock::SpeedLineDue(1, lastSaidMs, nowMs);
}

}   /* namespace pausewho */

#endif

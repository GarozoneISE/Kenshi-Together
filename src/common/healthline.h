/* healthline.h - THE [HEALTH] LINE (lot A of the 2026-12-08 audit, guard G18).
 *
 * The counters that say an item may have been lost (a dropped move, a destroy that failed, an escrow alive in no inventory, a
 * click the engine refused) were written only by `report` or by a bug report; on 2026-12-08 neither ran, and after the loss no
 * one could say whether they had moved. The [HEALTH] line writes the watched loss counters by itself:
 *   - kLossFirst: AT ONCE when a watched loss counter leaves 0 (an Error line, so it is also in the incident log);
 *   - kLossMoved: when a loss counter rose again since the last line, at most once per kLossGapMs (a minute);
 *   - kPeriodic: otherwise every kPeriodMs (10 minutes) - then the caller also writes the [ITEMS] REPORT set.
 * The counters are registered by the files that own them (command_channel.h HealthWatchLoss); each keeps the value the last
 * line said, so `leftZero` = a counter said 0 and above 0 now, `moved` = a counter above what the last line said.
 *
 * Due(state, nowMs, leftZero, moved): what to write now, kNone for nothing. The first call starts the clock (no line). nowMs is
 * GetTickCount's clock (its wrap handled by unsigned subtraction). Line(kind, names, values, n): the line's text.
 *
 * PURE: shared with the offline suite. C++03 (VS2010 v100).
 */
#ifndef SW_HEALTHLINE_H
#define SW_HEALTHLINE_H

#include <string>

namespace swhealth {

const unsigned int kPeriodMs  = 600000u;   /* the periodic line: every 10 minutes */
const unsigned int kLossGapMs = 60000u;    /* a loss counter that keeps rising: at most one line a minute */
enum { kNone = 0, kLossFirst = 1, kLossMoved = 2, kPeriodic = 3 };

struct State { unsigned int lastLineMs; unsigned int lastLossMs; int started; };

inline int Due(State* st, unsigned int nowMs, bool leftZero, bool moved)
{
    if (st->started == 0)
    {
        st->started = 1;
        st->lastLineMs = nowMs;
        st->lastLossMs = nowMs - kLossGapMs;   /* a rise right after the start is said at once */
        if (!leftZero && !moved) return kNone;
    }
    if (leftZero) { st->lastLineMs = nowMs; st->lastLossMs = nowMs; return kLossFirst; }
    if (moved && (unsigned int)(nowMs - st->lastLossMs) >= kLossGapMs) { st->lastLineMs = nowMs; st->lastLossMs = nowMs; return kLossMoved; }
    if ((unsigned int)(nowMs - st->lastLineMs) >= kPeriodMs) { st->lastLineMs = nowMs; return kPeriodic; }
    return kNone;
}

inline std::string Dec(long long v)
{
    char b[24];
    int k = 0;
    const bool neg = v < 0;
    unsigned long long u = neg ? (unsigned long long)(-(v + 1)) + 1ull : (unsigned long long)v;
    do { b[k++] = (char)('0' + (int)(u % 10ull)); u /= 10ull; } while (u != 0 && k < 22);
    std::string s;
    if (neg) s += '-';
    while (k > 0) s += b[--k];
    return s;
}

inline std::string Line(int kind, const char* const* names, const long long* values, int n)
{
    std::string s = "[HEALTH] ";
    s += kind == kLossFirst ? "a loss counter left 0 - an item may be lost or doubled now (written at once):"
       : kind == kLossMoved ? "a loss counter rose again (at most one line a minute):"
       : "every 10 minutes, the loss counters:";
    if (n <= 0) s += " (no loss counter registered yet)";
    for (int i = 0; i < n; ++i)
    {
        s += ' ';
        s += names[i] != 0 ? names[i] : "?";
        s += '=';
        s += Dec(values[i]);
    }
    return s;
}

}   /* namespace swhealth */
#endif

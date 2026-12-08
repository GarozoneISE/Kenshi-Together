/* spacedlog.h - A NOISY DIAGNOSTIC LINE SPACED OUT: one full line per key per gap (lot A of the 2026-12-08 audit, guard G17).
 *
 * The [POSE] layer pick refused line went through the shared quiet gate keyed by character (logbudget.h: 5 full lines a minute per
 * key) and was still 21 to 26 % of the mod log on 2026-12-08: about 500 owned characters, each writing again whenever its refused
 * animation changed ("walk upper" / "jog upper" / "idle"), about 100 lines a minute. What the line tells (which animation, which
 * starter) is the same for every character; so it is keyed by its text (the animation, the starter, the caller) and each key writes
 * ONE full line per gap (kGapMs, 10 minutes); the lines of that key held meanwhile are counted and said in its next full line.
 * The counters the REPORT line prints still count every refusal.
 *
 * Pass(table, key, nowMs, gapMs, &held, &spanMs): true = write this line in full; when *held is not 0, that line also says that
 * *held lines of this key were not written in the last *spanMs milliseconds. A key seen for the first time writes at once. The
 * table holds kKeys keys; past them every other key shares one overflow slot (its own gap and count), so new keys cannot flood
 * the log. nowMs is GetTickCount's clock: its wrap after 49.7 days is handled by unsigned subtraction. Plain zeroed data (a
 * static Table needs no constructor). Not thread-safe: two threads on one table can only miscount.
 *
 * PURE: shared with the offline suite. C++03 (VS2010 v100).
 */
#ifndef SW_SPACEDLOG_H
#define SW_SPACEDLOG_H

namespace swspaced {

enum { kKeys = 64 };
const unsigned int kGapMs = 600000u;   /* one full line per key per 10 minutes */

struct Slot
{
    unsigned long long key;
    unsigned int lastFull;   /* the clock at this key's last full line */
    unsigned int held;       /* lines not written since then */
    int used;
};
struct Table { Slot slots[kKeys]; Slot overflow; };

inline bool Pass(Table* t, unsigned long long key, unsigned int nowMs, unsigned int gapMs, unsigned int* held, unsigned int* spanMs)
{
    *held = 0;
    *spanMs = 0;
    if (t == 0) return true;
    Slot* s = 0;
    for (int i = 0; i < (int)kKeys && s == 0; ++i)
        if (t->slots[i].used != 0 && t->slots[i].key == key) s = &t->slots[i];
    if (s == 0)
        for (int i = 0; i < (int)kKeys && s == 0; ++i)
            if (t->slots[i].used == 0)
            {
                s = &t->slots[i];
                s->used = 1; s->key = key; s->lastFull = nowMs; s->held = 0;
                return true;   /* a key's first line */
            }
    if (s == 0)
    {
        s = &t->overflow;
        if (s->used == 0) { s->used = 1; s->key = 0; s->lastFull = nowMs; s->held = 0; return true; }
    }
    if ((unsigned int)(nowMs - s->lastFull) >= gapMs)
    {
        *held = s->held;
        *spanMs = nowMs - s->lastFull;
        s->held = 0;
        s->lastFull = nowMs;
        return true;
    }
    ++s->held;
    return false;
}

}   /* namespace swspaced */
#endif

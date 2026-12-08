/* src/common/sneakwire.h - SNEAKING ON THE OTHER GAME: the owner's stealth mode in MSG_STATE, and what the copy's game does.
 *
 * The owner reads its character's stealth mode (Character +0xD4, the byte Character::setStealthMode 0x5C9F10 compares and
 * writes - the call the orders panel's sneak button, OrdersPanel::toggleStealth 0x7208E0, makes) and sends it as bit 7 of
 * STATE's latchBits word: in every periodic STATE, in the catch-up STATE a late arrival gets, and in a STATE pushed at
 * once when the mode changes. The copy's game calls the same engine setter on the copy, so the copy crouches and that
 * game's own detection treats it as sneaking.
 * Bits 0-5 of the word are the medical latch and bit 6 the owner's inRagdoll (getupcrawl.h); ApplyLatch reads only 0-5.
 *
 * Built and read here only, so the offline suite (src/coop-test/test_main.cpp) checks the same bits spawn.cpp uses.
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for.
 */
#ifndef COOP_COMMON_SNEAKWIRE_H
#define COOP_COMMON_SNEAKWIRE_H

namespace coopsneak {

const unsigned int kStateOwnerSneakBit = 1u << 7;

/* The word with the owner's stealth mode folded in. modeRead: 1 sneaking, 0 not, -1 unreadable - sent as not sneaking,
   so the copy then stands upright as it always did. The other bits are kept. */
inline unsigned int WithSneak(unsigned int latchBits, int modeRead)
{
    return (modeRead == 1) ? (latchBits | kStateOwnerSneakBit) : (latchBits & ~kStateOwnerSneakBit);
}

/* The owner's word: true = its character is in stealth mode. */
inline bool SneakWanted(unsigned int latchBits) { return (latchBits & kStateOwnerSneakBit) != 0; }

/* What the copy's game does with the owner's word, given the copy's own mode (1 sneaking, 0 not, -1 unreadable). */
const int kSneakNone       = 0;   /* the copy already matches - nothing is called */
const int kSneakSetOn      = 1;   /* setStealthMode(true) */
const int kSneakSetOff     = 2;   /* setStealthMode(false) */
const int kSneakUnreadable = 3;   /* the copy's mode could not be read - nothing is called */

inline int SneakAction(bool want, int copyMode)
{
    if (copyMode != 0 && copyMode != 1) return kSneakUnreadable;
    if ((copyMode == 1) == want) return kSneakNone;
    return want ? kSneakSetOn : kSneakSetOff;
}

/* The [SNEAK] log line: the first kSneakLogFirst, then one in every kSneakLogEvery. n counts from 1. G24: the count is kept PER
   CHARACTER and apart for the owner's lines and the copy's lines, so one busy character never silences another's. */
const long long kSneakLogFirst = 8;
const long long kSneakLogEvery = 100;
inline bool SneakLogDue(long long n) { return n >= 1 && (n <= kSneakLogFirst || (n % kSneakLogEvery) == 0); }

/* ---- G24 (2026-12-08): THE COPY KEEPS SNEAKING WHILE ITS OWNER DOES ----------------------------------------------------------
   Seen twice: the friend's character crouched in stealth mode on the friend's game, its copy standing on the host's. The old rule
   called the setter once per STATE and compared only the stealth byte; the copy's own engine stands a character up by itself (the
   follow tasks, entering a fight, the AI's reaction to an attack call setStealthMode(false)), and the crouched look is a flag of the
   copy's animation that the setter writes BEFORE it compares the byte - a byte still at 1 under a standing animation was never
   called again. Now, while the owner's last word is "sneaking", the copy's game calls setStealthMode(true) at most once every
   kSneakRepairMs even when the byte already reads 1 (the setter's first step puts the crouched animation back; with the byte
   unchanged it does nothing else); with the word "upright" and the byte at 1 it calls setStealthMode(false) at the same pace.
   Never while the copy is busy (in a fight, carried, a ragdoll, its body not ready): the engine owns the body then, and the owner's
   own engine stands its character up in a fight too, so its next STATE says so. A word that changed (or the first one) is acted on
   at once. A copy whose byte still disagrees after kSneakStuckMs of free time is written to the incident log, once per episode. */
const unsigned int kSneakRepairMs = 1000;    /* at most one setter call per copy per second */
const unsigned int kSneakStuckMs  = 10000;   /* the byte still disagrees after this long, the copy free: an incident */
const unsigned int kSneakScanMs   = 100;     /* the copies are looked at no more often than this */

const int kRepairNone       = 0;   /* the word is "upright" and the copy stands - nothing to do */
const int kRepairOn         = 1;   /* setStealthMode(true) */
const int kRepairOff        = 2;   /* setStealthMode(false) */
const int kRepairBusy       = 3;   /* in a fight, carried, a ragdoll or its body not ready - not now */
const int kRepairUnreadable = 4;   /* the copy's byte could not be read - nothing called */
const int kRepairLater      = 5;   /* called less than kSneakRepairMs ago - next time */

/* want: the owner's last word. copyMode: the copy's byte (1 sneaking, 0 not, -1 unreadable). busy: see above. fresh: the word
   changed (or arrived first) since the last look - acted on without waiting for the pace. msSinceCall: since the last setter call
   on this copy (pass 0xFFFFFFFF when there was none). */
inline int SneakRepair(bool want, int copyMode, bool busy, bool fresh, unsigned int msSinceCall)
{
    if (!want && copyMode == 0) return kRepairNone;
    if (busy) return kRepairBusy;
    if (copyMode != 0 && copyMode != 1) return kRepairUnreadable;
    if (!fresh && msSinceCall < kSneakRepairMs) return kRepairLater;
    return want ? kRepairOn : kRepairOff;
}

/* The copy's byte disagrees with the owner's word: true when this look sees it free and wrong. */
inline bool SneakMismatch(bool want, int copyMode, bool busy)
{
    return !busy && (copyMode == 0 || copyMode == 1) && ((copyMode == 1) != want);
}

/* The incident line is due: the copy has disagreed for at least kSneakStuckMs of free time and it was not said yet this episode. */
inline bool SneakStuckDue(bool mismatching, unsigned int msMismatch, bool alreadySaid)
{
    return mismatching && !alreadySaid && msMismatch >= kSneakStuckMs;
}

}  // namespace coopsneak

#endif

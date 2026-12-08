/* src/common/animparity.h - three decisions that keep a copy animating like its owner (the other player's character on this
 * game). Pure: no engine, no network, no Windows; the plugin (spawn.cpp, medical.cpp, combat.cpp) and the offline suite compile
 * this same header. C++03 (VS2010 v100).
 *
 * 1. PLAY DEAD ONTO A STANDING COPY (PlayDeadRoad). The owner's STATE every kStateRefreshSec (5 s, medical.cpp) carries its pose.
 *    A copy that is still standing when its owner plays dead (pose 3) used to get pose 3 written bare. The copy's engine keeps a
 *    down pose only on a body whose ragdoll bit is on (posture update 0x5CF620, kolook.h KoPoseRoad's note): on a standing body
 *    it puts the pose straight back to 0 at its next update. A play-dead STATE carries no unconscious flag and no wake clock
 *    (the owner is awake), so nothing knocks the copy down either - and the next STATE, 5 s later, writes 3 again: the copy flips
 *    between playing dead and standing every 5 s. The knock-out pose (4) already has its road (KoPoseRoad: left to the copy's
 *    engine, which knocks it out from the flag / clock); pose 3 had none. Now pose 3 onto a body whose ragdoll bit reads off
 *    asks the K2 knock first (ragdollMode(copy, 1, 1) at the safe point, combat.cpp KnockDrain), and is written by the next STATE
 *    that finds the bit on (or the copy's own get-up decision plays dead: 'safe to get up' answers no while its owner plays dead,
 *    kohold.h). An unreadable bit writes as before.
 *
 * 2. GETTING UP WHILE THE OWNER IS UP (OwnerUpAnswer). The reverse flip: a copy lying limp whose owner is already up asks 'safe
 *    to get up' (0x5C99C0) in its get-up branch; with enemies near its engine answers no and the copy plays dead by itself, until
 *    the owner's next STATE stands it, and so on. kohold::SafeToGetUpAnswer keeps the owner-plays-dead rule; this second step
 *    turns the engine's 'no' into 'yes' when the owner's latest word is up (pose 0, 1 or 2) and not knocked out. 0 is also 'no
 *    word heard yet' (medical.cpp OwnerLastProne); the engine's own answer would have stood that copy up when safe, and the
 *    owner's first STATE follows at once.
 *
 * 3. A COMBAT STANCE SENT AS A POSE (StanceLetThrough). The pose road (spawn.cpp PoseWatchTick) reads an owned character's held
 *    layer-1 state when its action slot is empty; a state started by a refuse-list function is never a pose (poselayer.h 3,
 *    decision 1236 a). The idle chooser (AnimCtlIdle row: 'stand 1 sword', caller rva 0x51CA59 in the logs) and the idle /
 *    guard-stance chooser (RefuseIdleStance: 'guard 1h', 'guard5', 'MA idle1', rva 0x51D244) are on that list, so an owner
 *    standing with its weapon out sent nothing and its copy stood upright. The refusal guards against background states becoming
 *    held poses (a held pose holds the copy still and plays the action every frame): the idle fidgets ('idle_stand_*'), the
 *    walk / run upper-body blends ('walk upper sword'), the paired 'carry me', the aim, the bed's state - and a fight's own
 *    guard stance, which must never hold a copy whose fight the melee road drives. So only these pass: a state from one of the
 *    two stance choosers' code, whose name is a weapon / guard / martial-arts stance and no locomotion, carry, sitting or idle
 *    fidget, of an owner standing still (the road's own rule) whose combat mode reads OFF (CombatClass +0x130 = 0; unread
 *    refuses). Everything else stays refused as before; the road's own name filter still runs afterwards.
 *
 * 4. THE BARE-HANDS PROBE (HandsKind, BareInFight). LOG ONLY, decides nothing: whether a copy fighting while its owner's hands are
 *    bare holds the engine's fists object (+0x6D0 in +0x6D8) or nothing at all - the open question behind unarmed melee not
 *    showing on the other game.
 *
 * 5. A STANDING REST POSE SENT AS A POSE (IdleStandLetThrough, G25, 2026-12-08). Seen in play: a player's character standing
 *    still, unarmed, showed a different rest pose on each screen (huddled on its owner's, arms crossed on the host's). Each game's
 *    idle chooser (AnimCtlIdle, 1.0.65 0x51C920, layer play from rva 0x51CA59) picks the copy's rest pose by itself among
 *    'idle_stand_normal', 'idle_stand_guard', 'idle_stand_timid' (and 'idle_stand_relax'); the owner's pick was refused twice -
 *    the starter is on the refuse list (3 above) and the road's name filter refuses the 'idle' prefix. Now, exactly like 3, only
 *    these pass: a state from the idle chooser's OWN code (not the guard-stance chooser's, not any other refuse-list function's),
 *    whose name starts 'idle_stand_', of an owner standing still (the road's own rule) that is the player's own faction (1: a
 *    player's character, never one of the ~400 NPCs a game owns - their rest poses stay each game's own, as before), whose combat
 *    mode reads OFF, that does not sneak and is not carried (each unread value refuses). The road's settle (poselayer kSettleMs)
 *    still runs after, and the road sends only a change: a switch from one rest pose to another ends the old one at once and sends
 *    the new one once it held kSettleMs (a blip shorter than that sends nothing), never a STATE per frame. Every other
 *    'idle...' name ('sitting idle', 'idle_sit...'), the walk / run blends, carry, aim and bed states stay refused as before.
 *    COPY SIDE (IdleStandLeave): the copy plays the pose through its action slot, held (PoseHoldsCopy stops its movement drive);
 *    the owner's move ends the pose at once (its next STATE carries no pose), but STATE is unordered and unreliable. A rest pose
 *    the copy already plays is therefore let go as soon as the copy stands more than kIdleStandLeaveDist from its owner's latest
 *    streamed spot (the owner walked on and its end word is lost or late): the action stops and the movement drive walks it again;
 *    the owner's pose end of a rest pose also goes on the reliable channel.
 */
#ifndef SW_COMMON_ANIMPARITY_H
#define SW_COMMON_ANIMPARITY_H

#include "poselayer.h"

namespace animparity {

/* ---- 1. play dead onto a standing copy --------------------------------------------------------------------------------- */

const int kPronePlayingDead = 3;   /* Character +0xE0 PLAYING_DEAD */
enum { kProneWrite = 0, kProneKnockFirst = 1 };

/* prone: the owner's pose in this STATE; ragdollBit: the copy's engine ragdoll bit (kolook.h KoRagdollBit: 1 on, 0 off,
   -1 unreadable). kProneKnockFirst: ask the K2 knock and do not write the pose now; kProneWrite: the road as before. */
inline int PlayDeadRoad(int prone, int ragdollBit)
{
    return (prone == kPronePlayingDead && ragdollBit == 0) ? kProneKnockFirst : kProneWrite;
}

/* ---- 2. the copy's 'safe to get up' answer while its owner is up --------------------------------------------------------- */

/* answer: kohold::SafeToGetUpAnswer's answer for a copy; ownerProne: the owner's latest STATE prone (0 = none heard as well);
   ownerKo: the owner's latest knocked-out word. A copy only (the caller decides that first). */
inline bool OwnerUpAnswer(bool answer, int ownerProne, bool ownerKo)
{
    if (answer) return true;
    if (ownerKo) return false;
    return ownerProne == 0 || ownerProne == 1 || ownerProne == 2;
}

/* ---- 3. a combat stance from a refuse-list chooser, sent as a pose ------------------------------------------------------- */

const unsigned int kNameMax = poselayer::kStrMax;

/* 1 haystack (lower-cased already) holds needle */
inline int Has(const char* low, const char* needle)
{
    for (unsigned int i = 0; low[i] != 0; ++i)
    {
        unsigned int k = 0;
        while (needle[k] != 0 && low[i + k] == needle[k]) ++k;
        if (needle[k] == 0) return 1;
    }
    return 0;
}

/* 1 the name is a held weapon / guard / martial-arts stance: holds 'sword', 'polearm' or 'katana', or starts with 'guard' or
   'ma idle'; and never a locomotion blend, a carry, a sitting or swimming state, or an idle fidget (a name starting with 'idle').
   A name longer than kNameMax is not a pose. */
inline int StanceName(const char* name)
{
    if (name == 0 || name[0] == 0) return 0;
    char low[kNameMax + 1];
    unsigned int n = 0;
    for (; n < kNameMax && name[n] != 0; ++n)
    {
        const char ch = name[n];
        low[n] = (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch;
    }
    if (name[n] != 0) return 0;
    low[n] = 0;
    if (low[0] == 'i' && low[1] == 'd' && low[2] == 'l' && low[3] == 'e') return 0;
    const char* const never[] = { "upper", "walk", "jog", "run", "limp", "swim", "carry", "sitting", "combat", "stance", "block" };
    for (unsigned int i = 0; i < sizeof(never) / sizeof(never[0]); ++i) if (Has(low, never[i])) return 0;
    if (Has(low, "sword") || Has(low, "polearm") || Has(low, "katana")) return 1;
    if (low[0] == 'g' && low[1] == 'u' && low[2] == 'a' && low[3] == 'r' && low[4] == 'd') return 1;
    if (low[0] == 'm' && low[1] == 'a' && low[2] == ' ' && low[3] == 'i' && low[4] == 'd' && low[5] == 'l' && low[6] == 'e') return 1;
    return 0;
}

/* 1 a layer state's starter is one of the two stance choosers: a refuse-list note (kCallerController) whose return address
   (startRva, image offset) lies in the choosers' code pieces (stance[0..nStance), image addresses) */
inline int StanceStarted(int kind, unsigned int startRva, unsigned long long imageBegin, const poselayer::Range* stance, int nStance)
{
    return (kind == poselayer::kCallerController && startRva != 0) ? poselayer::InRanges(imageBegin + startRva, stance, nStance) : 0;
}

/* 1 the refused layer state is sent as a pose after all: a stance chooser's state with a stance name, of an owner whose combat
   mode reads off (ownerCombat: 1 on, 0 off, -1 unread - unread refuses). The owner standing still is the road's own test. */
inline int StanceLetThrough(int kind, int fromStanceCode, const char* name, int ownerCombat)
{
    return (kind == poselayer::kCallerController && fromStanceCode != 0 && ownerCombat == 0 && StanceName(name) != 0) ? 1 : 0;
}

/* ---- 4. the bare-hands probe (log only) ---------------------------------------------------------------------------------- */

enum { kHandsUnread = -1, kHandsEmpty = 0, kHandsFists = 1, kHandsItem = 2 };

/* read: the hand field read; hand: weaponInHands (+0x6D8); fists: the engine's fists object (+0x6D0) */
inline int HandsKind(int read, const void* hand, const void* fists)
{
    if (!read) return kHandsUnread;
    if (hand == 0) return kHandsEmpty;
    return (fists != 0 && hand == fists) ? kHandsFists : kHandsItem;
}

/* 1 worth one probe line: the owner's word is bare hands, the copy is in combat mode, and the copy holds nothing (not even its
   fists) - the state in which the engine's readiness test for a swing is suspected to fail */
inline int BareInFight(int ownerHas, int copyCombat, int handsKind)
{
    return (ownerHas == 0 && copyCombat == 1 && handsKind == kHandsEmpty) ? 1 : 0;
}

/* ---- 5. a standing rest pose of the idle chooser, sent as a pose (G25) ----------------------------------------------------- */

const float kIdleStandLeaveDist = 4.0f;   /* copy: an applied rest pose lets go past this (horizontal, from the owner's streamed spot;
                                             the pose is taken within 1.6 - spawn.cpp kPoseApproachDist) */

/* 1 the name is a standing rest pose: 'idle_stand_' (any case) and at least one more character; longer than kNameMax is not */
inline int IdleStandName(const char* name)
{
    if (name == 0) return 0;
    const char* const head = "idle_stand_";
    const unsigned int headLen = 11;
    unsigned int n = 0;
    while (n < kNameMax && name[n] != 0) ++n;
    if (name[n] != 0) return 0;   /* longer than kNameMax */
    if (n <= headLen) return 0;   /* 'idle_stand_' alone, or shorter */
    for (unsigned int i = 0; i < headLen; ++i)
    {
        const char ch = name[i];
        const char lo = (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch;
        if (lo != head[i]) return 0;
    }
    return 1;
}

/* 1 a layer state's starter is the idle chooser itself: a refuse-list note whose return address lies in the idle chooser's code
   pieces only (idle[0..nIdle), image addresses - spawn.cpp g_layerStanceRanges[0..g_layerIdleRangeCount)) */
inline int IdleStarted(int kind, unsigned int startRva, unsigned long long imageBegin, const poselayer::Range* idle, int nIdle)
{
    return StanceStarted(kind, startRva, imageBegin, idle, nIdle);
}

/* 1 the refused layer state is sent as a pose after all: the idle chooser's rest pose of an owner that is a player's character
   (ownerPlayer 1), whose combat mode reads off (ownerCombat 0), that does not sneak (ownerSneak 0) and is not carried
   (ownerCarried 0); each of those -1 = unread, which refuses. The owner standing still is the road's own test. */
inline int IdleStandLetThrough(int kind, int fromIdleCode, const char* name, int ownerPlayer, int ownerCombat, int ownerSneak,
                               int ownerCarried)
{
    return (kind == poselayer::kCallerController && fromIdleCode != 0 && IdleStandName(name) != 0 && ownerPlayer == 1
            && ownerCombat == 0 && ownerSneak == 0 && ownerCarried == 0) ? 1 : 0;
}

/* copy side: 1 a rest pose the copy plays lets go - the copy stands farther than leaveDist from its owner's latest streamed spot
   (drift; below 0 = unread, and NaN, keep the pose). Any other action is never let go here. */
inline int IdleStandLeave(const char* action, float drift, float leaveDist)
{
    return (IdleStandName(action) != 0 && drift >= 0.0f && drift > leaveDist) ? 1 : 0;
}

}   /* namespace animparity */

#endif

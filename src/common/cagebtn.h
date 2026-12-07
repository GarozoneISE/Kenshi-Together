#pragma once
/* src/common/cagebtn.h - gz-cage (2026-12-07): THE MOD'S LOCK BUTTON FOR A TEAMMATE'S CAGE.
 *
 * WHY A BUTTON OF THE MOD'S OWN. On this game a teammate's cage belongs to that player's stand-in faction. The left click opens the
 * building window (policy.cpp TeamLeftOpen, ForgottenGUI's inventory window), and a cage has no inventory, so nothing shows. The base
 * game has no lock button on a cage at all: only DoorStuff::getGUIData (1.0.65 0x304120) makes one, UseableStuff::getGUIData (0x304E90)
 * only prints the lock's state, and a cage is opened in the base game by the RELEASE_PRISONER (110) and PICK_LOCK (76) tasks. The
 * door panel's own lock button is the wrong road too: P7C took it off a peer's door because its press writes the door's lock bytes
 * with nothing on the wire (policy.cpp, kDoorPanelRetNotAnswered). So the player gets a small window of the mod's own (cagebtn.cpp),
 * and its press takes the cage record's road (cagerec.h), the road a pick or a rescue's open already takes: this game's cage lock is
 * set, then routed at once as a change made here (spawn.cpp CageChangeAtEvent) - written as the cage's record when this game holds the
 * cage's area, asked of the holder (BOX_LOCK kBlmCage) when another game does. Nothing is set while no game holds the area, while the
 * link to the world is down or while an earlier change still waits: the press is refused then, so no lock is set here that is not on
 * its way to the record.
 *
 * WHAT IT DOES NOT DO. It never moves the prisoner and never decides whose side the prisoner is on: an unlocked cage is only an
 * unlocked cage. The base game's release task stays the one road that frees a prisoner. It never acts on a cage that is not a
 * current teammate's (this player's own cages, a stranger's, a town's: nothing opens, nothing changes).
 *
 * WHY ONLY WITH SOMEONE INSIDE. The record of a cage is laid on each game's own cage through the character that sits in it (the lock
 * watch's read and its safe-point lay, spawn.cpp RestraintWatchOne / kRestraintOpCageLay). An empty cage has no such road on the other
 * games, so a change made to one here would stay here. The button acts only while a character this game follows sits in the cage, and
 * its lock is read through that character (the cage it sits in, with the same position key as the selected cage).
 *
 * Pure: no engine memory, no Windows, no globals. C++03 (VS2010 v100).
 */

#include <string>

namespace cagebtn {

/* how the cage's lock was read (spawn.cpp CageBtnRead) */
const int kReadFault  = -1;   /* not read (a fault, no key, no row) */
const int kReadEmpty  = 0;    /* no character this game follows sits in this cage now */
const int kReadLock   = 1;    /* a character sits in it, and the cage's lock was read through it */
const int kReadNoLock = 2;    /* a character sits in it, and the cage has no lock object */

struct Facts
{
    int mate;         /* 1 = the cage's owner is a current teammate of this game's player (policy.cpp PolicyBuildingTeammateSlot), 0 not, -1 unread */
    int read;         /* kRead* */
    int locked, broken, level;   /* the cage's lock on this game (read == kReadLock) */
    int hold;         /* the holder of the cage's area (spawn.cpp CageHoldOf): 1 this game, 0 another game, -1 nobody or not known yet */
    int pend;         /* a change of this game's is waiting for a record that holds it (cagerec::CageState::pend) */
    int loading;      /* a load is replacing the world (store.cpp EngineWritesBlocked) */
    int online;       /* 1 = the link to the world is up (store.cpp StoreLiveReady): a change can leave now */
    Facts() : mate(-1), read(kReadFault), locked(0), broken(0), level(0), hold(-1), pend(0), loading(0), online(0) {}
};

/* ---- the selection: does a selected building open the window ---- */
/* mateSlot: the owner's teammate slot (-1 not a teammate's), isCage: the building's record name says cage (items.cpp BoxLockCagePod;
   1 yes, 0 no, -1 unread), keyOk: its position key was made. 1 = the window opens for it; 0 = it does not (and a window already up
   closes: the window follows the selection). */
inline int SelectOpens(int mateSlot, int isCage, int keyOk)
{
    return (mateSlot >= 0 && isCage == 1 && keyOk != 0) ? 1 : 0;
}

/* ---- what the window shows ---- */
const int kStNotMate  = 0;   /* not a teammate's cage (or not known to be): the window is not shown */
const int kStLoading  = 1;   /* a load is running */
const int kStUnread   = 2;   /* the lock could not be read */
const int kStEmpty    = 3;   /* nobody this game follows is inside */
const int kStNoLock   = 4;   /* the cage has no lock (no lock object, or level 0) */
const int kStBroken   = 5;   /* the lock is broken */
const int kStWaiting  = 6;   /* a change made here waits for the record */
const int kStNoHolder = 7;   /* no game holds the cage's area now (or the world server said this game may not write it): nothing can be sent */
const int kStLocked   = 8;   /* locked - the button unlocks */
const int kStOpen     = 9;   /* unlocked - the button locks */
const int kStOffline  = 10;  /* no link to the world now: nothing can be sent */
const int kStates     = 11;

inline int StateOf(const Facts& f)
{
    if (f.mate != 1) return kStNotMate;
    if (f.loading != 0) return kStLoading;
    if (f.read == kReadEmpty) return kStEmpty;
    if (f.read == kReadNoLock) return kStNoLock;
    if (f.read != kReadLock) return kStUnread;
    if (f.level < 1) return kStNoLock;
    if (f.broken != 0) return kStBroken;
    if (f.pend != 0) return kStWaiting;
    if (f.online == 0) return kStOffline;
    if (f.hold != 0 && f.hold != 1) return kStNoHolder;
    return f.locked != 0 ? kStLocked : kStOpen;
}
/* the button can be pressed only on a lock it can change and send now */
inline int PressableState(int st) { return (st == kStLocked || st == kStOpen) ? 1 : 0; }
inline const char* StateTag(int st)
{
    static const char* const k[kStates] = { "notMate", "loading", "unread", "empty", "noLock", "broken", "waiting", "noHolder", "locked", "open", "offline" };
    return (st >= 0 && st < kStates) ? k[st] : "?";
}

const char* const kTitle = "CAGE";
const char* const kClose = "CLOSE";
const char* const kLock = "LOCK";
const char* const kUnlock = "UNLOCK";

struct View
{
    int show;          /* 0 = no window */
    int state;         /* kSt* */
    int enabled;       /* the button can be pressed */
    int wantLocked;    /* what a press asks: 1 lock, 0 unlock (carried with the press, so a lock that changed meanwhile is not flipped back) */
    std::string status, button;
    View() : show(0), state(kStNotMate), enabled(0), wantLocked(0) {}
};
/* owner: the teammate's name ("" = not known) */
inline View ViewFor(const Facts& f, const std::string& owner)
{
    View v;
    v.state = StateOf(f);
    v.show = (v.state != kStNotMate) ? 1 : 0;
    v.enabled = PressableState(v.state);
    const int lockKnown = (f.read == kReadLock && f.level >= 1) ? 1 : 0;
    const int lockedNow = (lockKnown != 0 && f.locked != 0 && f.broken == 0) ? 1 : 0;
    v.wantLocked = lockedNow != 0 ? 0 : 1;
    v.button = lockedNow != 0 ? kUnlock : kLock;
    const std::string head = owner.empty() ? std::string("A teammate's cage.") : owner + "'s cage.";
    const std::string now = lockedNow != 0 ? "Locked." : "Unlocked.";
    std::string body;
    switch (v.state)
    {
    case kStLoading:  body = "Loading..."; break;
    case kStUnread:   body = "Its lock can't be read right now."; break;
    case kStEmpty:    body = "Nobody is inside. Its lock can be changed while someone is in it."; break;
    case kStNoLock:   body = "This cage has no lock."; break;
    case kStBroken:   body = "The lock is broken."; break;
    case kStWaiting:  body = now + " Waiting for the world to confirm..."; break;
    case kStNoHolder: body = now + " It can't be changed right now (no game holds this place). Try again in a moment."; break;
    case kStOffline:  body = now + " It can't be changed right now (no link to the world). Try again in a moment."; break;
    case kStLocked:   body = now; break;
    case kStOpen:     body = now; break;
    default:          body = ""; break;
    }
    v.status = head + (body.empty() ? std::string() : " " + body);
    return v;
}

/* ---- the press ----
   Read again at the safe point, from the facts as they are then. kPrWrite: set this game's cage lock to newLocked (the broken byte
   and the level untouched) and route that change at once (CageChangeAtEvent: the record written here, or the holder asked). kPrAlready:
   the lock already is what the press asked (it changed since the window was drawn): nothing is done. kPrRefuse: the state does not
   allow it (state says why): nothing is done. */
const int kPrWrite = 0, kPrAlready = 1, kPrRefuse = 2;
struct Press
{
    int act, state, newLocked;
    Press() : act(kPrRefuse), state(kStNotMate), newLocked(0) {}
};
inline Press PressDecide(const Facts& f, int wantLocked)
{
    Press p;
    p.state = StateOf(f);
    p.newLocked = f.locked != 0 ? 1 : 0;
    if (PressableState(p.state) == 0) { p.act = kPrRefuse; return p; }
    const int want = wantLocked != 0 ? 1 : 0;
    if (p.newLocked == want) { p.act = kPrAlready; return p; }
    p.act = kPrWrite;
    p.newLocked = want;
    return p;
}
inline const char* PressTag(int act) { return act == kPrWrite ? "write" : act == kPrAlready ? "already" : act == kPrRefuse ? "refused" : "?"; }

}   /* namespace cagebtn */

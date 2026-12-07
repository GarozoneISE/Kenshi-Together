/* src/common/gztheft.h - A TAKE FROM A SHOP COUNTER (OR ANY NPC BOX) ANOTHER GAME WRITES IS A THEFT, JUDGED ONCE, AS VANILLA JUDGES IT.
 *
 * THE ENGINE (Steam 1.0.65 bytes; 1.0.68 the same code, only rel32 bytes differ).
 *   A take out of a container through the screen - the right-click InventoryGUI::RClickAutoTrade 0x713150 and the drop
 *   placeItemFromMouse 0x714990 - asks InventoryGUI::isStealing 0x710B70 (false when the source window's owner faction has its
 *   "not real" byte Faction+0x1D0 set, or source == destination). When it is a theft it calls the thief's caught roll,
 *   Character vtable +0x298 = Character::ImStealingDoYouNotice(RootObject* victim, Item* item) 0x793C70 (1.0.68 0x794810):
 *   the watcher is the nearest active member of the box's resident squad (the furniture parent's Building+0xD0 hand); lost,
 *   the watcher's event 8 and notifyCrimeWitnessed(thief, owner faction, owner, 30, STEALING=3) run inside it and the take
 *   does not happen (TradeResult 8); won, the item is marked with the box's proper owner (the resident squad) and moves.
 *
 * WHY IT NEVER HAPPENED IN CO-OP. A box another game writes is taken from by a request: the taker's game lets the engine move the
 * item, the drain undoes that move and asks the writer (ITEM_REQUEST TAKE), and the writer hands the item over with
 * Inventory::takeItemOut - no theft check runs there. On the taker's game the roll ran against that game's view of the box,
 * whose resident squad is not a squad it runs, so no watcher was found: never caught, no crime, and no stolen mark.
 *
 * THE FIX (this header is its pure part; items.cpp the engine part).
 *   Thief's game: the roll of this game's own player character against a box this game does not write is NOT rolled here
 *   (answered "not noticed", so the engine's own move and the request road go on) - the writer rolls it, once.
 *   Writer's game: a plain TAKE (no trade, no shop window, no journal ask, not the ground) out of an NPC box, into a character the
 *   asking game owns, is rolled with the engine's own roll on this game's copy of the thief, against the box. Caught: the take is
 *   refused (nothing moves on either game); the engine already raised the watcher's event 8 here and recorded STEALING on the copy,
 *   which pvp1's capture sends to the thief's owner as a kind-1 copy write (crime.cpp) - his own game records it on his character.
 *   Not caught: the take is made and the item carries the box's resident squad as its owner (the OWN1 mark on the answer), unless it
 *   was already marked.
 *   Not a theft, never rolled: a player's box (a teammate's or one's own), a box of a player faction or a stand-in, a box of the
 *   thief's own faction, a box whose faction is "not real", a box with no faction, a trade (bought or sold through the trade window).
 *
 * Pure: no engine, no Windows header. Shared by the plugin (items.cpp) and the offline suite (src/coop-test). C++03. */
#pragma once

#include <cstring>

namespace gztheft {

/* ---- the writer's question: is this TAKE a theft to roll? ---- */
struct TakeFacts
{
    int dir;              /* the request's direction: 0 take */
    int ownerIsBox;       /* ownerUid == 0: the owner half is a storage box */
    int groundKey;        /* the box key names the ground, not a box */
    int trade;            /* the request's trade kind (1 purchase, 2 sale; 0 none) */
    int shopWindow;       /* the request carries a shop trade block (shop.has) */
    int journalAsk;       /* askId != 0: a journalled change of a player's box handed over */
    int takerUid;         /* the taker character's uid (0 = the taker half is a box) */
    int takerOwnedByAsker;/* the taker uid is a character the asking game owns */
    int takerHere;        /* this game has the taker's copy spawned */
    int playerBox;        /* the box is a player's box (BoxIsPlayerBoxAt) */
    int boxFactionKnown;  /* the box's owner faction read and not null */
    int boxFactionPlayers;/* that faction is any player's faction (own, a stand-in, a stand-in record) */
    int boxFactionNotReal;/* its byte Faction+0x1D0 ("not real") is set - isStealing's own false */
    int sameFaction;      /* the box's faction is the thief copy's own faction */
    TakeFacts() : dir(-1), ownerIsBox(0), groundKey(0), trade(0), shopWindow(0), journalAsk(0), takerUid(0), takerOwnedByAsker(0),
                  takerHere(0), playerBox(0), boxFactionKnown(0), boxFactionPlayers(0), boxFactionNotReal(0), sameFaction(0) {}
};

/* the answers; kRoll is the only one that rolls. Each "not" answer names its cause for the counters / lines. */
const int kRoll = 0, kNotTake = 1, kNotBox = 2, kNotGround = 3, kNotTrade = 4, kNotJournal = 5, kNotIntoChar = 6, kNotAskersChar = 7,
          kNotCopyHere = 8, kNotPlayerBox = 9, kNotNoFaction = 10, kNotPlayersFaction = 11, kNotNotReal = 12, kNotOwnFaction = 13;
const int kJudgeCount = 14;

inline int Judge(const TakeFacts& f)
{
    if (f.dir != 0) return kNotTake;
    if (f.ownerIsBox == 0) return kNotBox;
    if (f.groundKey != 0) return kNotGround;
    if (f.trade != 0 || f.shopWindow != 0) return kNotTrade;   /* the trade window: bought or sold, never stolen */
    if (f.journalAsk != 0) return kNotJournal;
    if (f.takerUid == 0) return kNotIntoChar;                  /* box to box: no thief */
    if (f.takerOwnedByAsker == 0) return kNotAskersChar;
    if (f.takerHere == 0) return kNotCopyHere;
    if (f.playerBox != 0) return kNotPlayerBox;                /* a teammate's or one's own box */
    if (f.boxFactionKnown == 0) return kNotNoFaction;
    if (f.boxFactionPlayers != 0) return kNotPlayersFaction;
    if (f.boxFactionNotReal != 0) return kNotNotReal;          /* isStealing 0x710C40: the owner faction's "not real" byte */
    if (f.sameFaction != 0) return kNotOwnFaction;
    return kRoll;
}
inline const char* JudgeName(int j)
{
    static const char* const n[kJudgeCount] = { "roll", "notTake", "notBox", "ground", "trade", "journal", "intoBox", "notAskersChar",
                                                "noCopyHere", "playerBox", "noFaction", "playersFaction", "notReal", "ownFaction" };
    return (j >= 0 && j < kJudgeCount) ? n[j] : "?";
}

/* ---- after the roll (or without one) ---- */
const int kOutTake = 0;          /* no theft judged: the take goes on as before */
const int kOutTakeStolen = 1;    /* rolled, not noticed: the take goes on, the item marked with the box's owner */
const int kOutRefuseCaught = 2;  /* rolled, noticed: refused, nothing moves (the engine raised the watcher and the crime) */
const int kOutTakeNoRoll = 3;    /* a theft, but the roll could not be called here (no verified address, or it faulted) */
/* judged: Judge's answer; rollCalled: the roll was called and returned; caught: its answer */
inline int Outcome(int judged, int rollCalled, int caught)
{
    if (judged != kRoll) return kOutTake;
    if (rollCalled == 0) return kOutTakeNoRoll;
    return caught != 0 ? kOutRefuseCaught : kOutTakeStolen;
}
/* the mark on the answer: only after a won roll, only on an item not already marked, and only with an owner to name (the box's
   resident squad hand read and real) - the engine's own findProperOwner(RootObject*) answers a box with that hand */
inline int MarkAfterTake(int outcome, int itemAlreadyMarked, int boxOwnerHandReal)
{
    return (outcome == kOutTakeStolen && itemAlreadyMarked == 0 && boxOwnerHandReal != 0) ? 1 : 0;
}

/* ---- the thief's game: the engine asks this game's roll ---- */
const int kThiefRoll = 0;          /* the original roll runs, as before */
const int kThiefWriterRolls = 1;   /* answered "not noticed" here; the box's writer rolls it when the take reaches it */
/* onMain: the main thread; thiefMine: this game owns the thief; thiefPlayer: a player's character (its faction is this game's own
   player faction); victimBuilding: the victim is a building (its handle's type BUILDING, a real ticket); haveKey: the box key was
   built; writerMine: this game writes that box (ItBoxVerdict kBoxMine) */
inline int ThiefDecide(int onMain, int thiefMine, int thiefPlayer, int victimBuilding, int haveKey, int writerMine)
{
    if (onMain == 0 || thiefMine == 0 || thiefPlayer == 0 || victimBuilding == 0 || haveKey == 0) return kThiefRoll;
    return writerMine != 0 ? kThiefRoll : kThiefWriterRolls;
}

/* ---- where the roll is ---- */
/* The roll's entry is not a table row of its own: it is reached from the verified row TheftCaughtEv2FRet (a return address inside
   the roll), kRollFromEv2FRet bytes after the entry in both Steam builds (1.0.65 0x793D00 - 0x793C70, 1.0.68 0x7948A0 - 0x794810),
   and is used only when the 16 bytes there are the roll's own prologue (the same in both builds). */
const unsigned long long kRollFromEv2FRet = 0x90ull;
const size_t kRollProbeLen = 16;
static const unsigned char kRollPrologue[16] = { 0x40, 0x56, 0x41, 0x54, 0x48, 0x83, 0xEC, 0x58, 0x4C, 0x8B, 0xE2, 0x48, 0x8B, 0xF1, 0x48, 0x85 };
/* the entry's rva from the row's rva; 0 when the row is unbound or too small */
inline unsigned long long RollRva(unsigned long long ev2fRetRva)
{
    return (ev2fRetRva > kRollFromEv2FRet) ? ev2fRetRva - kRollFromEv2FRet : 0ull;
}
/* 1 = the bytes at the entry are the roll's own prologue */
inline int RollBytesOk(const unsigned char* b, size_t n)
{
    if (b == 0 || n < kRollProbeLen) return 0;
    return std::memcmp(b, kRollPrologue, kRollProbeLen) == 0 ? 1 : 0;
}
/* the writer calls the copy's own vtable slot +0x298 only when it IS the verified entry (another class's override is never called) */
inline int SlotIsRoll(unsigned long long slotTarget, unsigned long long verifiedEntry)
{
    return (verifiedEntry != 0ull && slotTarget == verifiedEntry) ? 1 : 0;
}
const int kVtImStealing = 0x298;   /* Character::ImStealingDoYouNotice - the slot RClickAutoTrade calls (0x7134C5) */

/* ---- a handle's type, read as words (the RootObjectBase handle's five id words: type, container, stamp, index, serial) ---- */
const unsigned int kHandTypeBuilding = 0u;    /* itemType BUILDING */
/* 1 = a building: type BUILDING with a real ticket (a zeroed handle also reads type 0, and is not one) */
inline int HandIsBuilding(const unsigned int* w5)
{
    if (w5 == 0) return 0;
    return (w5[0] == kHandTypeBuilding && !(w5[3] == 0u && w5[4] == 0u)) ? 1 : 0;
}

}   // namespace gztheft

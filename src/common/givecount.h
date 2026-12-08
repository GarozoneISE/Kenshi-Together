/* givecount.h - cause-sac (2026-12-08, guard G21): A GIVE CARRIES THE UNITS ITS OBJECT REALLY HOLDS, AND A GIVE NO GESTURE EXPLAINS
 * IS REFUSED.
 *
 * THE INCIDENT (host log 2026-12-08, 195.4 to 197.9 and 218 to 220.6). Five single dried meat taken by shift + right-click from the
 * friend's food box into Rin's worn pack, each placed and settled yes. About 2 s later, with no click, Kenshi's own storing (Rin's
 * current goal targeted that very box: 'Pille(26)->bld 882...', and earlier 'Se debarrasse de ressources(242)') moved the five back
 * out of the pack into the food box: the first object (606) was filed in an empty square, the next three (607 to 609) were MERGED
 * onto it by the engine's addItem (their destroy said 'addItem'; the record's stack holds 4), the fifth (610) took a square of its
 * own. The drain paired 606's remove and add by pointer, and 610's: two GIVES, each asking the REMOVE's count, 1. The T-932 let-go
 * that hands such a dump to the net (one give per object) never runs in a pack. So the give for 606 asked 1 while its put-back,
 * then its escrow, held 4: on the yes the escrow (4) was destroyed and the friend's game built 1. 607 to 609's removals went out as
 * Rin's own; their merges onto 606 in the friend's box were consumed as the drop's. Five units left Rin, two reached the box.
 *
 * THE RULES.
 *   RiseUnits    : the units one merge onto the give's landed object brought from another object of ours (its rise, else that
 *                  object's own loss).
 *   UnitsAtSend  : what a whole-object give asks. The REMOVE's count, unless the object now holds exactly that count PLUS the units
 *                  merged onto it from other objects of ours in the same pass (and no stack of theirs was folded in): then the live
 *                  count - the units ride with the give and are conserved.
 *   EscrowWhole  : the whole object is lifted into escrow (and destroyed on the yes) only when it holds exactly the asked units (a
 *                  count that does not read is no evidence: today's road). Otherwise it stays in our inventory until the answer, and
 *                  a yes takes exactly the asked units off it.
 *   NoGestureGive: a give made with no click and no held drag (a same-pass pointer pair, a net row) out of our own character stands
 *                  only when the giver's current goal explains it: a goal on that very container (or that character), a held job,
 *                  a goal of the AI's own lists, or a storing goal (kStoreTasks). Anything else is refused: the engine's move is
 *                  undone, the item stays with the giver, an incident line is written.
 *   RefuseRepublish: after such a refusal, the other games are told the giver's square again when what stands there now is not
 *                  what they last heard (another count, or another square).
 *
 * G27 (2026-12-08): the refusal reason a box's writer sends, the refusal loop's pause, the recent goal - see the block below.
 *
 * PURE: shared with the offline suite. C++03 (VS2010 v100).
 */
#ifndef SW_GIVECOUNT_H
#define SW_GIVECOUNT_H

namespace givecount {

/* One merge onto the give's landed object, tied to another object of ours that left the giver in the same pass: its rise when the
   count before it was read (riseQtyBefore > 0), else the units that object lost (otherLoss). 0 = nothing known. */
inline int RiseUnits(int riseQty, int riseQtyBefore, int otherLoss)
{
    if (riseQtyBefore > 0 && riseQty > riseQtyBefore) return riseQty - riseQtyBefore;
    return (otherLoss > 0) ? otherLoss : 0;
}

/* The units a whole-object give asks. asked: the REMOVE's count; live: the put-back object's count now (0 = unread); oursMerged: the
   units merged onto it from other objects of ours this pass; dropMerged: a stack of theirs was folded into it (the merge rest road
   takes back only our carried units). */
inline int UnitsAtSend(int asked, int live, int oursMerged, int dropMerged)
{
    if (asked <= 0 || live <= 0 || live == asked) return asked;
    if (dropMerged == 0 && oursMerged > 0 && live == asked + oursMerged) return live;
    return asked;
}

/* 1 = the whole object goes into the give's escrow: it holds exactly the asked units, or its count (or the asked one) could not be read -
   no evidence of a difference, so today's road stands (an item with no readable count is one object). 0 = the counts differ. */
inline int EscrowWhole(int live, int asked)
{
    if (live <= 0 || asked <= 0) return 1;
    return (live == asked) ? 1 : 0;
}

/* Storing goals: the engine moves the giver's items into a storage container by itself. 242 'Se debarrasse de ressources' (seen in the
   host log of 2026-12-08 at 189.039, two seconds before a dump into the friend's food box). */
/* 87 'Utilise machine': a worker on a standing machine job (a mine, a farm, a crafting bench) carries its output to a storage by itself
   with this goal still current, aimed at the machine and not the box (2026-12-08, Clank at the copper mine, source=orphan). */
const int kStoreTasks[] = { 242, 87 };
inline int IsStoreTask(int type)
{
    for (int i = 0; i < (int)(sizeof(kStoreTasks) / sizeof(kStoreTasks[0])); ++i)
        if (type > 0 && type == kStoreTasks[i]) return 1;
    return 0;
}

/* The verdict on a give no click explains. kNgNotJudged: not a give from our own character with no gesture (another road judges it). */
enum { kNgRefuse = 0, kNgTarget = 1, kNgJob = 2, kNgOwn = 3, kNgStore = 4, kNgNotJudged = 5 };
inline int NoGestureGive(int noGesture, int fromOurCharacter, int hasCur, int curType, int sourceIsJob, int sourceIsOwn, int targetsDest)
{
    if (noGesture == 0 || fromOurCharacter == 0) return kNgNotJudged;
    if (hasCur == 0 || curType <= 0) return kNgRefuse;
    if (targetsDest != 0) return kNgTarget;
    if (sourceIsJob != 0) return kNgJob;
    if (sourceIsOwn != 0) return kNgOwn;
    if (IsStoreTask(curType) != 0) return kNgStore;
    return kNgRefuse;
}
inline const char* NoGestureWord(int v)
{
    switch (v)
    {
        case kNgTarget: return "its goal is on that container";
        case kNgJob: return "a held job";
        case kNgOwn: return "a goal of the AI's own lists";
        case kNgStore: return "a storing goal";
        case kNgNotJudged: return "not judged";
        default: return "nothing explains it";
    }
}

/* After a refused give: 1 = tell the other games the giver's square again (remove what they last heard, add what stands now). */
inline int RefuseRepublish(int live, int asked, int sameSquare)
{
    return (live != asked || sameSquare == 0) ? 1 : 0;
}

/* The lines of this rule: the first 40 of each kind, then one in 100 (the counters keep counting). */
inline int SayNth(long long n) { return (n <= 40 || (n % 100) == 0) ? 1 : 0; }

/* ======================== G27 (2026-12-08): DEPOSITS REFUSED BY THE GAME THAT WRITES A BOX ========================
 * THE INCIDENT (host log 2026-12-08, 6330.9 to 6400). Rin (uid 26630, the host's) has goal 242 'Se debarrasse de ressources'; Kenshi's
 * own storing puts her raw meat into a campfire of the friend's zone (box '16848-nodes_otto1.mod@20,32@...', section 'in1', cell 0,0).
 * The first five single units stood. Then every give asked x5 (a whole stack of hers) while the fire's input cell, capped at 5 units
 * by the engine (the host's own copy shows 'stack 3 -> 5' there), had room for 0 to 2: the writer's box road (ItOwnerGive ->
 * ItGiveFullMerge, coopgive::GiveFullAction: room < qty -> kFmNoRoom) refused placeFailed, all or nothing. The escrow went back,
 * the engine tried again at once: 1096 refusals in 60 s, the meat "teleporting" between the pack and the fire. Between two goals the
 * plan read "(none)" and G21 refused the give itself. Nothing was lost (the escrow came back each time).
 *
 * THE RULES.
 *   Refusal reason (kRw*): the writer names why it refused a character / box request. It rides the ITEM_CONFIRM's price field, which a
 *                  refusal of a request with no trade never used (WirePrice / WireWhy): no protocol change - an older writer sends 0
 *                  ("no reason given"), an older asker reads a price it never looks at on a refusal.
 *   Refusal loop (Loop*): kLoopK refusals of the same (character, box, item) within kLoopWindowMs pause that character's give with no
 *                  click into that box for kLoopPauseMs (doubled at each new pause, at most kLoopPauseMaxMs): it is refused here, with
 *                  no ask, and the item stays with the character. A yes for the same three clears the row. A click is never paused.
 *   Recent goal (GoalMemo*): a character whose give was explained by a storing goal or a held job less than kRecentGoalMs ago is
 *                  judged by that goal while its plan reads no goal (the engine between two goals): kNgRecent.
 */
enum { kNgRecent = 6, kNgPaused = 7 };
inline const char* NoGestureWordG27(int v)
{
    if (v == kNgRecent) return "a storing or work goal a moment ago (the plan reads no goal between two goals)";
    if (v == kNgPaused) return "paused: the box's writer refused this deposit again and again";
    return NoGestureWord(v);
}

/* ---- the refusal reason the writer sends (ITEM_CONFIRM ok 0, no trade) ---- */
enum
{
    kRwNone = 0, kRwBadDir = 1, kRwRequesterNotOwner = 2, kRwTakerSlot = 3, kRwBusy = 4, kRwWrongPack = 5, kRwBagNoPath = 6,
    kRwPosFault = 7, kRwNotHolder = 8, kRwTestLever = 9, kRwPolicy = 10, kRwShopMismatch = 11, kRwShopNotCounter = 12, kRwNoItem = 13,
    kRwShort = 14, kRwUnreadable = 15, kRwCreateFailed = 16, kRwPlaceFailed = 17, kRwOutOfRange = 18, kRwFault = 19, kRwWrongItem = 20,
    kRwShadowed = 21, kRwTheft = 22, kRwNotReached = 23, kRwAfterMove = 24, kRwNoRoom = 25, kRwNoSquare = 26, kRwOther = 27,
    kRwCount = 28
};
/* The number of watch counters (items.cpp ItReqRecvWatch::Take, kReqWhyN): their order is the order of kRwBadDir .. kRwShadowed. */
const int kRwWatchN = 21;
inline const char* RefuseWhyName(int w)
{
    static const char* const k[kRwCount] = {
        "no reason given (an older game)", "badDir (bad direction, or the game was not ready)", "requesterNotOwner (the asker does not run the taker)",
        "takerSlot", "busy (the writer's exchange table is full - ask again)", "wrongPack", "bagNoPath (no such pack there)",
        "posFault (the box's position did not read)", "notHolder (that game does not hold the box's area)", "testLever (TEST-ONLY)",
        "accessPolicy", "shopTradeMismatch", "shopNotACounter", "noItemAtCell", "short (fewer units than asked)", "unreadable",
        "createFailed", "placeFailed (no room)", "outOfRange", "fault", "wrongItem", "bagShadowed", "theftCaught",
        "notReached (the box or its section did not resolve there)", "refused after the move (the hand-over record, or the answer)",
        "noRoom (the matching stack there has no room for every unit asked: a stack limit, all or nothing)",
        "noFreeSquare (no free square and no matching stack)", "other refusal" };
    return (w >= 0 && w < kRwCount) ? k[w] : "unknown reason";
}
/* The writer's reason, from its watch: riseIdx the first watch counter that rose (-1 none); fullNoRoom / fullNoStack: a box give with
   no free square found a stack without room for every unit / no matching stack (coopgive::kFmNoRoom / kFmNoStack); refCode the give or
   take's own refusal code (0 none), theft 1 = that code is the theft refusal; cellRead: the asked cell was reached. */
inline int WatchWhy(int riseIdx, int fullNoRoom, int fullNoStack, int refCode, int theft, int cellRead)
{
    if (riseIdx >= 0 && riseIdx < kRwWatchN)
    {
        const int w = riseIdx + 1;
        if (w == kRwPlaceFailed && fullNoRoom != 0) return kRwNoRoom;
        if (w == kRwPlaceFailed && fullNoStack != 0) return kRwNoSquare;
        return w;
    }
    if (theft != 0) return kRwTheft;
    if (refCode != 0) return kRwOther;
    return (cellRead != 0) ? kRwAfterMove : kRwNotReached;
}
/* The price field on the wire. A refusal of a request with no trade carries the reason there (it carried 0 and no asker reads it). */
inline int WirePrice(int ok, int trade, int price, int why)
{
    if (ok == 0 && trade == 0 && why > 0 && why < kRwCount) return why;
    return price;
}
/* What a refusal's price field says: the reason (0 = none given, or not a refusal with no trade). */
inline int WireWhy(int ok, int trade, int price)
{
    return (ok == 0 && trade == 0 && price > 0 && price < kRwCount) ? price : 0;
}

/* ---- the refusal loop ---- */
const int kLoopK = 3;
const unsigned int kLoopWindowMs = 10000u;
const unsigned int kLoopPauseMs = 30000u;
const unsigned int kLoopPauseMaxMs = 120000u;
struct LoopRow
{
    int used;
    unsigned int uid, box, sid;   /* the character, the box key's and the item's hashes (Fnv) */
    int count;                    /* refusals in the current window */
    unsigned int firstMs;         /* the window's first refusal */
    unsigned int pauseUntil;      /* 0 = not paused */
    int pauses;                   /* pauses since the last yes (the next one is longer) */
    int lastWhy;                  /* the last refusal's reason (kRw*) */
};
inline unsigned int Fnv(const char* s)
{
    unsigned int h = 2166136261u;
    if (s != 0) for (; *s != 0; ++s) { h ^= (unsigned int)(unsigned char)*s; h *= 16777619u; }
    return h;
}
inline LoopRow LoopRowEmpty() { LoopRow z = { 0, 0u, 0u, 0u, 0, 0u, 0u, 0, 0 }; return z; }
inline void LoopClear(LoopRow* t, int n) { for (int i = 0; i < n; ++i) t[i] = LoopRowEmpty(); }
inline int LoopFind(const LoopRow* t, int n, unsigned int uid, unsigned int box, unsigned int sid)
{
    for (int i = 0; i < n; ++i) if (t[i].used != 0 && t[i].uid == uid && t[i].box == box && t[i].sid == sid) return i;
    return -1;
}
/* 1 = paused now (wrap-safe on a 32-bit millisecond clock). */
inline int LoopRowPaused(const LoopRow& r, unsigned int nowMs)
{
    return (r.used != 0 && r.pauseUntil != 0u && (int)(r.pauseUntil - nowMs) > 0) ? 1 : 0;
}
inline int LoopPaused(const LoopRow* t, int n, unsigned int uid, unsigned int box, unsigned int sid, unsigned int nowMs)
{
    const int i = LoopFind(t, n, uid, box, sid);
    return (i >= 0) ? LoopRowPaused(t[i], nowMs) : 0;
}
/* The pause the next one lasts: kLoopPauseMs doubled for each earlier pause since the last yes, at most kLoopPauseMaxMs. */
inline unsigned int LoopPauseLen(int pausesBefore)
{
    unsigned int len = kLoopPauseMs;
    for (int i = 0; i < pausesBefore && len < kLoopPauseMaxMs; ++i) len *= 2u;
    return (len > kLoopPauseMaxMs) ? kLoopPauseMaxMs : len;
}
/* A refusal of a give from character uid into box for item sid. Returns the pause it starts in ms (0 = none starts: fewer than kLoopK
   in the window, or the row is paused already - a refusal still in flight neither lengthens nor restarts a pause). A full table
   replaces its oldest row. */
inline unsigned int LoopNoteRefused(LoopRow* t, int n, unsigned int uid, unsigned int box, unsigned int sid, int why, unsigned int nowMs)
{
    if (n <= 0) return 0u;
    int i = LoopFind(t, n, uid, box, sid);
    if (i < 0)
    {
        for (int k = 0; k < n && i < 0; ++k) if (t[k].used == 0) i = k;
        if (i < 0) { i = 0; for (int k = 1; k < n; ++k) if ((int)(t[k].firstMs - t[i].firstMs) < 0) i = k; }
        LoopRow z = { 1, uid, box, sid, 0, nowMs, 0u, 0, 0 };
        t[i] = z;
    }
    LoopRow& r = t[i];
    r.lastWhy = why;
    if (LoopRowPaused(r, nowMs) != 0) return 0u;
    if (r.pauseUntil != 0u) { r.pauseUntil = 0u; r.count = 0; }   /* the pause is over: a new window */
    if (r.count == 0 || nowMs - r.firstMs > kLoopWindowMs) { r.count = 0; r.firstMs = nowMs; }
    ++r.count;
    if (r.count < kLoopK) return 0u;
    const unsigned int len = LoopPauseLen(r.pauses);
    r.pauseUntil = nowMs + len;
    if (r.pauseUntil == 0u) r.pauseUntil = 1u;
    ++r.pauses;
    r.count = 0;
    return len;
}
/* A yes for the same three: the row goes (no pause, no count, the next pause starts short again). */
inline void LoopNoteYes(LoopRow* t, int n, unsigned int uid, unsigned int box, unsigned int sid)
{
    const int i = LoopFind(t, n, uid, box, sid);
    if (i >= 0) t[i] = LoopRowEmpty();
}
/* The verdict once the pause is asked: an allowing verdict on a paused (character, box, item) becomes kNgPaused; a refusal, a click
   (kNgNotJudged) and anything else stand. */
inline int PauseVerdict(int ng, int paused)
{
    if (paused == 0) return ng;
    return (ng == kNgTarget || ng == kNgJob || ng == kNgOwn || ng == kNgStore || ng == kNgRecent) ? kNgPaused : ng;
}

/* ---- the recent goal ---- */
const unsigned int kRecentGoalMs = 3000u;
struct GoalMemo { int used; unsigned int uid; int type; int verdict; unsigned int atMs; };
inline GoalMemo GoalMemoEmpty() { GoalMemo z = { 0, 0u, 0, 0, 0u }; return z; }
inline void GoalMemoClear(GoalMemo* t, int n) { for (int i = 0; i < n; ++i) t[i] = GoalMemoEmpty(); }
/* A give that a storing goal or a held job explained (kNgStore / kNgJob) is remembered for its character; nothing else is. */
inline void GoalMemoNote(GoalMemo* t, int n, unsigned int uid, int verdict, int type, unsigned int nowMs)
{
    if (n <= 0 || uid == 0u || (verdict != kNgStore && verdict != kNgJob)) return;
    int i = -1;
    for (int k = 0; k < n && i < 0; ++k) if (t[k].used != 0 && t[k].uid == uid) i = k;
    for (int k = 0; k < n && i < 0; ++k) if (t[k].used == 0) i = k;
    if (i < 0) { i = 0; for (int k = 1; k < n; ++k) if ((int)(t[k].atMs - t[i].atMs) < 0) i = k; }
    GoalMemo m = { 1, uid, type, verdict, nowMs };
    t[i] = m;
}
/* 1 = uid's give was explained by such a goal at most kRecentGoalMs ago (*typeOut: that goal's type). */
inline int GoalMemoRecent(const GoalMemo* t, int n, unsigned int uid, unsigned int nowMs, int* typeOut)
{
    for (int k = 0; k < n; ++k)
        if (t[k].used != 0 && t[k].uid == uid && uid != 0u && nowMs - t[k].atMs <= kRecentGoalMs)
        { if (typeOut != 0) *typeOut = t[k].type; return 1; }
    return 0;
}
/* The verdict once the memory is asked: a refusal because the plan reads no goal becomes kNgRecent when the memory holds one. A
   refusal of a real goal that explains nothing stands (the memory is only for the moment between two goals). */
inline int RecentVerdict(int ng, int hasCur, int curType, int recent)
{
    if (ng == kNgRefuse && (hasCur == 0 || curType <= 0) && recent != 0) return kNgRecent;
    return ng;
}

}   /* namespace givecount */
#endif

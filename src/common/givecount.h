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

}   /* namespace givecount */
#endif

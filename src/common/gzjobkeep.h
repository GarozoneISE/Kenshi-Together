#pragma once
/* src/common/gzjobkeep.h - gz-jobkeep (2026-12-08): A STANDING JOB KEPT ACROSS AN AREA REBUILT FROM THE BASE WORLD.
 *
 * THE REPORT (host log 2026-12-08). The host shift + right-clicked a world copper mine (a ProductionBuilding nobody owned, town
 * 'Nowhere', 42249-gamedata.base@20,31): the engine's addJobSelectedCharacters took the standing job ("[JOBS] shift-job ... standing
 * 1 -> 2: added") and made the mine this player's. Later the camera went to another character; when it came back the area 20.31 was
 * loaded again with nothing saved for it ("[ZONE] EMPTY zone.20.31 ... Kenshi builds the base area"), so the mine was a NEW object
 * (owner nobody again) and the engine dropped the job whose target no longer existed. In the base game the area's file keeps the
 * claim and the job.
 *
 * THE KEEPER (build.cpp BdJobKeepTick, MAIN THREAD, about once a second, this game's own player characters only). Each character's
 * standing jobs on a BUILDING are remembered: the job's type and target hand, the building's position key and pointer, and whether it
 * was this player's. When a remembered job leaves a character (GoneStep):
 *   - its building is still the same object in a loaded area: the player (or the game) removed the job on purpose - forgotten;
 *   - its key finds nothing in a complete search of a loaded area: the building is gone (dismantled, destroyed) - forgotten;
 *   - otherwise (the area is not loaded, or its key names another object): lost to an area reload - kept pending.
 * A pending job (PendingStep) waits for the engine's writes, this world's copy list, the area's own "loaded" byte and the key's new
 * object seen on two passes in a row; then, when the character does not already hold that job: a building that was this player's and
 * is now nobody's (no copy row, not another player's, in 'Nowhere' or no town) is given back to this player's faction, and the job
 * is added again through the engine's own addJob as a standing job (a world resource node is never given an owner: owner
 * decision 1444). Another player's piece (or one whose owner cannot be read as nobody's or this player's) is never touched. A
 * pending job expires after kExpireMs, and goes with its character (gone, dead, or no longer this game's). Pure decisions only; the
 * reads and the engine calls are build.cpp's.
 */

namespace gzjobkeep {

const unsigned int kPeriodMs = 1000;      /* the keeper's pass */
const unsigned int kExpireMs = 600000;    /* a pending job waits this long (10 minutes), then is dropped */
const int kCharsCap = 32;                 /* own characters read per pass */
const int kJobsPerChar = 8;               /* standing jobs read per character (coopjobs::kJobsPerCharCap) */
const int kEntriesCap = 64;               /* remembered jobs at once (present and pending); past it new jobs are not remembered (counted) */
const int kSettlePasses = 2;              /* the key's new object seen on this many passes in a row before it is acted on */
const long long kLineCap = 100;           /* [JOBS] job kept lines a launch; past it counted only */

/* the target's owner as the keeper needs it (build.cpp maps coopown's classes onto these) */
const int kOwUnread = -1, kOwNobody = 0, kOwMe = 1, kOwOther = 2;

/* SameJob: the job a character holds now is the remembered one - the same task type and the same target hand (its type, index and
   serial: the three fields spawn.cpp StandingJobsRead tells a building hand by). A hand with index and serial both 0 names nothing. */
inline int SameJob(int typeA, const unsigned int* handA, int typeB, const unsigned int* handB)
{
    if (handA == 0 || handB == 0 || typeA != typeB) return 0;
    if (handA[3] == 0 && handA[4] == 0) return 0;
    return (handA[0] == handB[0] && handA[3] == handB[3] && handA[4] == handB[4]) ? 1 : 0;
}
/* SameObject: the object the key names now is the remembered building - the same pointer AND the same hand (a freed building's
   address taken by the rebuilt one carries a new serial) */
inline int SameObject(const void* now, const void* was, const unsigned int* handNow, const unsigned int* handWas)
{
    if (now == 0 || was == 0 || now != was || handNow == 0 || handWas == 0) return 0;
    return (handNow[0] == handWas[0] && handNow[3] == handWas[3] && handNow[4] == handWas[4]) ? 1 : 0;
}

/* GoneStep(areaLoaded, resolved, sameObject, searchComplete): a remembered job is no longer on its character.
   areaLoaded = the area's own "loaded" byte at the building's spot; resolved = the key names a live building; sameObject = that
   building is the remembered one (SameObject); searchComplete = the key's search was complete and found nothing (kObjKeyNone). */
const int kGoneForget = 1, kGoneDestroyed = 2, kGonePending = 3;
inline int GoneStep(int areaLoaded, int resolved, int sameObject, int searchComplete)
{
    if (areaLoaded == 0) return kGonePending;                          /* the area went away: its building with it */
    if (resolved != 0 && sameObject != 0) return kGoneForget;          /* the building stands, the job was removed */
    if (resolved == 0 && searchComplete != 0) return kGoneDestroyed;   /* nothing at the key in a loaded area */
    return kGonePending;                                               /* another object at the key, or an unsure search */
}
inline const char* GoneWord(int s)
{
    switch (s)
    {
    case kGoneForget: return "forgotten - its building is still the same object: the job was removed on purpose";
    case kGoneDestroyed: return "forgotten - its building is gone from a loaded area (dismantled or destroyed)";
    case kGonePending: return "kept pending - lost to an area reload (the area went away, or its key names a new object)";
    default: return "?";
    }
}

/* PendingStep: one pass over a pending job, in this order.
   charOk = the character is here, alive and this game's; ageMs = since the job was lost; writesOk = the engine's writes are not
   blocked, this world's copy list is read, this player's faction is known; resolved = the key names a live building; sameObject = it
   is the remembered building; areaLoaded = the area's own "loaded" byte at the spot; settledPasses = passes in a row the key named
   that same new object; hasJob = the character already holds a standing job on it; owner = kOw*; copyRow = a copy row or copy-list
   entry at the key (another player's piece); wasMine = the remembered building was this player's; townOk = the new building's town
   is 'Nowhere' or none (never a town's building); worldNode = it is a world resource node (owner decision 1444: a rock is never
   owned - T-1222 skips the job set-up's claim of one, and its job runs without an owner), so it is never given back. */
const int kPdWait = 0, kPdDropChar = 1, kPdExpire = 2, kPdForget = 3, kPdAlready = 4, kPdRefuse = 5, kPdRestore = 6, kPdRestoreGive = 7;
inline int PendingStep(int charOk, unsigned int ageMs, int writesOk, int resolved, int sameObject, int areaLoaded, int settledPasses,
                       int hasJob, int owner, int copyRow, int wasMine, int townOk, int worldNode)
{
    if (charOk == 0) return kPdDropChar;
    if (ageMs >= kExpireMs) return kPdExpire;
    if (writesOk == 0 || resolved == 0) return kPdWait;
    if (sameObject != 0) return kPdForget;                             /* the same building came back: its job was removed on purpose */
    if (areaLoaded == 0 || settledPasses < kSettlePasses) return kPdWait;
    if (hasJob != 0) return kPdAlready;
    if (owner == kOwUnread) return kPdWait;
    if (copyRow != 0 || owner == kOwOther) return kPdRefuse;           /* another player's piece: never claimed, never given a job here */
    if (owner == kOwNobody && wasMine != 0 && townOk != 0 && worldNode == 0) return kPdRestoreGive;
    return kPdRestore;                                                 /* this player's already, or nobody's and not given back */
}
inline const char* PendingWord(int s)
{
    switch (s)
    {
    case kPdWait: return "waiting";
    case kPdDropChar: return "dropped - the character is gone, dead or no longer this game's";
    case kPdExpire: return "dropped - not restored in 10 minutes";
    case kPdForget: return "forgotten - the same building came back without the job: it was removed on purpose";
    case kPdAlready: return "done - the character already holds the job on the new building";
    case kPdRefuse: return "dropped - the key names another player's piece: never claimed";
    case kPdRestore: return "restore - the job is added again (the owner left as it is)";
    case kPdRestoreGive: return "restore - the building is given back to this player, then the job is added again";
    default: return "?";
    }
}
/* the age of a pending job, safe across GetTickCount's wrap */
inline unsigned int AgeMs(unsigned int now, unsigned int lostAt) { return now - lostAt; }
/* the pass is due: none yet (at 0) or kPeriodMs since the last */
inline int PassDue(unsigned int now, unsigned int lastAt) { return (lastAt == 0 || now - lastAt >= kPeriodMs) ? 1 : 0; }
inline int SayDue(long long n) { return (n >= 1 && n <= kLineCap) ? 1 : 0; }

} // namespace gzjobkeep

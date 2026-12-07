#pragma once
// ONE PERSON LOADS ONCE. A squad's stored record (the engine's .platoon file the world server keeps) lists its members by engine
// handle and uid (uidkeep.h, "mp uid keep"). The engine can move a person out of that squad while the record still lists them: the
// first case seen (2026-12-07, a caged prisoner) is a load that put the prisoner of squad A into a new squad B (the engine's own
// split, B born at the load) and left A empty, so A's copy went away while A's record, written at the end of the last session,
// still listed the prisoner. The kept-records sweep then found no copy of A and built A again from that record - a second body of
// the same person in the same cage (same handle, the record's uid), beside the first (a fresh uid, in B).
//
// The rule here: a squad copy is not built from its record, nor woken, while a person its record lists already has a live body on
// this game in ANOTHER squad (by the uid the record lists, or by the engine handle the body was registered with). Nothing is killed
// or deleted: the record stays as it is (not built in this world, or its copy not woken - its people never built), so no body,
// a player's or anyone's, is ever removed by this rule.
//
// The pure half: the per-person answer and the verdict. No engine, no disk, no clock - the plugin (store.cpp, spawn.cpp) and the
// offline suite compile this same code.

namespace onebody {

// One listed person. bodyLive: a live registered body here answers to the listed uid or handle. bodySquadRead: that body's squad id
// read (1) or not (0 / -1). bodySquadSame: the id read is the record's own squad id (the squad's own copy, not a second body).
// 1 = the person already stands here in another squad. A body whose squad does not read is NOT counted (a stale row of a body the
// engine has just freed reads garbage - refusing a wake on that would hide a squad for nothing).
inline int PersonHereElsewhere(int bodyLive, int bodySquadRead, int bodySquadSame)
{
    if (bodyLive == 0) return 0;
    if (bodySquadRead != 1) return 0;
    return bodySquadSame != 0 ? 0 : 1;
}

enum { kBuild = 0, kRefuseAllHere = 1, kRefuseSomeHere = 2 };

// The verdict for a record: listRead (uidkeep list: 1 read, 0 none, -1 unreadable), listed (entries in it), hereElsewhere (entries
// PersonHereElsewhere answered 1 for). No list, an empty list, or nobody here: built / woken as before. Everyone listed here: the
// record is wholly stale. Some here: still refused - one person loads once comes before the squad loading whole; the others stay in
// the record (not deleted) and the next world load decides again.
inline int Verdict(int listRead, int listed, int hereElsewhere)
{
    if (listRead != 1 || listed <= 0 || hereElsewhere <= 0) return kBuild;
    return hereElsewhere >= listed ? kRefuseAllHere : kRefuseSomeHere;
}

// Only a WHOLLY stale record is refused. A record where some listed people stand elsewhere is still built / woken as before (the
// verdict is only named on the line): refusing it would take its other people, alive and nowhere else, out of the world.
inline int Refuses(int verdict) { return verdict == kRefuseAllHere ? 1 : 0; }

// The wake of a squad copy is refused only for a world NPC squad (not a player's, a peer's or a stand-in's: worldFaction 1), not an
// area record (zone 0), and only when the verdict refuses.
inline int WakeRefuse(int worldFaction, int zone, int verdict)
{
    return (worldFaction == 1 && zone == 0 && Refuses(verdict) != 0) ? 1 : 0;
}

inline const char* VerdictName(int v)
{
    return v == kRefuseAllHere ? "every person it lists already stands here in another squad"
         : v == kRefuseSomeHere ? "a person it lists already stands here in another squad"
         : "built";
}

}   // namespace onebody

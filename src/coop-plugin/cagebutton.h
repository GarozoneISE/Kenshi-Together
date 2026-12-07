// cagebutton.h - gz-cage (2026-12-07): THE MOD'S LOCK BUTTON ON A TEAMMATE'S CAGE. A left click on a cage a current teammate built
// opens a small CAGE window of the mod's own: who owns the cage, whether it is locked, and LOCK / UNLOCK with CLOSE. The press sets
// this game's cage lock and routes the change to the cage's record at once (written here when this game holds the cage's area, asked
// of the holder otherwise) - the road a pick or a rescue's open takes (spawn.cpp CageChangeAtEvent). It never moves the prisoner or
// decides the prisoner's side. The words and decisions are src/common/cagebtn.h; the window is cagebutton.cpp; the engine reads and the
// press are spawn.cpp (beside CageLockPickNote).
#pragma once
#include <string>

namespace cagebtn { struct Facts; }

namespace coop {

// cagebutton.cpp - MAIN THREAD.
// policy.cpp detour_BuildingOnSelect, after the engine's own select: a teammate's cage opens the window; any other building closes it.
void CageBtnOnSelect(void* building);
// coop.cpp's in-world pump (after FallenTabTick): the window built, kept current (four reads a second) and its buttons acted on.
void CageBtnTick();
// coop.cpp's title pump: a window left up from the world is taken down.
void CageBtnTitleTick();

// spawn.cpp - MAIN THREAD.
// a selected building: its owner's teammate slot (-1 not a current teammate's), its record name says cage (1 / 0, -1 unread), its key
void CageBtnSelectRead(void* building, int* slot, int* isCage, std::string* key);
// the facts of cage `key` now, read through the character this game last read in it (mateAtSelect: kept only while nobody is inside)
void CageBtnRead(const std::string& key, int mateAtSelect, cagebtn::Facts* f);
// a press (wantLocked: 1 LOCK, 0 UNLOCK), acted on at the next K2 safe point
void CageBtnPressQueue(const std::string& key, int wantLocked);
// K2 SAFE POINT (PrisonSafePointDrain): the waiting press read again, decided, set and routed
void CageBtnSafePointDrain();
// " cageBtn[...]" for the REPORT line (inside CageRecReportToken)
std::string CageBtnReportToken();

}

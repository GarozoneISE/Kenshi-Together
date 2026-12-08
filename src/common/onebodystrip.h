/* onebodystrip.h - D27 (2026-12-08, audit lot C, guard G15): THE PEOPLE A SQUAD RECORD LISTS WHO ALREADY STAND HERE ARE CUT OUT OF
   THIS GAME'S COPY OF THE RECORD BEFORE THE COPY IS BUILT (onebody.h SomeHereAction). The cut is the one the load's died-after-the-record
   road and the hire's person-who-left road already make (ownrec.h GdcStripMember): the character with every record it names and one
   off "char count", and its entry out of the members' list the record carries, in the same rewrite - so the list never names a person
   the file no longer holds.

   Pure: no engine, no disk, no clock. The plugin (store.cpp OneBodyStripHere) and the offline suite compile this same code.
   C++03 (VS2010 v100): no auto, no nullptr, no range-for. */
#ifndef COOP_ONEBODYSTRIP_H
#define COOP_ONEBODYSTRIP_H

#include <string>
#include <vector>
#include "ownrec.h"
#include "onebody.h"

namespace onebody {

/* cuts every person `hands` names (coopown::HandId of the handle the members' list gives each) out of a squad record's bytes, one
   after the other. Returns hands.size() with *out the new bytes, or -1 with *why the strip code of the first that did not cut
   (coopown::StripWhyName names it) and *out empty: all or nothing, a half-cut record is never handed back. An empty list or empty
   bytes answer -1 (kStripParse). */
inline int StripPeople(const char* data, size_t n, const std::vector<std::string>& hands, std::vector<char>* out, int* why)
{
    out->clear();
    *why = coopown::kStripOk;
    if (data == 0 || n == 0 || hands.empty()) { *why = coopown::kStripParse; return -1; }
    std::vector<char> cur(data, data + n);
    for (size_t i = 0; i < hands.size(); ++i)
    {
        std::vector<char> next;
        int listWas = coopown::kStripListNone;
        const int r = coopown::GdcStripMember(&cur[0], cur.size(), hands[i], &next, &listWas);
        if (r != coopown::kStripOk || next.empty()) { *why = r != coopown::kStripOk ? r : coopown::kStripCheck; return -1; }
        cur.swap(next);
    }
    out->swap(cur);
    return (int)hands.size();
}

}   /* namespace onebody */

#endif

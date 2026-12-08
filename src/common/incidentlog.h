/* incidentlog.h - THE INCIDENT LOG (lot A of the 2026-12-08 audit, guard G16).
 *
 * The mod log keeps its first 2 MB, the part before the newest and the newest part (logrotate.h, the 10 MB ceiling); everything
 * between is deleted while the game runs. On 2026-12-08 that cut 24 to 32 MB a launch, and the lines of a lost item, of a zone
 * saved EMPTY and of a stealth change not pushed were deleted before anyone read them. The incident log is a second file beside
 * the mod log, shared_wastelands_incidents.txt, that receives a copy of every PROOF LINE as it is written, and is never cut in
 * its middle:
 *   - every Error line;
 *   - the mod's own proof tags, whole: [CONSERVE] (the counted outcome of a grouped item gesture), [HEALTH] (the loss counters),
 *     [LOGCUT] (where the mod log lost its middle), [CRASH...] and [EXIT] (how the launch ended), [INCIDENT] (this file's own
 *     lines, and IncidentLog's callers);
 *   - the item lines where an item can be lost or doubled: a settle (outcome=), a hand-over (T-889), an escrow, a held item, a
 *     refusal, a burst whose lines were not written, gz-pack-take, yes-noSplit, change lost, a lone remove dropped, a copy
 *     destroyed at once, backLost, an escrow or a bought item put at the feet, the end order's ground road, holder SELL / BUY,
 *     the ground names forgotten;
 *   - the world lines the Monde persistant seat asked for (MP15): a zone saved EMPTY or a zone save refused, a squad built from
 *     its kept record or with no living member, a DELETE ignored, ONEBODY, a stealth change not pushed;
 *   - G28: [KEEPERWATCH], the keeper walk's watch (why a dead shop or bar keeper is not back yet).
 * A [POSE] line is never one (unless it is an Error line): it was a quarter of the mod log.
 * Like the mod log, the incident logs of the last cooplogrot::kLogKeep launches are kept (FileOfLaunch: launch 0 = this one) and
 * every one goes into a bug report. kMaxBytes is a safety ceiling only (a launch on 2026-12-08 would have written well under
 * 1 MB): past it one line says so (kStepFullNote) and the later incident lines stay in the mod log alone (kStepDrop, counted).
 *
 * IsIncidentLine(isError, body, n): body = the line's text after "KenshiCoop: " (n bytes, not 0-terminated). Rules: a tag must
 * open the body; a needle may stand anywhere in it (case counts).
 *
 * PURE: shared with the offline suite. C++03 (VS2010 v100).
 */
#ifndef SW_INCIDENTLOG_H
#define SW_INCIDENTLOG_H

#include <stddef.h>
#include <string.h>
#include "logrotate.h"

namespace swincident {

const char    kFileName[]  = "shared_wastelands_incidents.txt";
const wchar_t kFileNameW[] = L"shared_wastelands_incidents.txt";
const unsigned long long kMaxBytes = 16ull * 1024ull * 1024ull;   /* a safety ceiling per launch, never a cut of the middle */
enum { kStepWrite = 0, kStepFullNote = 1, kStepDrop = 2 };

/* one rule: the body opens with `tag` ("" = any opening) and holds `needle` ("" = anything) */
struct Rule { const char* tag; const char* needle; };

inline const Rule* Rules(int* count)
{
    static const Rule kRules[] = {
        /* the mod's own proof tags, the whole line */
        { "[CONSERVE]", "" }, { "[HEALTH]", "" }, { "[LOGCUT]", "" }, { "[CRASH", "" }, { "[EXIT]", "" }, { "[INCIDENT]", "" },
        /* items: where an item can be lost or doubled */
        { "[ITEMS]", "outcome=" }, { "[ITEMS]", "T-889" }, { "[ITEMS]", "escrow" }, { "[ITEMS]", "not written" }, { "[ITEMS]", "REFUSED" },
        { "[ITEMS]", "held=" }, { "[BOXREC]", "not written" }, { "[GROUND]", "not written" }, { "[SHOP]", "not written" },
        { "", "gz-pack-take" }, { "", "noSplit" }, { "", "change lost" }, { "", "dropped here, not sent" }, { "", "destroyed at once" },
        { "", "backLost" }, { "", "escrowFeet" }, { "", "BoughtFeet" }, { "[ENDORDER]", "ground" }, { "", "holder SELL" }, { "", "holder BUY" },
        { "[GROUND] names", "" },
        /* the world and its people (MP15) */
        { "[ZONE]", "EMPTY" }, { "[ZONE]", "refused" }, { "", "built from its kept record" }, { "", "no living members" },
        { "[STORE] DELETE", "ignored" }, { "", "ONEBODY" }, { "[SNEAK]", "not pushed" },
        /* G28 (2026-12-08): the keeper walk's watch - why a dead shop or bar keeper is not back, one line per town and group every 6 in-game hours */
        { "[KEEPERWATCH]", "" }
    };
    *count = (int)(sizeof(kRules) / sizeof(kRules[0]));
    return kRules;
}

/* `needle` (0-terminated, not empty) inside the n bytes at s */
inline bool Has(const char* s, size_t n, const char* needle)
{
    const size_t k = strlen(needle);
    if (k == 0) return true;
    if (s == 0 || n < k) return false;
    for (size_t i = 0; i + k <= n; ++i)
        if (s[i] == needle[0] && memcmp(s + i, needle, k) == 0) return true;
    return false;
}

inline bool Opens(const char* s, size_t n, const char* tag)
{
    const size_t k = strlen(tag);
    return k == 0 || (s != 0 && n >= k && memcmp(s, tag, k) == 0);
}

inline bool IsIncidentLine(bool isError, const char* body, size_t n)
{
    if (isError) return true;
    if (body == 0 || n == 0) return false;
    if (Opens(body, n, "[POSE]")) return false;
    int count = 0;
    const Rule* r = Rules(&count);
    for (int i = 0; i < count; ++i)
        if (Opens(body, n, r[i].tag) && Has(body, n, r[i].needle)) return true;
    return false;
}

/* What to do with an incident line of lineBytes when the file holds `bytes`: write it, or (past the ceiling) write the one
   note that says the ceiling is reached (fullSaid false), or leave it to the mod log alone. */
inline int Step(unsigned long long bytes, unsigned long long lineBytes, bool fullSaid)
{
    if (bytes + lineBytes <= kMaxBytes) return kStepWrite;
    return fullSaid ? (int)kStepDrop : (int)kStepFullNote;
}

/* A bug report's room for launch L's incident log, compressed, kept through the report's first cutting pass: bugreport.cpp gives
   SetBudgetFloors (bugreport.h) the pack limit LESS these floors and sets them on the incident parts, which are cut last (order
   kOrderCrash, the oldest launch's first). This launch's up to 1.5 MB, each earlier launch's up to 0.5 MB: 2.5 MB at most of the
   8 MB report, so the mod logs keep most of the room. A launch on 2026-12-08 wrote about 0.4 MB of incident lines an hour, about
   50 KB compressed. */
const unsigned long long kReportFloorThis = 1500000ull, kReportFloorEarlier = 500000ull;
inline unsigned long long ReportFloor(int launch, unsigned long long wholeBytes)
{
    const unsigned long long cap = launch <= 0 ? kReportFloorThis : kReportFloorEarlier;
    return wholeBytes < cap ? wholeBytes : cap;
}

/* launch n's incident log beside `folderSlash` (a folder name ending in a slash): n 0 this launch, 1 the previous one ... */
template <class S>
S FileOfLaunch(const S& folderSlash, int n)
{
    typedef typename S::value_type C;
    S name;
    for (const char* a = kFileName; *a; ++a) name += (C)*a;
    return folderSlash + cooplogrot::RotatedName(name, n);
}

}   /* namespace swincident */
#endif

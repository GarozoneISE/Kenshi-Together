/* src/coop-test/suite_part_lotA.cpp - LOT A OF THE 2026-12-08 AUDIT: A LOG THAT KEEPS THE PROOF (defects D39, D40, D67).
 *
 * Guards (conseil/REGISTRE.md):
 *   G16 - a proof line written before the mod log loses its middle is read again in the incident log (src/common/incidentlog.h),
 *         which rotates with the mod log and goes into a bug report with its own room;
 *   G17 - the [POSE] layer pick refused line: one full line per text per 10 minutes (src/common/spacedlog.h);
 *   G18 - the [HEALTH] line: at once when a loss counter leaves 0, otherwise every 10 minutes (src/common/healthline.h);
 *   G19 - the features switched off for a missing address, grouped in one plain Error line at start-up (src/common/offlist.h).
 * To see each one red (the chief compiles): G16 - make swincident::IsIncidentLine return false for an Error line, or remove the
 * IncidentWrite call from coop_log.cpp WriteLine; G17 - key the spawn.cpp gate by uid again; G18 - make swhealth::Due wait for the
 * minute gap on a counter leaving 0; G19 - drop the ErrorLog line from addresses.cpp.
 *
 * C++03 (VS2010 v100).
 */
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include "suite.h"
#include "../common/incidentlog.h"
#include "../common/spacedlog.h"
#include "../common/healthline.h"
#include "../common/offlist.h"
#include "../common/logrotate.h"
#include "../common/logbudget.h"
#include "../common/bugreport.h"

namespace suite {

namespace {
bool LotAInc(bool isError, const char* body) { return swincident::IsIncidentLine(isError, body, std::strlen(body)); }
std::string LotANoCr(const std::string& s) { std::string o; for (size_t i = 0; i < s.size(); ++i) if (s[i] != '\r') o += s[i]; return o; }
}

/* G16: which lines are proof lines */
void t_lota_incident_rules()
{
    const char* const yes[] = {
        "[ITEMS] T-338 settle take 737549124 box '882-gamedata.base@20,32' backpack_content 0,0 sid=1-x.mod held=item outcome=yes absorbed=0",
        "[ITEMS] T-338 settle take 737549136 box '882' backpack_content 0,0 heldUnits=1 outcome=yes-noSplit absorbed=0",
        "[ITEMS] T-889 hand-over transfer 0/737549093/0 closed (the give stood: its escrow was destroyed); CLOSED 1 to slot 1",
        "[ITEMS] boxTrace dropped box 882: 19 more lines like this in the last 60 s were not written",
        "[ZONE] WROTE zone.17.33 bytes=15 owner=0 from '(EMPTY: Kenshi saved nothing for this area)'",
        "[BOXREC] change lost box.17.31.#79e11632 why=area-put-away-with-no-copy (boxChangeLost=3081)",
        "[ITEMS] remove (op 1) of box 2940 - dropped here, not sent",
        "[STORE] group 'Bandits_148' built from its kept record",
        "[STORE] DELETE of 'Outlaws_65719' ignored as older",
        "[SNEAK] owned uid=19461 stealth mode now 1 - not pushed (not announced / no link)",
        "[CONSERVE] gesture 12 take box 882 -> pack: asked 10, placed 10, present 6, lost=4",
        "[HEALTH] a loss counter left 0",
        "[LOGCUT] the mod log's lines from 1.000 s to 2.000 s were deleted",
        "[CRASH] main loop exception",
        "[INCIDENT] anything a caller names" };
    for (size_t i = 0; i < sizeof(yes) / sizeof(yes[0]); ++i)
        if (!LotAInc(false, yes[i])) { std::printf("    line '%s'\n", yes[i]); Fail("lota incident rules: a proof line is not kept"); }
    const char* const no[] = {
        "[POSE] layer pick refused 'walk upper' uid=1 started by controller - layer 1, looped, full weight: not sent",
        "[POSE] layer pick refused 'x' uid=2 started by no start note outcome=yes escrow noSplit change lost",
        "[net] lost copy uid=4205582 is BACK after 1 RESEND ask(s)",
        "[STORE] RECV worldId=Nomades_106 -> awake here (faction list): ignored (live state is the truth)",
        "[M1] DESPAWN uid=22 - destroyed",
        "[KEEPER] money at load NOT known",
        "x [CONSERVE] a tag must open the line",
        "[SHOP] sold 3 items",
        "" };
    for (size_t i = 0; i < sizeof(no) / sizeof(no[0]); ++i)
        if (LotAInc(false, no[i])) { std::printf("    line '%s'\n", no[i]); Fail("lota incident rules: a noise line is kept as proof"); }
    if (!LotAInc(true, "[POSE] layer pick refused 'x' - any text") || !LotAInc(true, "") || !LotAInc(true, "[net] lost copy"))
        Fail("lota incident rules: an Error line is not always kept");
    if (swincident::IsIncidentLine(false, 0, 5) || swincident::IsIncidentLine(false, "[HEALTH]", 0)) Fail("lota incident rules: no text is kept");
    /* the body is n bytes, not 0-terminated: a needle past n is not seen */
    const char cut[] = "[ITEMS] settle outcome=yes";
    if (swincident::IsIncidentLine(false, cut, 15)) Fail("lota incident rules: text past the line's length was read");
}

/* G16: THE DEFECT, REPLAYED - an Error line and an item settle written early in a long launch are deleted from the mod log by the
   10 MB ceiling (logrotate.h CeilingStep, as coop_log.cpp runs it), and are read again in the incident log */
void t_lota_incident_survives_cut()
{
    using namespace cooplogrot;
    std::vector<std::string> start, prev, cur, incident;
    bool openingCut = false;
    unsigned long long bytes = 0, incBytes = 0;
    bool incFull = false;
    const std::string pad(380, 'x');
    const int total = 40000;   /* about 16 MB: the middle is cut */
    for (int i = 0; i < total; ++i)
    {
        char head[64];
        bool isError = false;
        std::string body;
        if (i == 9000) { isError = true; body = "[ITEMS] add FAILED on the taker's pack - proof 1"; }
        else if (i == 9001) body = "[ITEMS] T-338 settle take 7 box '882' outcome=yes - proof 2";
        else if (i % 2 == 0) { std::sprintf(head, "[POSE] layer pick refused 'walk upper' uid=%d ", i); body = std::string(head) + pad; }
        else { std::sprintf(head, "[M2] MOVE uid=%d ", i); body = std::string(head) + pad; }
        const std::string line = std::string(isError ? "Error " : "") + "1.000 KenshiCoop: " + body + "\r\n";
        const int step = CeilingStep(bytes, line.size(), openingCut, 0);
        if (step == kCeilCutOpening) { start.swap(cur); cur.clear(); openingCut = true; bytes = 0; }
        else if (step == kCeilRollPart) { prev.swap(cur); cur.clear(); bytes = 0; }   /* the old .prev is deleted */
        cur.push_back(line);
        bytes += line.size();
        if (swincident::IsIncidentLine(isError, body.data(), body.size()))
        {
            const int s = swincident::Step(incBytes, line.size(), incFull);
            if (s == swincident::kStepWrite) { incident.push_back(line); incBytes += line.size(); }
            else if (s == swincident::kStepFullNote) incFull = true;
        }
    }
    int inLog = 0, inIncident = 0;
    const std::vector<std::string>* parts[3] = { &start, &prev, &cur };
    for (int p = 0; p < 3; ++p)
        for (size_t k = 0; k < parts[p]->size(); ++k)
            if ((*parts[p])[k].find("- proof ") != std::string::npos) ++inLog;
    for (size_t k = 0; k < incident.size(); ++k) if (incident[k].find("- proof ") != std::string::npos) ++inIncident;
    if (inLog != 0) Fail("lota incident cut: the replay no longer cuts the proof out of the mod log (the scene does not test the defect)");
    if (inIncident != 2) Fail("lota incident cut: a proof line cut from the mod log is not in the incident log");
    if (incident.size() != 2 || incFull) Fail("lota incident cut: the noise went into the incident log");
}

/* G16: the incident log's ceiling - never a cut of its middle, one note past it, then the mod log alone */
void t_lota_incident_ceiling()
{
    using namespace swincident;
    if (Step(0, 100, false) != kStepWrite || Step(kMaxBytes - 100, 100, false) != kStepWrite) Fail("lota incident ceiling: a line under the ceiling is not written");
    if (Step(kMaxBytes - 99, 100, false) != kStepFullNote || Step(kMaxBytes - 99, 100, true) != kStepDrop || Step(kMaxBytes, 1, true) != kStepDrop)
        Fail("lota incident ceiling: past the ceiling, not one note then the mod log alone");
    if (kMaxBytes < 8ull * 1024ull * 1024ull) Fail("lota incident ceiling: under 8 MB a launch (the 2026-12-08 launches wrote about 0.4 MB an hour)");
}

/* G16: the names of the last three launches' incident logs, and their room in a bug report */
void t_lota_incident_names()
{
    const std::string folder = "C:\\Kenshi\\mods\\Shared Wastelands\\";
    if (swincident::FileOfLaunch(folder, 0) != folder + "shared_wastelands_incidents.txt"
        || swincident::FileOfLaunch(folder, 1) != folder + "shared_wastelands_incidents.1.txt"
        || swincident::FileOfLaunch(folder, 2) != folder + "shared_wastelands_incidents.2.txt") Fail("lota incident names: a launch's incident log is misnamed");
    const std::wstring wf = L"D:\\m\\";
    if (swincident::FileOfLaunch(wf, 2) != std::wstring(L"D:\\m\\shared_wastelands_incidents.2.txt")) Fail("lota incident names: the wide name");
    const std::string log = folder + "shared_wastelands_log.txt";
    for (int n = 0; n < (int)cooplogrot::kLogKeep; ++n)
        for (int m = 0; m < (int)cooplogrot::kLogKeep; ++m)
            for (int k = 0; k < (int)cooplogrot::kPartKinds; ++k)
                if (swincident::FileOfLaunch(folder, n) == cooplogrot::PartName(log, m, k)) Fail("lota incident names: an incident log shares a log part's name");
    if (std::string(swincident::kFileName) != "shared_wastelands_incidents.txt") Fail("lota incident names: the narrow and wide names differ");
    using swincident::ReportFloor;
    if (ReportFloor(0, 100) != 100 || ReportFloor(0, 9000000ull) != swincident::kReportFloorThis || ReportFloor(1, 9000000ull) != swincident::kReportFloorEarlier
        || ReportFloor(2, 10) != 10) Fail("lota incident names: ReportFloor");
    if (swincident::kReportFloorThis + 2ull * swincident::kReportFloorEarlier > (unsigned long long)coopbug::kPackLimit / 3ull)
        Fail("lota incident names: the incident logs' room is more than a third of a report");
}

/* G16: a bug report's budget, as bugreport.cpp RunJob makes it - big logs, and the incident logs kept whole through the cuts */
void t_lota_incident_budget()
{
    using namespace coopbug;
    for (int withRoom = 0; withRoom < 2; ++withRoom)
    {
        std::vector<BudgetPart> bp(5);
        bp[0].order = kOrderThisLog;  bp[0].fixed = 200; for (int s = 0; s < 100; ++s) bp[0].segBytes.push_back(100000ull);   /* 10 MB compressed */
        bp[1].order = kOrderPrevLog;  bp[1].fixed = 200; for (int s = 0; s < 60; ++s) bp[1].segBytes.push_back(100000ull);
        bp[2].order = kOrderCrash; bp[2].cutFirst = 0; bp[2].fixed = 200; for (int s = 0; s < 8; ++s) bp[2].segBytes.push_back(50000ull);   /* this launch's: 400 KB */
        bp[3].order = kOrderCrash; bp[3].cutFirst = 2; bp[3].fixed = 200; for (int s = 0; s < 4; ++s) bp[3].segBytes.push_back(50000ull);   /* the previous one's */
        bp[4].order = kOrderKeep;  bp[4].fixed = 30000;   /* report.txt */
        unsigned long long floors = 0, f[2] = { 0, 0 };
        if (withRoom)
        {
            for (int L = 0; L < 2; ++L)
            {
                unsigned long long whole = 0;
                for (size_t s = 0; s < bp[(size_t)(2 + L)].segBytes.size(); ++s) whole += bp[(size_t)(2 + L)].segBytes[s];
                f[L] = swincident::ReportFloor(L, whole);
                floors += f[L];
            }
        }
        SetBudgetFloors(&bp, kPackLimit > floors ? kPackLimit - floors : 0);
        if (withRoom) { bp[2].floor = f[0]; bp[3].floor = f[1]; }
        const BudgetCut cut = PlanBudget(bp, kPackLimit);
        if (!cut.fits) Fail("lota incident budget: the report does not fit");
        const bool kept = cut.dropSegs[2] == 0 && cut.dropSegs[3] == 0 && !cut.dropped[2] && !cut.dropped[3];
        if (withRoom && !kept) Fail("lota incident budget: an incident log lost bytes while the mod logs were cut");
        if (!withRoom && kept) Fail("lota incident budget: without its room the replay no longer cuts the incident logs (the scene does not test the room)");
        if (withRoom && (cut.dropSegs[0] >= bp[0].segBytes.size() || PartLeftOut(bp, cut, 0))) Fail("lota incident budget: this launch's mod log was left out");
    }
}

/* G16: the plugin's wiring - coop_log.cpp writes, rotates and opens the incident log; bugreport.cpp sends it */
void t_lota_incident_wiring()
{
    const std::string lg = LotANoCr(T313ReadFile("../coop-plugin/coop_log.cpp")), br = LotANoCr(T313ReadFile("../coop-plugin/bugreport.cpp"));
    if (lg.empty() || br.empty()) { Fail("lota incident wiring: could not read the sources"); return; }
    const char* const inLog[] = {
        "const bool incidentLine = forceIncident || (bodyAt != 0 && swincident::IsIncidentLine(isError, line.data() + bodyAt, line.size() - bodyAt));",
        "if (incidentLine) IncidentWrite(line.data() + start, (DWORD)(line.size() - start), timeStr);",
        "for (int n = 0; n < (int)cooplogrot::kLogKeep; ++n) incNames[n] = swincident::FileOfLaunch(folder, n);",
        "if (::MoveFileExW(incNames[n].c_str(), incNames[n + 1].c_str(), MOVEFILE_REPLACE_EXISTING)) continue;",
        "::WriteFile(g_incFile, buf + start, (DWORD)(n - start), &incWritten, NULL);",
        "if (cutNote[0]) IncidentWrite(cutNote, (DWORD)strlen(cutNote), timeStr);",
        "IncidentOpen(timeStr);   /* lot A (G16): the incident log is opened with the mod log",
        "const int step = swincident::Step((unsigned long long)s->incBytes, len, s->incFull != 0);",
        "void IncidentLog(const std::string& message) { WriteLine(false, message.data(), message.size(), true); }" };
    for (size_t i = 0; i < sizeof(inLog) / sizeof(inLog[0]); ++i)
        if (lg.find(inLog[i]) == std::string::npos) { std::printf("    missing: %s\n", inLog[i]); Fail("lota incident wiring: coop_log.cpp"); }
    /* the rotation moves the incident logs before the mutex is let go, as it moves the log parts */
    const size_t mv = lg.find("::MoveFileExW(incNames[n].c_str()"), rel = lg.find("::ReleaseMutex(m);", mv == std::string::npos ? 0 : mv);
    if (mv == std::string::npos || rel == std::string::npos || rel - mv > 400) Fail("lota incident wiring: the incident logs are not rotated under the rotation's lock");
    const char* const inReport[] = {
        "for (int L = 0; L < 3; ++L) j->incident[L] = IncidentLogPath(L);",
        "ZipPart p = { cooplogrot::RotatedName(std::string(swincident::kFileName), L), coopbug::kOrderCrash, &incident[L], 0, incWords[L], incCutFirst[L] };",
        "coopbug::SetBudgetFloors(&bp, coopbug::kPackLimit > incidentFloors ? coopbug::kPackLimit - incidentFloors : 0);",
        "for (int L = 0; L < 3; ++L) if (incidentAt[L] >= 0) bp[(size_t)incidentAt[L]].floor = incidentFloor[L];",
        "t->incident0 = IncidentLogPath(0);",
        "const char* names[4] = { swnames::kLog, startName.c_str(), swnames::kLogPrev, swincident::kFileName };" };
    for (size_t i = 0; i < sizeof(inReport) / sizeof(inReport[0]); ++i)
        if (br.find(inReport[i]) == std::string::npos) { std::printf("    missing: %s\n", inReport[i]); Fail("lota incident wiring: bugreport.cpp"); }
    if (br.find("const int incCutFirst[3] = { 0, 2, 3 };") == std::string::npos) Fail("lota incident wiring: an incident part keeps its first bytes (cutFirst 1)");
}

/* G17: one full line per text per 10 minutes */
void t_lota_pose_quiet()
{
    using namespace swspaced;
    static Table t;
    t = Table();
    unsigned int held = 0, span = 0;
    if (!Pass(&t, 7, 1000, kGapMs, &held, &span) || held != 0) Fail("lota pose quiet: a text's first line is not written");
    for (int i = 0; i < 50; ++i) if (Pass(&t, 7, 2000 + (unsigned int)i * 1000u, kGapMs, &held, &span)) Fail("lota pose quiet: the same text is written again inside 10 minutes");
    if (!Pass(&t, 8, 3000, kGapMs, &held, &span)) Fail("lota pose quiet: one text holds another back");
    if (!Pass(&t, 7, 1000 + kGapMs, kGapMs, &held, &span) || held != 50 || span != kGapMs) Fail("lota pose quiet: the next line does not say how many were held");
    if (Pass(&t, 7, 2000 + kGapMs, kGapMs, &held, &span)) Fail("lota pose quiet: the count line did not start a new gap");
    /* the table full: the other keys share one overflow slot */
    t = Table();
    for (int k = 0; k < (int)kKeys; ++k) if (!Pass(&t, 100 + (unsigned long long)k, 5, kGapMs, &held, &span)) Fail("lota pose quiet: a new key on a free slot is not written");
    if (!Pass(&t, 9001, 5, kGapMs, &held, &span) || Pass(&t, 9002, 6, kGapMs, &held, &span) || Pass(&t, 9003, 7, kGapMs, &held, &span))
        Fail("lota pose quiet: keys past the table get full lines of their own");
    if (!Pass(&t, 9004, 5 + kGapMs, kGapMs, &held, &span) || held != 2) Fail("lota pose quiet: the overflow slot's count");
    /* GetTickCount's wrap */
    t = Table();
    Pass(&t, 1, 0xFFFFFF00u, kGapMs, &held, &span);
    if (Pass(&t, 1, 0x00000100u, kGapMs, &held, &span) || !Pass(&t, 1, 0xFFFFFF00u + kGapMs, kGapMs, &held, &span)) Fail("lota pose quiet: the clock's wrap");
    /* THE 2026-12-08 SCENE: about 500 characters taking turns on 25 texts, about 100 lines a minute for 35 minutes: under the old gate
       (5 a minute per character) that was 3500 lines; now at most one line per text per 10 minutes */
    t = Table();
    int written = 0;
    for (int i = 0; i < 3500; ++i)
    {
        const unsigned int now = (unsigned int)i * 600u;   /* 100 a minute */
        char text[64];
        std::sprintf(text, "walk upper %d|controller|0x651C6E", (i * 7) % 25);
        if (Pass(&t, swlogbudget::KeyOf(text), now, kGapMs, &held, &span)) ++written;
    }
    if (written > 25 * 5) { std::printf("    %d lines\n", written); Fail("lota pose quiet: more than one line per text per 10 minutes"); }
    const std::string sp = LotANoCr(T313ReadFile("../coop-plugin/spawn.cpp"));
    if (sp.find("if (!swspaced::Pass(&s_spPoseLayerNotAllowed, swlogbudget::KeyOf(n.c_str()), ::GetTickCount(), swspaced::kGapMs, &heldPose, &heldSpanMs)) return;") == std::string::npos
        || sp.find("QuietLogDecide(&s_rlPoseLayerNotAllowedLogged") != std::string::npos)
        Fail("lota pose quiet: spawn.cpp's [POSE] layer pick refused line is not keyed by its text");
}

/* G18: the [HEALTH] line - a loss counter leaving 0 at once, a counter that keeps rising once a minute, the rest every 10 minutes */
void t_lota_health()
{
    using namespace swhealth;
    State st = State();
    if (Due(&st, 1000, false, false) != kNone) Fail("lota health: the first look wrote a line");
    if (Due(&st, 2000, true, true) != kLossFirst) Fail("lota health: a counter leaving 0 is not written at once");
    if (Due(&st, 3000, false, true) != kNone) Fail("lota health: a rise inside the minute wrote a second line");
    if (Due(&st, 2000 + kLossGapMs, false, true) != kLossMoved) Fail("lota health: a rise after the minute is not written");
    if (Due(&st, 2000 + kLossGapMs + 10, false, false) != kNone) Fail("lota health: a quiet look wrote a line");
    if (Due(&st, 2000 + kLossGapMs + kPeriodMs, false, false) != kPeriodic) Fail("lota health: no line after 10 minutes");
    if (Due(&st, 2001 + kLossGapMs + kPeriodMs, true, true) != kLossFirst) Fail("lota health: a counter leaving 0 waits for a gap");
    State fresh = State();
    if (Due(&fresh, 5, true, true) != kLossFirst) Fail("lota health: a counter above 0 at the first look is not written at once");
    /* THE SCENE (TE6): ticks every 16 ms for 30 minutes; a counter goes 0 -> 1 at 5 min, -> 2 at 5 min 10 s, -> 3 at 20 min */
    State s = State();
    long long counter = 0, said = 0;
    int firstAt = -1, movedAt = -1, periodic = 0, lines = 0;
    for (unsigned int ms = 0; ms <= 30u * 60000u; ms += 16u)
    {
        if (ms >= 300000u && counter < 1) counter = 1;
        if (ms >= 310000u && counter < 2) counter = 2;
        if (ms >= 1200000u && counter < 3) counter = 3;
        const int d = Due(&s, ms, counter > said && said == 0, counter > said);
        if (d == kNone) continue;
        ++lines;
        if (d == kLossFirst && firstAt < 0) firstAt = (int)ms;
        if (d == kLossMoved && movedAt < 0) movedAt = (int)ms;
        if (d == kPeriodic) ++periodic;
        said = counter;
    }
    if (firstAt < 300000 || firstAt > 300016) Fail("lota health scene: 0 -> 1 is not written in the same tick");
    if (movedAt < 360000 || movedAt > 360016) Fail("lota health scene: the second rise is not written a minute after the first line");
    if (periodic < 2 || lines > 8) { std::printf("    %d lines, %d periodic\n", lines, periodic); Fail("lota health scene: not a line every 10 minutes"); }
    const char* names[2] = { "ringDropped", "backLost" };
    const long long values[2] = { 1, 0 };
    const std::string l = Line(kLossFirst, names, values, 2);
    if (l.find("[HEALTH] a loss counter left 0") != 0 || l.find(" ringDropped=1 backLost=0") == std::string::npos) Fail("lota health: the line's text");
    if (Line(kPeriodic, 0, 0, 0).find("(no loss counter registered yet)") == std::string::npos || Dec(-12) != "-12" || Dec(0) != "0")
        Fail("lota health: the empty line or the numbers");
    if (!swincident::IsIncidentLine(false, l.data(), l.size())) Fail("lota health: the [HEALTH] line is not kept in the incident log");
    const std::string cc = LotANoCr(T313ReadFile("../coop-plugin/command_channel.cpp"));
    const size_t it = cc.find("    coop::ItemsTick();"), ht = cc.find("    HealthTick();");
    if (it == std::string::npos || ht == std::string::npos || ht < it || ht - it > 200) Fail("lota health wiring: HealthTick does not run right after ItemsTick");
    if (cc.find("void HealthWatchLoss(const char* name, const volatile long long* counter)") == std::string::npos
        || cc.find("const int due = swhealth::Due(&g_healthState, ::GetTickCount(), leftZero, moved);") == std::string::npos
        || cc.find("    else ErrorLog(line);") == std::string::npos || cc.find("        coop::ReportParity();") == std::string::npos)
        Fail("lota health wiring: command_channel.cpp's registry, judgement, Error line or periodic item report");
}

/* G19: the features switched off at start-up, grouped, in one plain Error line; every optional row of every table names its feature */
void t_lota_off_list()
{
    using swofflist::FeaturesOffLine;
    if (!FeaturesOffLine("").empty() || !FeaturesOffLine(" , ").empty()) Fail("lota off list: a line with nothing off");
    const std::string l = FeaturesOffLine("NavA (navlist), PingK (ping-key), NavB (navlist)");
    if (l.find("[ADDR] features OFF in this game") != 0 || l.find(": navlist (2 rows: NavA, NavB); ping-key (1 row: PingK)") == std::string::npos)
    { std::printf("    %s\n", l.c_str()); Fail("lota off list: the rows are not grouped by feature"); }
    if (FeaturesOffLine("Lone").find("unnamed feature (1 row: Lone)") == std::string::npos) Fail("lota off list: a row with no feature");
    /* every optional row of every address table names its feature */
    int tables = 0, optional = 0;
    struct _finddata_t fd;
    const intptr_t h = _findfirst("../coop-plugin/addresses/*.txt", &fd);
    if (h != -1)
    {
        do
        {
            ++tables;
            const std::string text = LotANoCr(T313ReadFile((std::string("../coop-plugin/addresses/") + fd.name).c_str()));
            size_t at = 0;
            while (at < text.size())
            {
                size_t end = text.find('\n', at);
                if (end == std::string::npos) end = text.size();
                const std::string row = text.substr(at, end - at);
                at = end + 1;
                size_t first = 0;
                while (first < row.size() && (row[first] == ' ' || row[first] == '\t')) ++first;
                if (first >= row.size() || row[first] == '#' || row[first] == '!') continue;   /* as the loader: not rows */
                const size_t o = row.find("optional:");
                if (o == std::string::npos) continue;
                ++optional;
                size_t k = o + 9, n = 0;
                while (k < row.size() && ((row[k] >= 'a' && row[k] <= 'z') || (row[k] >= '0' && row[k] <= '9') || row[k] == '-')) { ++k; ++n; }
                if (n == 0) { std::printf("    %s: %s\n", fd.name, row.c_str()); Fail("lota off list: an optional row names no feature"); }
            }
        } while (_findnext(h, &fd) == 0);
        _findclose(h);
    }
    if (tables < 2 || optional < 20) Fail("lota off list: the address tables were not read");
    const std::string ad = LotANoCr(T313ReadFile("../coop-plugin/addresses.cpp"));
    if (ad.find("if (g_optMissed != 0) ErrorLog(swofflist::FeaturesOffLine(g_optMissedNames));") == std::string::npos
        || ad.find("ErrorLog(AddrOptionalMissLine(e, why));") == std::string::npos)
        Fail("lota off list wiring: addresses.cpp does not write the features switched off as Error lines");
}

}   /* namespace suite */

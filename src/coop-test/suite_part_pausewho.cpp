/* src/coop-test/suite_part_pausewho.cpp - GUARD G22 (2026-12-08): WHO HOLDS THE PAUSE UNDER SLOWEST WINS, SAID IN CHAT.
 *
 * The rules are src/common/pausewho.h (display only: no speed, vote, rule or mode changes). These tests sweep:
 *   - the text: 0, 1, 2 and 3 names, my own slot never named, the mode's own line kept when nobody else holds the pause;
 *   - the game's memory: a holder is announced once, a new one alone, a stale or earlier-link list never hides a holder;
 *   - the world server's rule: only Slowest wins, only pauses, only games in the world that chose;
 *   - the wire: PAUSE_HOLDERS encode / decode, a later field tolerated, a short or out-of-range payload refused whole;
 *     and MSG_CLOCK still 14 bytes (13 still read), since the new message leaves it alone;
 *   - the wiring: store.cpp and store_main.cpp call these rules where the line is said and where the list is sent.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda.
 */
#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "suite.h"
#include "../common/pausewho.h"

namespace suite {
namespace {

std::vector<std::string> PwNames(const char* a, const char* b = 0, const char* c = 0)
{
    std::vector<std::string> v;
    if (a) v.push_back(a);
    if (b) v.push_back(b);
    if (c) v.push_back(c);
    return v;
}
std::vector<int> PwSlots(int a = -1, int b = -1, int c = -1)
{
    std::vector<int> v;
    if (a >= 0) v.push_back(a);
    if (b >= 0) v.push_back(b);
    if (c >= 0) v.push_back(c);
    return v;
}
bool PwAscii(const std::string& s)
{
    for (size_t i = 0; i < s.size(); ++i) if ((unsigned char)s[i] >= 0x80u) return false;   /* no long dash, no middle dot */
    return true;
}
std::string PwJoin(const std::vector<int>& v)
{
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + I(v[i]);
    return "[" + s + "]";
}

}   /* namespace */

void t_pausewho_text()
{
    using namespace pausewho;
    if (NameList(std::vector<std::string>()) != "") Fail("G22 text: no name is an empty list");
    if (NameList(PwNames("Ana")) != "Ana") Fail("G22 text: one name");
    if (NameList(PwNames("Ana", "Bo")) != "Ana and Bo") Fail("G22 text: two names: " + NameList(PwNames("Ana", "Bo")));
    if (NameList(PwNames("Ana", "Bo", "Cy")) != "Ana, Bo and Cy") Fail("G22 text: three names: " + NameList(PwNames("Ana", "Bo", "Cy")));
    if (PausedGameLine(std::vector<std::string>()) != "") Fail("G22 text: nobody paused, no line");
    if (PausedGameLine(PwNames("Ana")) != "Ana paused the game.") Fail("G22 text: " + PausedGameLine(PwNames("Ana")));
    if (PausedGameLine(PwNames("Ana", "Bo")) != "Ana and Bo paused the game.") Fail("G22 text: " + PausedGameLine(PwNames("Ana", "Bo")));
    if (PausedByLine(std::vector<std::string>()) != "") Fail("G22 text: no holder, no Paused by line");
    if (PausedByLine(PwNames("Ana")) != "Paused by Ana - only they can resume.") Fail("G22 text: " + PausedByLine(PwNames("Ana")));
    if (PausedByLine(PwNames("Ana", "Bo")) != "Paused by Ana and Bo - only they can resume.") Fail("G22 text: " + PausedByLine(PwNames("Ana", "Bo")));
    if (!PwAscii(PausedByLine(PwNames("Ana", "Bo", "Cy"))) || !PwAscii(PausedGameLine(PwNames("Ana", "Bo", "Cy"))))
        Fail("G22 text: a player line holds a non-ASCII character (long dash or middle dot)");
    /* the press line */
    const std::string slow = coopclock::SpeedNotTakenLine(coopclock::kTimeModeSlowest);
    if (NotTakenLineFor(coopclock::kTimeModeSlowest, 0.0f, PwNames("Ana")) != "Paused by Ana - only they can resume.")
        Fail("G22 text: a resume refused under Slowest wins while Ana holds the pause does not name her");
    if (NotTakenLineFor(coopclock::kTimeModeSlowest, 0.0f, PwNames("Ana", "Bo")) != "Paused by Ana and Bo - only they can resume.")
        Fail("G22 text: two holders are not both named");
    if (NotTakenLineFor(coopclock::kTimeModeSlowest, 0.0f, std::vector<std::string>()) != slow)
        Fail("G22 text: nobody else holds the pause (me alone, or no list): the mode's own line must stay");
    if (NotTakenLineFor(coopclock::kTimeModeSlowest, 1.0f, PwNames("Ana")) != slow)
        Fail("G22 text: the world is running (a slower pace won, not a pause): no Paused by line");
    if (NotTakenLineFor(coopclock::kTimeModeAdmin, 0.0f, PwNames("Ana")) != coopclock::SpeedNotTakenLine(coopclock::kTimeModeAdmin)
        || NotTakenLineFor(coopclock::kTimeModeAgree, 0.0f, PwNames("Ana")) != coopclock::SpeedNotTakenLine(coopclock::kTimeModeAgree)
        || NotTakenLineFor(coopclock::kTimeModeNormal, 0.0f, PwNames("Ana")) != coopclock::SpeedNotTakenLine(coopclock::kTimeModeNormal)
        || NotTakenLineFor(coopclock::kTimeModeLatest, 0.0f, PwNames("Ana")) != "")
        Fail("G22 text: another mode's press line changed (only Slowest wins names a holder)");
    if (!PausedLineShown(coopclock::kTimeModeSlowest, 1) || PausedLineShown(coopclock::kTimeModeSlowest, 0)
        || PausedLineShown(coopclock::kTimeModeLatest, 1) || PausedLineShown(coopclock::kTimeModeAgree, 1) || PausedLineShown(coopclock::kTimeModeAdmin, 1))
        Fail("G22 text: the paused line is said only under Slowest wins with a world open");
}

void t_pausewho_me_left_out()
{
    using namespace pausewho;
    if (!PauseWhoOthers(PwSlots(3), 3).empty()) Fail("G22 me: I alone hold the pause - nobody is named");
    if (PauseWhoOthers(PwSlots(0, 3), 3) != PwSlots(0)) Fail("G22 me: me and slot 0 hold it - only slot 0 is named");
    if (PauseWhoOthers(PwSlots(0, 1, 3), 3) != PwSlots(0, 1)) Fail("G22 me: two others and me - the two others");
    if (PauseWhoOthers(PwSlots(0, 3), -1) != PwSlots(0, 3)) Fail("G22 me: no slot yet (-1) leaves nobody out");
    /* my own pause is never announced to me */
    PauseWhoState st; PauseWhoReset(&st);
    if (!PauseWhoArrive(&st, PwSlots(3), 3, 1, 1000u).empty()) Fail("G22 me: my own pause was announced to me");
    /* the press line with only me holding: the mode's line */
    const std::vector<int> others = PauseWhoOthers(PauseWhoFresh(st, 1, 1500u), 3);
    std::vector<std::string> names;
    for (size_t i = 0; i < others.size(); ++i) names.push_back("Player " + I(others[i] + 1));
    if (NotTakenLineFor(coopclock::kTimeModeSlowest, 0.0f, names) != coopclock::SpeedNotTakenLine(coopclock::kTimeModeSlowest))
        Fail("G22 me: I alone hold the pause and a press was refused - the line must not name me");
}

void t_pausewho_arrive()
{
    using namespace pausewho;
    PauseWhoState st; PauseWhoReset(&st);
    const int me = 1; const long gen = 7;
    std::vector<int> a = PauseWhoArrive(&st, PwSlots(0), me, gen, 10000u);
    if (a != PwSlots(0)) Fail("G22 arrive: slot 0's pause not announced: " + PwJoin(a));
    a = PauseWhoArrive(&st, PwSlots(0), me, gen, 11000u);
    if (!a.empty()) Fail("G22 arrive: the 1 Hz repeat announced slot 0 again");
    a = PauseWhoArrive(&st, PwSlots(0, 2), me, gen, 12000u);
    if (a != PwSlots(2)) Fail("G22 arrive: a second holder - only the new one: " + PwJoin(a));
    a = PauseWhoArrive(&st, PwSlots(0, 1, 2), me, gen, 13000u);
    if (!a.empty()) Fail("G22 arrive: my own pause joining the list was announced: " + PwJoin(a));
    a = PauseWhoArrive(&st, PwSlots(2), me, gen, 14000u);
    if (!a.empty()) Fail("G22 arrive: a holder leaving announced someone");
    a = PauseWhoArrive(&st, PwSlots(), me, gen, 15000u);
    if (!a.empty() || !PauseWhoFresh(st, gen, 15000u).empty()) Fail("G22 arrive: the empty list did not clear the holders");
    a = PauseWhoArrive(&st, PwSlots(0, 2), me, gen, 16000u);
    if (a != PwSlots(0, 2)) Fail("G22 arrive: two new holders at once - both: " + PwJoin(a));
    /* a list from an earlier link counts for nothing */
    a = PauseWhoArrive(&st, PwSlots(0, 2), me, gen + 1, 16500u);
    if (a != PwSlots(0, 2)) Fail("G22 arrive: after a link drop the holders were not named again: " + PwJoin(a));
    /* fresh up to kPauseWhoFreshMs, stale after */
    if (PauseWhoFresh(st, gen + 1, 16500u + kPauseWhoFreshMs) != PwSlots(0, 2)) Fail("G22 arrive: the list is stale before kPauseWhoFreshMs");
    if (!PauseWhoFresh(st, gen + 1, 16500u + kPauseWhoFreshMs + 1u).empty()) Fail("G22 arrive: the list still counts after kPauseWhoFreshMs");
    if (!PauseWhoFresh(st, gen, 16600u).empty()) Fail("G22 arrive: the list counts on another link generation");
    a = PauseWhoArrive(&st, PwSlots(0, 2), me, gen + 1, 16500u + kPauseWhoFreshMs + 500u);
    if (a != PwSlots(0, 2)) Fail("G22 arrive: after a gap (world left and re-entered) the holders were not named again: " + PwJoin(a));
    /* the tick wraps */
    PauseWhoState w; PauseWhoReset(&w);
    PauseWhoArrive(&w, PwSlots(0), me, gen, 0xFFFFFC00u);
    if (PauseWhoFresh(w, gen, 0x00000100u) != PwSlots(0)) Fail("G22 arrive: the tick wrap made a fresh list stale");
    if (!PauseWhoArrive(&w, PwSlots(0), me, gen, 0x00000200u).empty()) Fail("G22 arrive: the tick wrap announced slot 0 again");
    /* nothing received: nothing fresh */
    PauseWhoState z; PauseWhoReset(&z);
    if (!PauseWhoFresh(z, 0, 0u).empty()) Fail("G22 arrive: a reset state holds a list");
    if (!PauseWhoArrive(0, PwSlots(0), me, gen, 1u).empty()) Fail("G22 arrive: a null state announced");
}

void t_pausewho_server_rule()
{
    using namespace pausewho;
    std::vector<std::pair<int, float> > v;
    v.push_back(std::make_pair(2, 0.0f)); v.push_back(std::make_pair(0, 1.0f)); v.push_back(std::make_pair(1, 0.0f));
    if (PauseHoldersFrom(coopclock::kTimeModeSlowest, v) != PwSlots(1, 2)) Fail("G22 server: the pausers under Slowest wins, ascending: " + PwJoin(PauseHoldersFrom(coopclock::kTimeModeSlowest, v)));
    if (!PauseHoldersFrom(coopclock::kTimeModeAgree, v).empty() || !PauseHoldersFrom(coopclock::kTimeModeAdmin, v).empty()
        || !PauseHoldersFrom(coopclock::kTimeModeNormal, v).empty() || !PauseHoldersFrom(coopclock::kTimeModeLatest, v).empty())
        Fail("G22 server: a mode other than Slowest wins names a holder");
    v.push_back(std::make_pair(2, 0.0f)); v.push_back(std::make_pair(-1, 0.0f)); v.push_back(std::make_pair(1024, 0.0f)); v.push_back(std::make_pair(5, 0.5f));
    if (PauseHoldersFrom(coopclock::kTimeModeSlowest, v) != PwSlots(1, 2)) Fail("G22 server: a repeat, a slot out of 0..1023 or a slow pace was listed");
    std::vector<std::pair<int, float> > many;
    for (int s = 200; s > 0; --s) many.push_back(std::make_pair(s, 0.0f));
    const std::vector<int> cap = PauseHoldersFrom(coopclock::kTimeModeSlowest, many);
    if (cap.size() != kPauseHoldersMax || cap[0] != 1 || cap[kPauseHoldersMax - 1] != (int)kPauseHoldersMax) Fail("G22 server: the list is not cut to the lowest kPauseHoldersMax slots");
    if (!PauseHoldersFrom(coopclock::kTimeModeSlowest, std::vector<std::pair<int, float> >()).empty()) Fail("G22 server: nobody in the world, somebody listed");
    /* when to send */
    if (!PauseHoldersSendNow(PwSlots(1), PwSlots(1))) Fail("G22 server: a non-empty list must be repeated (a joiner learns it)");
    if (!PauseHoldersSendNow(PwSlots(), PwSlots(1))) Fail("G22 server: the list emptying must be sent once");
    if (PauseHoldersSendNow(PwSlots(), PwSlots())) Fail("G22 server: an empty list is sent again and again");
}

void t_pausewho_wire()
{
    using namespace pausewho;
    /* exact bytes: {u16 count, u16 slots}, little-endian */
    const std::vector<char> b = PauseHoldersEncode(PwSlots(1, 258));
    if (b.size() != 6 || (unsigned char)b[0] != 2 || (unsigned char)b[1] != 0 || (unsigned char)b[2] != 1 || (unsigned char)b[3] != 0
        || (unsigned char)b[4] != 2 || (unsigned char)b[5] != 1)
        Fail("G22 wire: the bytes of {1, 258} are not {2,0, 1,0, 2,1}");
    /* round trips: 0, 1, 2, the cap */
    for (int n = 0; n <= (int)kPauseHoldersMax; n += (n < 3 ? 1 : 61))
    {
        std::vector<int> in;
        for (int i = 0; i < n; ++i) in.push_back(i * 16);
        const std::vector<char> e = PauseHoldersEncode(in);
        std::vector<int> out(1, 999);
        if (e.size() != 2 + 2 * (size_t)n || !PauseHoldersDecode(&e[0], e.size(), &out) || out != in) Fail("G22 wire: round trip of " + I(n) + " slot(s)");
    }
    /* a slot out of range is left out by the encoder */
    if (PauseHoldersEncode(PwSlots(1)).size() != 4 || PauseHoldersEncode(std::vector<int>(1, 1024)).size() != 2) Fail("G22 wire: the encoder kept a slot past 1023");
    /* a later field after the list: tolerated */
    {
        std::vector<char> e = PauseHoldersEncode(PwSlots(4, 9));
        e.push_back((char)0x7F); e.push_back((char)0x01); e.push_back((char)0x00);
        std::vector<int> out;
        if (!PauseHoldersDecode(&e[0], e.size(), &out) || out != PwSlots(4, 9)) Fail("G22 wire: bytes after the list (a later field) made the list unreadable");
    }
    /* refused whole, the out-list untouched */
    {
        const std::vector<char> e = PauseHoldersEncode(PwSlots(4, 9));
        std::vector<int> out(1, 77);
        if (PauseHoldersDecode(&e[0], e.size() - 1, &out) || out != std::vector<int>(1, 77)) Fail("G22 wire: a payload one byte short was read");
        if (PauseHoldersDecode(&e[0], 1, &out) || PauseHoldersDecode(&e[0], 0, &out) || PauseHoldersDecode(0, 6, &out) || PauseHoldersDecode(&e[0], e.size(), 0))
            Fail("G22 wire: a 0- or 1-byte payload, or a null pointer, was read");
        char big[2] = { (char)(kPauseHoldersMax + 1), 0 };
        if (PauseHoldersDecode(big, 2, &out)) Fail("G22 wire: a count over kPauseHoldersMax was read");
        char outOfRange[4] = { 1, 0, 0, 4 };   /* slot 1024 */
        if (PauseHoldersDecode(outOfRange, 4, &out) || out != std::vector<int>(1, 77)) Fail("G22 wire: slot 1024 was read");
        char empty[2] = { 0, 0 };
        if (!PauseHoldersDecode(empty, 2, &out) || !out.empty()) Fail("G22 wire: the empty list (2 bytes) did not decode to nobody");
    }
    /* the number: after DLG_LOCK 107, not SPEED_CHANGED 106 */
    if (kMsgPauseHolders != 108u || kMsgPauseHolders == coopclock::kMsgSpeedChanged) Fail("G22 wire: PAUSE_HOLDERS is not world-server message 108");
}

void t_pausewho_clock_shape()
{
    /* the new message leaves MSG_CLOCK alone: 14 bytes, and a 13-byte CLOCK (a world server one protocol behind) still reads */
    char c[14];
    coopclock::ClockEncodeDown(c, 123.5, 0.0f, (unsigned char)coopclock::kTimeModeSlowest, 2);
    double h = -1.0; float sp = -1.0f; unsigned char mode = 9, seed = 9;
    if (!coopclock::ClockParseDown(c, 14, &h, &sp, &mode, &seed) || h != 123.5 || sp != 0.0f || mode != coopclock::kTimeModeSlowest || seed != 2)
        Fail("G22 clock: the 14-byte CLOCK no longer round-trips");
    h = -1.0; sp = -1.0f; mode = 9; seed = 9;
    if (!coopclock::ClockParseDown(c, 13, &h, &sp, &mode, &seed) || h != 123.5 || mode != coopclock::kTimeModeSlowest)
        Fail("G22 clock: a 13-byte CLOCK is no longer read");
    if (coopclock::ClockParseDown(c, 12, &h, &sp, &mode, &seed)) Fail("G22 clock: a 12-byte CLOCK was read");
}

void t_pausewho_line_due()
{
    using namespace pausewho;
    const std::string a = "Paused by Ana - only they can resume.", b = "Paused by Ana and Bo - only they can resume.";
    if (!NotTakenLineDue(0, "", 0u, a, 5000u)) Fail("G22 due: the first line is not said");
    if (NotTakenLineDue(1, a, 5000u, a, 5000u + coopclock::kSpeedLineGapMs - 1u)) Fail("G22 due: the same line said twice inside 30 s");
    if (!NotTakenLineDue(1, a, 5000u, a, 5000u + coopclock::kSpeedLineGapMs)) Fail("G22 due: the same line not said again after 30 s");
    if (!NotTakenLineDue(1, a, 5000u, b, 6000u)) Fail("G22 due: a new holder named is not said at once");
    if (!NotTakenLineDue(1, coopclock::SpeedNotTakenLine(coopclock::kTimeModeSlowest), 5000u, a, 6000u)) Fail("G22 due: the first Paused by line waits for the old line's 30 s");
    if (NotTakenLineDue(0, "", 0u, "", 5000u)) Fail("G22 due: an empty line is said");
    if (NotTakenLineDue(1, a, 0xFFFFF000u, a, 0x00001000u)) Fail("G22 due: the tick wrap let the same line through inside 30 s");
}

void t_pausewho_wiring()
{
    std::string st = T313ReadFile("../coop-plugin/store.cpp");
    st.erase(std::remove(st.begin(), st.end(), '\r'), st.end());
    std::string sv = T313ReadFile("../coop-store/store_main.cpp");
    sv.erase(std::remove(sv.begin(), sv.end(), '\r'), sv.end());
    if (st.empty() || sv.empty()) { Fail("G22 wiring: could not read store.cpp or store_main.cpp"); return; }
    /* the game: the drain hands PAUSE_HOLDERS to its handler, the handler keeps the list and says the paused line */
    if (st.find("else if (m.type == (net::MsgType)kStoreMsgPauseHolders) ClockOnPauseHolders(m.payload);") == std::string::npos)
        Fail("G22 wiring: PumpLink does not hand PAUSE_HOLDERS to ClockOnPauseHolders");
    const size_t oh = st.find("void ClockOnPauseHolders(const std::vector<char>& payload)");
    const size_t ohEnd = oh == std::string::npos ? oh : st.find("\n}\n", oh);
    if (oh == std::string::npos || st.find("pausewho::PauseWhoArrive(&g_pauseWho", oh) > ohEnd || st.find("pausewho::PausedLineShown(g_srvMode", oh) > ohEnd
        || st.find("pausewho::PausedGameLine(names)", oh) > ohEnd || st.find("coop::ChatNoticeLine(-1, std::string(), line);", oh) > ohEnd)
        Fail("G22 wiring: ClockOnPauseHolders does not keep the list and say the paused line");
    /* the press answer names the holders and keeps a rate limit */
    const size_t pa = st.find("void ClockPressAnswerTick()");
    const size_t paEnd = pa == std::string::npos ? pa : st.find("\n}\n", pa);
    if (pa == std::string::npos || st.find("pausewho::PauseWhoOthers(pausewho::PauseWhoFresh(g_pauseWho", pa) > paEnd
        || st.find("pausewho::NotTakenLineFor(g_srvMode, g_srvSpeed, otherNames)", pa) > paEnd
        || st.find("pausewho::NotTakenLineDue(g_speedPressLineSaid, g_speedPressLineText, g_speedPressLineMs, line, nowMs)", pa) > paEnd)
        Fail("G22 wiring: ClockPressAnswerTick does not name the other pause holders or lost its rate limit");
    /* the world server: the list goes out after each CLOCK broadcast, from the same rule */
    const size_t ct = sv.find("void ClockTick(ENetHost* host)");
    const size_t ctEnd = ct == std::string::npos ? ct : sv.find("\n}\n", ct);
    const size_t clk = ct == std::string::npos ? ct : sv.find("SendMsg(p, MSG_CLOCK, m);", ct);
    const size_t ph = ct == std::string::npos ? ct : sv.find("PauseHoldersTick(host);", ct);
    if (ct == std::string::npos || clk > ctEnd || ph > ctEnd || ph < clk) Fail("G22 wiring: ClockTick does not send PAUSE_HOLDERS after the CLOCK");
    const size_t pt = sv.find("void PauseHoldersTick(ENetHost* host)");
    const size_t ptEnd = pt == std::string::npos ? pt : sv.find("\n}\n", pt);
    if (pt == std::string::npos || sv.find("pausewho::PauseHoldersFrom((int)TimeModeByte(), inWorldVotes)", pt) > ptEnd
        || sv.find("pausewho::PauseHoldersSendNow(now, g_pauseHoldersSent)", pt) > ptEnd || sv.find("SendMsg(p, (unsigned char)MSG_PAUSE_HOLDERS, m)", pt) > ptEnd)
        Fail("G22 wiring: PauseHoldersTick does not build, gate and send the list by pausewho's rules");
    if (sv.find("const int MSG_PAUSE_HOLDERS = 108;") == std::string::npos) Fail("G22 wiring: the world server's PAUSE_HOLDERS is not 108");
}

}   /* namespace suite */

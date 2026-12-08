/* src/coop-test/suite_part_lotC.cpp - THE OFFLINE SUITE: audit lot C of 2026-12-08 (squads and people).
 *
 * G20 (D05): a squad delete the world server took (it forwards a gone only once applied) is taken by the game too, even in the
 *            second of another game's record - no record is kept here for the kept-records sweep to build again.
 * G15 (D27): one person, one body - a squad record of which only some people already stand here is built (or woken) without them,
 *            never with them; a cut that fails is not built.
 * D29: the hire promise released with its OK sent and no DONE is counted and named (hire.cpp, wiring only).
 * The rules: src/common/squadbirth.h (GoneFromServerVerdict), src/common/onebody.h (SomeHereAction), src/common/onebodystrip.h.
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for.
 */
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "suite.h"
#include "../common/onebodystrip.h"

namespace suite {

/* G20: the game's verdict on a received gone is the world server's for another game's record, over every order of the two stamps;
   the host log's case (2026-12-08, 'Bandits Affames_416': record from slot 1 at 1796738738, its discard at 1796738738) is taken now;
   the one exception kept is a discard in the second of this game's own write */
void t_lotc_gone_server_verdict()
{
    using namespace sqbirth;
    const long long s = 1796738738LL;
    for (int discard = 0; discard <= 1; ++discard)
        for (int d = -1; d <= 1; ++d)
        {
            const long long rec = s + d;
            const int v = GoneFromServerVerdict(discard, rec, s, 0);
            if ((v != kGoneApply ? 1 : 0) != ServerGoneIgnored(rec, s)) Fail("lotc gone: on another game's record the game's verdict differs from the world server's");
        }
    if (GoneFromServerVerdict(1, s, s, 0) != kGoneApply) Fail("lotc gone: a discard in the second of another game's record is not taken (the server erased it: the sweep would build it again)");
    if (GoneIgnoredAsOlder(1, s, s) != 1 || ServerGoneIgnored(s, s) != 0) Fail("lotc gone: the rule before D05 and the server's test no longer disagree on the logged case - the guard's red case changed");
    if (GoneSameSecondNowApplied(1, s, s, 0) != 1) Fail("lotc gone: the case the old rule ignored and the new one takes is not counted");
    if (GoneSameSecondNowApplied(0, s, s, 0) != 0 || GoneSameSecondNowApplied(1, s - 1, s, 0) != 0) Fail("lotc gone: a case both rules take is counted as changed");
    if (GoneFromServerVerdict(1, s, s, 1) != kGoneIgnoreOwnWrite || GoneSameSecondNowApplied(1, s, s, 1) != 0) Fail("lotc gone: a discard in the second of this game's own write is not kept (its copy lives on here)");
    if (GoneFromServerVerdict(0, s, s, 1) != kGoneApply) Fail("lotc gone: a death delete in the second of this game's own write is not taken (the server and the rule before both take it)");
    if (GoneFromServerVerdict(1, s + 1, s, 1) != kGoneIgnoreNewer || GoneFromServerVerdict(0, s + 1, s, 0) != kGoneIgnoreNewer) Fail("lotc gone: a strictly newer record here does not keep it");
    if (GoneFromServerVerdict(1, s - 1, s, 1) != kGoneApply) Fail("lotc gone: an older own write against a discard is not taken");
    if (std::string(GoneFromServerName(kGoneApply)).empty() || std::string(GoneFromServerName(kGoneIgnoreNewer)) == std::string(GoneFromServerName(kGoneIgnoreOwnWrite)))
        Fail("lotc gone: the verdict names");
}
/* G20: the host log's nine squads ignored in their own second and later built by the SWEEP from the kept record (2026-12-08, launches
   .1 and today): played through both rules, the old one keeps all nine for the sweep, the new one none */
void t_lotc_gone_sweep_scene()
{
    using namespace sqbirth;
    struct Row { const char* id; long long stamp; };
    const Row rows[9] = {
        { "Bandits Affames_416", 1796738738LL }, { "Holy Nation Outlaws_65719", 1796738733LL }, { "Bandits des Poussieres_612", 1796740339LL },
        { "Bandits des Poussieres_613", 1796740341LL }, { "Bandits des Poussieres_622", 1796740295LL }, { "Bandits Affames_421", 1796740314LL },
        { "Bandits des Poussieres_394", 1796680472LL }, { "Chasseurs de Tech_74", 1796681426LL }, { "Herbivore_209", 1796681782LL } };
    std::map<std::string, long long> keptOld, keptNew;   /* the records kept here (id -> writtenAt): the sweep builds what stays */
    for (int i = 0; i < 9; ++i) { keptOld[rows[i].id] = rows[i].stamp; keptNew[rows[i].id] = rows[i].stamp; }   /* each from slot 1, this game slot 0 */
    for (int i = 0; i < 9; ++i)
    {   /* the discard from slot 1, forwarded by the world server after it erased the record, in the record's own second */
        if (GoneIgnoredAsOlder(1, keptOld[rows[i].id], rows[i].stamp) == 0) keptOld.erase(rows[i].id);
        if (GoneFromServerVerdict(1, keptNew[rows[i].id], rows[i].stamp, 0) == kGoneApply) keptNew.erase(rows[i].id);
    }
    if (keptOld.size() != 9) Fail("lotc gone scene: the rule before D05 no longer keeps the nine logged records - the scene's red case changed");
    if (!keptNew.empty()) Fail("lotc gone scene: a record the world server erased is still kept here for the sweep to build again");
}
/* G20 wiring: the received gone takes the server's verdict before it drops the entry, keeps the own-write exception, counts and says */
void t_lotc_gone_wiring()
{
    const std::string st = T313ReadFile("../coop-plugin/store.cpp");
    if (st.empty()) { Fail("lotc gone wiring: store.cpp could not be read"); return; }
    const size_t fn = st.find("void ApplyRemoteGoneImpl(const std::string& worldId, long long stamp, const char* from, int discard)");
    const size_t ow = fn == std::string::npos ? fn : st.find("const int ownWrite = (g_mySlot >= 0 && it->second.owner == g_mySlot) ? 1 : 0;", fn);
    const size_t gv = fn == std::string::npos ? fn : st.find("const int gv = sqbirth::GoneFromServerVerdict(discard, it->second.writtenAt, stamp, ownWrite);", fn);
    const size_t ex = fn == std::string::npos ? fn : st.find("if (gv == sqbirth::kGoneIgnoreOwnWrite) return;", fn);
    const size_t dr = fn == std::string::npos ? fn : st.find("if (sqbirth::GoneSetsDeletedMark(discard) == 0) { DropEntryHere(worldId, false); ++g_goneDiscardRecv; }", fn);
    if (fn == std::string::npos || ow == std::string::npos || gv == std::string::npos || ex == std::string::npos || dr == std::string::npos || !(ow < gv && gv < ex && ex < dr))
        Fail("lotc gone wiring: the received gone does not take the server's verdict before it drops the entry");
    if (st.find(" goneSameSecond[applied,ownKept,ignoredNewer]=") == std::string::npos || st.find("if (g_goneSameSecondLines < 200)") == std::string::npos)
        Fail("lotc gone wiring: the counters or the capped line are missing");
}
/* G15: the action on a partly stale record, the build and the wake */
void t_lotc_onebody_some_action()
{
    using namespace onebody;
    if (SomeHereAction(kRefuseSomeHere, 2) != kSomeStripped || SomeHereBuilds(kSomeStripped) != 1) Fail("lotc onebody: a record cut of the people here is not built");
    if (SomeHereAction(kRefuseSomeHere, -1) != kSomeRefused || SomeHereBuilds(kSomeRefused) != 0) Fail("lotc onebody: a record not cut is built whole - a second body");
    if (SomeHereAction(kRefuseSomeHere, 0) != kSomeWhole) Fail("lotc onebody: nobody here any more at the cut - built whole as before");
    if (SomeHereAction(kBuild, -1) != kSomeWhole || SomeHereAction(kRefuseAllHere, -1) != kSomeWhole) Fail("lotc onebody: another verdict is not this rule's");
    if (WakeRefuseSome(1, 0, kRefuseSomeHere, kSomeStripped) != 1 || WakeSomeRebuilds(kSomeStripped) != 1) Fail("lotc onebody: an older copy of a cut record is woken (its container may hold the person)");
    if (WakeRefuseSome(1, 0, kRefuseSomeHere, kSomeRefused) != 1 || WakeSomeRebuilds(kSomeRefused) != 0) Fail("lotc onebody: a copy whose record could not be cut is woken, or rebuilt");
    if (WakeRefuseSome(1, 0, kRefuseSomeHere, kSomeWhole) != 0 || WakeRefuseSome(1, 0, kBuild, kSomeWhole) != 0) Fail("lotc onebody: a wake with nobody here is refused");
    if (WakeRefuseSome(0, 0, kRefuseSomeHere, kSomeStripped) != 0 || WakeRefuseSome(-1, 0, kRefuseSomeHere, kSomeStripped) != 0) Fail("lotc onebody: a player's, peer's or stand-in's squad is refused");
    if (WakeRefuseSome(1, 1, kRefuseSomeHere, kSomeStripped) != 0) Fail("lotc onebody: an area record is refused");
    if (std::string(SomeHereName(kSomeStripped)) == std::string(SomeHereName(kSomeRefused)) || std::string(SomeHereName(kSomeWhole)) != "built whole") Fail("lotc onebody: the names");
}
/* G15: the audit's case (MP10) - squad A of three bandits, one caged here in squad B; A's record lists all three. Before D27 the
   record was built whole (the prisoner twice); now he is cut out, A is built with the two others, and the next judge on the cut record
   builds and wakes it (no loop of refusals) */
void t_lotc_onebody_cage_scene()
{
    using namespace onebody;
    std::vector<uidkeep::Entry> a;
    a.push_back(uidkeep::Entry(101u, 1u, 10u)); a.push_back(uidkeep::Entry(102u, 1u, 11u)); a.push_back(uidkeep::Entry(103u, 1u, 12u));
    const std::string listA = uidkeep::Encode(a);
    const int here = PersonHereElsewhere(0, 0, 0) + PersonHereElsewhere(1, 1, 0) + PersonHereElsewhere(0, 0, 0);   /* 10 and 12: no body here; 11: in squad B */
    const int v = Verdict(1, 3, here);
    if (v != kRefuseSomeHere) Fail("lotc onebody scene: one of three caged elsewhere is not 'some here'");
    if (Refuses(v) != 0 || WakeRefuse(1, 0, v) != 0) Fail("lotc onebody scene: the rule before D27 changed - it still builds such a record whole (the second body this guard closes)");
    const int act = SomeHereAction(v, 1);
    if (act != kSomeStripped || SomeHereBuilds(act) != 1) Fail("lotc onebody scene: A is not built with the prisoner cut out");
    std::string less;
    std::vector<uidkeep::Entry> left;
    if (uidkeep::RemoveUid(listA, 11u, &less) != 1 || !uidkeep::Decode(less, &left) || left.size() != 2 || left[0].uid != 10u || left[1].uid != 12u)
        Fail("lotc onebody scene: the cut list does not keep the two others alone");
    const int v2 = Verdict(1, (int)left.size(), 0);
    if (v2 != kBuild || WakeRefuseSome(1, 0, v2, SomeHereAction(v2, 0)) != 0) Fail("lotc onebody scene: the cut record is refused again - a loop of refusals");
    if (WakeRefuseSome(1, 0, v, act) != 1 || WakeSomeRebuilds(act) != 1) Fail("lotc onebody scene: an older copy of A is woken whole");
}
/* the squad file T802Squad builds (A: hand 11, B: hand 22) carrying the members' list `text` in place of its base town - the same
   bytes test_main.cpp's T1429s17Bytes makes */
static std::vector<char> LotcSquadBytes(const std::string& text, bool withA, bool withB)
{
    std::vector<char> b = T802Squad(withA, withB, -1, false, true, 6), from, to;
    coopown::RecPutI32(&from, 8); from.insert(from.end(), "basetown", "basetown" + 8); coopown::RecPutI32(&from, 4); from.insert(from.end(), "tw-1", "tw-1" + 4);
    const std::string key(coopown::kRecUidKeepKey);
    coopown::RecPutI32(&to, (int)key.size()); to.insert(to.end(), key.begin(), key.end()); coopown::RecPutI32(&to, (int)text.size()); to.insert(to.end(), text.begin(), text.end());
    std::vector<char>::iterator at = std::search(b.begin(), b.end(), from.begin(), from.end());
    if (at == b.end()) { b.clear(); return b; }
    const size_t pos = (size_t)(at - b.begin());
    b.erase(b.begin() + pos, b.begin() + pos + from.size());
    b.insert(b.begin() + pos, to.begin(), to.end());
    return b;
}
/* G15: the cut on the record's bytes - the person and his list entry out, the other kept; all or nothing */
void t_lotc_onebody_strip_bytes()
{
    using namespace onebody;
    const std::vector<char> ab = LotcSquadBytes("11.1=2@500.1;22.1=3@600.1;", true, true), bOnly = LotcSquadBytes("22.1=3@600.1;", false, true);
    if (ab.empty() || bOnly.empty()) { Fail("lotc onebody strip: the fixture did not build"); return; }
    std::vector<std::string> hands;
    hands.push_back(coopown::HandId(11, 1));
    std::vector<char> out;
    int why = -1;
    if (StripPeople(&ab[0], ab.size(), hands, &out, &why) != 1 || why != coopown::kStripOk || out != bOnly) Fail("lotc onebody strip: A is not cut out with his entry, B kept byte for byte");
    std::string text;
    std::vector<uidkeep::Entry> e;
    if (out.empty() || coopown::RecordUidKeepOf(&out[0], out.size(), &text) != coopown::kRecUidKeepCarried || text != "22.1=3@600.1;" || !uidkeep::Decode(text, &e) || e.size() != 1)
        Fail("lotc onebody strip: the cut record's list still names A");
    hands.clear(); hands.push_back(coopown::HandId(99, 1));
    if (StripPeople(&ab[0], ab.size(), hands, &out, &why) != -1 || why == coopown::kStripOk || !out.empty()) Fail("lotc onebody strip: a person the record does not hold is reported cut");
    hands.clear(); hands.push_back(coopown::HandId(11, 1)); hands.push_back(coopown::HandId(99, 1));
    if (StripPeople(&ab[0], ab.size(), hands, &out, &why) != -1 || !out.empty()) Fail("lotc onebody strip: a half-cut record is handed back");
    const std::vector<std::string> none;
    if (StripPeople(&ab[0], ab.size(), none, &out, &why) != -1 || why != coopown::kStripParse) Fail("lotc onebody strip: an empty list of people is reported cut");
}
/* G15 wiring: the build cuts before it loads the file, the wake refuses and queues the rebuild, the cut reads back, the REPORT counts */
void t_lotc_onebody_wiring()
{
    const std::string st = T313ReadFile("../coop-plugin/store.cpp");
    if (st.empty()) { Fail("lotc onebody wiring: store.cpp could not be read"); return; }
    const size_t cf = st.find("static int CreateUnknownSquad(const Record& r, const char* road)");
    const size_t cs = cf == std::string::npos ? cf : st.find("const int n = OneBodyStripHere(r.worldId, &cut, &why);", cf);
    const size_t cb = cf == std::string::npos ? cf : st.find("if (onebody::SomeHereBuilds(act) == 0) return sqwreg::kCreateFailed;", cf);
    const size_t lp = cf == std::string::npos ? cf : st.find("if (LoadPod(c, &r.file, &modName) != 1)", cf);
    if (cf == std::string::npos || cs == std::string::npos || cb == std::string::npos || lp == std::string::npos || !(cs < cb && cb < lp))
        Fail("lotc onebody wiring: the build does not cut the people here before it loads the record's file");
    const size_t wa = st.find("void detour_activate(void* platoon)");
    const size_t ws = wa == std::string::npos ? wa : st.find("const int n = OneBodyStripHere(wid, &cut, &why);", wa);
    const size_t wr = wa == std::string::npos ? wa : st.find("if (onebody::WakeSomeRebuilds(act) != 0) { ++g_oneBodySomeStripped; g_oneBodySomeCut += n; ++g_oneBodySomeWakeRebuild; g_swBuildWait.insert(wid); }", wa);
    if (wa == std::string::npos || ws == std::string::npos || wr == std::string::npos || ws > wr) Fail("lotc onebody wiring: the wake of a partly stale copy is not refused and rebuilt");
    if (st.find("if (onebody::StripPeople(&b[0], b.size(), hands, &out, &code) != (int)hands.size() || out.empty())") == std::string::npos
        || st.find("if (!ReadFileBytes(file, &back) || back != out) { WriteFileBytes(file, b, true);") == std::string::npos)
        Fail("lotc onebody wiring: the cut is not all-or-nothing, or not read back");
    if (st.find(" oneBodySome[stripped,cut,refused,wakeRefused,wakeRebuild]=") == std::string::npos) Fail("lotc onebody wiring: the REPORT counters are missing");
}
/* D29 wiring: a hire promise released with its OK sent and no DONE is counted and named */
void t_lotc_hire_wiring()
{
    const std::string h = T313ReadFile("../coop-plugin/hire.cpp");
    if (h.empty()) { Fail("lotc hire wiring: hire.cpp could not be read"); return; }
    const size_t fp = h.find("void HireForgetPeer(int slot)");
    const size_t ct = fp == std::string::npos ? fp : h.find("++g_okNoDoneAtLeave;", fp);
    const size_t gf = fp == std::string::npos ? fp : h.find("GiveForgetPeer(slot);", fp);
    if (fp == std::string::npos || ct == std::string::npos || gf == std::string::npos || ct > gf) Fail("lotc hire wiring: the released promise with no DONE is not counted where the asker's rows go");
    if (h.find(" okNoDoneAtLeave=\" + N(g_okNoDoneAtLeave)") == std::string::npos) Fail("lotc hire wiring: the REPORT counter is missing");
}

}   /* namespace suite */

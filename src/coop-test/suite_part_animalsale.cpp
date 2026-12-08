/* src/coop-test/suite_part_animalsale.cpp - THE OFFLINE SUITE: selling an animal to an animal trader, THE SHORT TRIAL (2026-12-08,
 * conseil/seances/2026-12-08-vente-animaux/ETUDE.md). Nothing moves in the trial: the offer is shown, never paid.
 *
 * The rule: src/common/animalsale.h (age classes and factors, the stats factor and its bounds, the species' base from the window's
 * rows, half of P_equiv rounded to 10 c with its floor and ceiling, a species not sold, the stock cap per species, the grey line).
 * The wiring: hire.cpp AnimalSaleWatch / AsReadWindow on the safe point, reads only.
 * THE WINDOW (2026-12-08, the user's ask: a window of the mod instead of the chat line): the rows as the player reads them, the
 * trial's greyed VENDRE, the words and their accents for the font, the windows' states, the bag rule, and hire.cpp's windows' wiring.
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for.
 */
#include <algorithm>
#include <string>
#include <vector>
#include "suite.h"
#include "../common/animalsale.h"

namespace suite {
namespace {

animalsale::Row AsRow(const char* sp, float age, float mean, int price)
{
    animalsale::Row r; r.species = sp; r.age = age; r.statsMean = mean; r.statsHave = mean > 0.0f ? 1 : 0; r.price = price;
    return r;
}
animalsale::Animal AsAnimal(const char* sp, const char* shown, float age, float mean)
{
    animalsale::Animal a; a.species = sp; a.shown = shown; a.age = age; a.statsMean = mean; a.statsHave = mean > 0.0f ? 1 : 0;
    return a;
}

}   /* namespace */

/* age classes, the age factor and the player's words */
void t_animalsale_age()
{
    using namespace animalsale;
    if (AgeClass(0.0f) != kAgeBaby || AgeClass(0.249f) != kAgeBaby || AgeClass(0.25f) != kAgeYoung || AgeClass(0.749f) != kAgeYoung
        || AgeClass(0.75f) != kAgeAdult || AgeClass(1.0f) != kAgeAdult)
        Fail("animalsale age: the classes are not baby < 0.25 <= young < 0.75 <= adult");
    if (AgeFactor(0.0f) != kAgeBase || AgeFactor(1.0f) != kAgeBase + kAgeSlope || AgeFactor(-3.0f) != AgeFactor(0.0f) || AgeFactor(7.0f) != AgeFactor(1.0f))
        Fail("animalsale age: F_age is not 0.35 + 0.65 x age bounded to 0..1");
    if (AgeWord(kAgeBaby) != "b\xC3\xA9" "b\xC3\xA9" || AgeWord(kAgeYoung) != "jeune" || AgeWord(kAgeAdult) != "adulte")
        Fail("animalsale age: the player's words are not bebe / jeune / adulte (UTF-8)");
}

/* the stats factor, the rounding, the floor and the ceiling */
void t_animalsale_price()
{
    using namespace animalsale;
    if (StatsFactor(10.0f, 10.0f, 1) != 1.0f || StatsFactor(30.0f, 10.0f, 1) != kStatsMax || StatsFactor(1.0f, 10.0f, 1) != kStatsMin)
        Fail("animalsale price: F_stats is not mean / ref bounded 0.75..1.25");
    if (StatsFactor(30.0f, 10.0f, 0) != 1.0f || StatsFactor(30.0f, 0.0f, 1) != 1.0f || StatsFactor(0.0f, 10.0f, 1) != 1.0f)
        Fail("animalsale price: a missing stat mean does not count as 1");
    const float six[6] = { 6.0f, 12.0f, 18.0f, 6.0f, 12.0f, 6.0f };
    if (StatsMean6(six) != 10.0f || StatsMean6(0) != 0.0f) Fail("animalsale price: the mean of the six stats is wrong");
    if (Round10(244.9) != 240 || Round10(245.0) != 250 || Round10(4.0) != 0 || Down10(781.25) != 780) Fail("animalsale price: the rounding to 10 c is wrong");
    /* a young garu in stock at 600 c, age 0.2, stats at the reference: P_esp = 600 / 0.48 = 1250 */
    std::vector<Row> rows;
    rows.push_back(AsRow("garu", 0.2f, 10.0f, 600));
    const Base b = BaseOf(rows, "garu");
    if (b.rows != 1 || b.pEsp < 1249.9 || b.pEsp > 1250.1 || b.ref != 10.0f || b.refHave != 1) Fail("animalsale price: the species' base from one row is not 1250 c (ref 10)");
    if (OfferFromBase(b.pEsp, b.ref, b.refHave, 0.2f, 10.0f, 1) != 300) Fail("animalsale price: the same garu is not offered half its price (300 c)");
    if (OfferFromBase(b.pEsp, b.ref, b.refHave, 1.0f, 10.0f, 1) != 630) Fail("animalsale price: an average adult is not offered half of P_esp, rounded (625 -> 630)");
    if (OfferFromBase(b.pEsp, b.ref, b.refHave, 1.0f, 40.0f, 1) != 780) Fail("animalsale price: a strong adult is not held at the ceiling 0.5 x P_esp x 1.25 rounded down (780)");
    if (OfferFromBase(10.0, 0.0f, 0, 0.0f, 0.0f, 0) != kFloor) Fail("animalsale price: a tiny offer is not raised to the floor (10 c)");
    if (OfferFromBase(0.0, 10.0f, 1, 1.0f, 10.0f, 1) != 0 || OfferFromBase(-5.0, 10.0f, 1, 1.0f, 10.0f, 1) != 0) Fail("animalsale price: no base gives a price");
    if (OfferFromBase(1e9, 10.0f, 1, 1.0f, 10.0f, 1) != 0) Fail("animalsale price: a misread base above the sanity bound is shown as a price");
    /* never more than the window's own price for the same animal: half, so a buy and a sale always lose half */
    for (int p = 10; p <= 5000; p += 70)
        for (int a = 0; a <= 10; ++a)
        {
            std::vector<Row> one; one.push_back(AsRow("x", 0.1f * a, 10.0f, p));
            const Base bb = BaseOf(one, "x");
            const int o = OfferFromBase(bb.pEsp, bb.ref, bb.refHave, 0.1f * a, 10.0f, 1);
            if (o < kFloor || (p >= 40 && o > p / 2 + 5) || o % 10 != 0) { Fail("animalsale price: the offer for the window's own animal is not about half its price (price " + I(p) + ", offer " + I(o) + ")"); a = 11; p = 6000; }
        }
    /* two rows: the base is the mean of the two estimates; a row of another species or without a price is not used */
    rows.push_back(AsRow("garu", 1.0f, 10.0f, 1350));
    rows.push_back(AsRow("goat", 1.0f, 5.0f, 9999));
    rows.push_back(AsRow("garu", 0.5f, 10.0f, 0));
    const Base b2 = BaseOf(rows, "garu");
    if (b2.rows != 2 || b2.pEsp < 1299.9 || b2.pEsp > 1300.1) Fail("animalsale price: the base of two rows is not the mean of their estimates (1300)");
    if (BaseOf(rows, "").rows != 0 || BaseOf(rows, "bull").rows != 0) Fail("animalsale price: an unread or absent species has a base");
}

/* a species not sold, no price, the stock cap, and the order of the animals */
void t_animalsale_offers()
{
    using namespace animalsale;
    std::vector<Row> rows;
    rows.push_back(AsRow("garu", 0.2f, 10.0f, 600));
    rows.push_back(AsRow("garu", 0.2f, 10.0f, 600));
    rows.push_back(AsRow("bull", 0.2f, 20.0f, 1000));
    std::vector<Cap> caps;
    caps.push_back(Cap("garu", 4));
    caps.push_back(Cap("bull", 3));
    caps.push_back(Cap("goat", 5));
    caps.push_back(Cap("goat", 2));
    if (CapOf(caps, "goat") != 7 || CapOf(caps, "garu") != 4 || CapOf(caps, "crab") != -1 || CapOf(caps, "") != -1) Fail("animalsale offers: the cap per species is not the template's maximum added up");
    if (CapFromValues(1, 4) != 4 || CapFromValues(4, 1) != 4 || CapFromValues(-3, -1) != 0) Fail("animalsale offers: the entry's maximum is not the larger of its first two values");
    std::vector<Animal> mine;
    mine.push_back(AsAnimal("garu", "Garu", 0.2f, 10.0f));
    mine.push_back(AsAnimal("crab", "Crabe", 1.0f, 10.0f));
    mine.push_back(AsAnimal("goat", "Ch\xC3\xA8vre", 1.0f, 10.0f));
    mine.push_back(AsAnimal("garu", "Garu", 1.0f, 10.0f));
    mine.push_back(AsAnimal("garu", "Garu", 1.0f, 10.0f));
    mine.push_back(AsAnimal("", "Animal", 1.0f, 10.0f));
    const std::vector<Offer> o = Offers(rows, caps, mine);
    if (o.size() != mine.size()) { Fail("animalsale offers: not one offer per animal"); return; }
    if (o[0].verdict != kOfferPrice || o[0].price != 300) Fail("animalsale offers: a garu he sells is not priced (300 c)");
    if (o[1].verdict != kOfferNotSold) Fail("animalsale offers: a species he does not sell is not refused");
    if (o[2].verdict != kOfferNoPrice) Fail("animalsale offers: a species of his template with none in the window has a price");
    if (o[3].verdict != kOfferPrice || o[3].stockNow != 3 || o[3].stockMax != 4) Fail("animalsale offers: the second garu does not count the first one in the stock (3 of 4)");
    if (o[4].verdict != kOfferStockFull || o[4].stockNow != 4) Fail("animalsale offers: the stock at the template's maximum is not full");
    if (o[5].verdict != kOfferNotSold) Fail("animalsale offers: an animal whose race did not read is not refused");
    /* no template read: a species in the window is still bought, without a cap; one not in the window is refused */
    std::vector<Cap> none;
    std::vector<Animal> many;
    for (int i = 0; i < 6; ++i) many.push_back(AsAnimal("garu", "Garu", 0.5f, 10.0f));
    many.push_back(AsAnimal("goat", "Ch\xC3\xA8vre", 1.0f, 10.0f));
    const std::vector<Offer> o2 = Offers(rows, none, many);
    for (int i = 0; i < 6; ++i) if (o2[i].verdict != kOfferPrice || o2[i].stockMax != -1) Fail("animalsale offers: with no template, a species in the window is capped or refused");
    if (o2[6].verdict != kOfferNotSold) Fail("animalsale offers: with no template, a species not in the window is bought");
    /* the stock already full before any sale */
    std::vector<Cap> tight; tight.push_back(Cap("garu", 2));
    std::vector<Animal> one; one.push_back(AsAnimal("garu", "Garu", 0.2f, 10.0f));
    if (Offers(rows, tight, one)[0].verdict != kOfferStockFull) Fail("animalsale offers: a window already at the maximum takes one more");
}

/* the grey line: plain French, UTF-8, no long dash nor middle dot, at most six animals named */
void t_animalsale_line()
{
    using namespace animalsale;
    std::vector<Animal> a; std::vector<Offer> o;
    if (!OfferLine(a, o).empty()) Fail("animalsale line: a line with no animal");
    Offer p1; p1.verdict = kOfferPrice; p1.price = 240;
    Offer p2; p2.verdict = kOfferPrice; p2.price = 900;
    Offer nos; nos.verdict = kOfferNotSold;
    Offer full; full.verdict = kOfferStockFull;
    a.push_back(AsAnimal("garu", "Garu", 0.3f, 10.0f)); o.push_back(p1);
    a.push_back(AsAnimal("bull", "Boeuf", 0.9f, 10.0f)); o.push_back(p2);
    a.push_back(AsAnimal("goat", "Ch\xC3\xA8vre", 0.9f, 10.0f)); o.push_back(nos);
    a.push_back(AsAnimal("garu", "Garu", 0.1f, 10.0f)); o.push_back(full);
    const std::string want = std::string("Ce marchand vous offrirait : Garu (jeune) 240 c, Boeuf (adulte) 900 c. Ch\xC3\xA8vre (adulte) : il n'ach\xC3\xA8te pas cette esp\xC3\xA8") + "ce."
                             + " Garu (b\xC3\xA9" + "b\xC3\xA9) : stock plein. Rien n'est vendu pour l'instant.";
    const std::string got = OfferLine(a, o);
    if (got != want) Fail("animalsale line: the line is not the expected one: [" + got + "]");
    std::vector<Animal> a1(1, a[2]); std::vector<Offer> o1(1, nos);
    if (OfferLine(a1, o1).find("Ce marchand ne vous offrirait rien.") != 0) Fail("animalsale line: a line with no price does not say he offers nothing");
    std::vector<Animal> a8; std::vector<Offer> o8;
    for (int i = 0; i < 8; ++i) { a8.push_back(a[0]); o8.push_back(p1); }
    const std::string l8 = OfferLine(a8, o8);
    if (l8.find(" Et 2 autres animaux.") == std::string::npos) Fail("animalsale line: more than six animals are not counted (" + l8 + ")");
    a8.pop_back(); o8.pop_back();
    if (OfferLine(a8, o8).find(" Et 1 autre animal.") == std::string::npos) Fail("animalsale line: one more animal is not said in the singular");
    const char* const banned[3] = { "\xE2\x80\x94", "\xE2\x80\x93", "\xC2\xB7" };   /* long dash, short dash, middle dot */
    const std::string all = got + l8 + OfferLine(a1, o1) + ReasonWords(kOfferNoPrice);
    for (int i = 0; i < 3; ++i) if (all.find(banned[i]) != std::string::npos) Fail("animalsale line: a long dash or a middle dot in the player's text");
    if (all.find("uid") != std::string::npos || all.find("verdict") != std::string::npos || all.find("[") != std::string::npos) Fail("animalsale line: a developer word in the player's text");
    /* species shown */
    if (SpeciesShown("Garru") != "Garu" || SpeciesShown("Pack Bull") != "Boeuf" || SpeciesShown("Goat") != "Ch\xC3\xA8vre" || SpeciesShown("Bonedog") != "Bonedog"
        || SpeciesShown("Crab") != "Crabe")
        Fail("animalsale line: an English race name of the traders' stock is not shown in French");
    if (SpeciesShown("Chien d'os") != "Chien d'os" || SpeciesShown("#ff0000Rouge") != "ff0000Rouge" || SpeciesShown("?") != "Animal" || SpeciesShown("") != "Animal"
        || SpeciesShown(std::string(40, 'x')).size() != 24)
        Fail("animalsale line: another race name is not kept as the game names it (no '#', 24 bytes at most)");
    if (IntText(0) != "0" || IntText(240) != "240" || IntText(-15) != "-15" || IntText(1000000) != "1000000") Fail("animalsale line: the number text is wrong");
}

/* the wiring: hire.cpp reads the open animal buying window once, at the safe point, and moves nothing */
void t_animalsale_wiring()
{
    std::string h = T313ReadFile("../coop-plugin/hire.cpp");
    h.erase(std::remove(h.begin(), h.end(), '\r'), h.end());
    if (h.empty()) { Fail("animalsale wiring: hire.cpp not readable"); return; }
    if (h.find("#include \"../common/animalsale.h\"") == std::string::npos) Fail("animalsale wiring: hire.cpp does not include the rule");
    const size_t sp = h.find("void HireSafePointDrain()");
    const size_t spEnd = sp == std::string::npos ? sp : h.find("\n}\n", sp);
    if (sp == std::string::npos || spEnd == std::string::npos || h.substr(sp, spEnd - sp).find("AnimalSaleWatch(blocked);") == std::string::npos)
        Fail("animalsale wiring: the watch is not on the safe point");
    const size_t blk = h.find("// ---- ANIMAL SALE, THE SHORT TRIAL AND THE [ANIMALSALE] MEASURE");
    const size_t blkEnd = blk == std::string::npos ? blk : h.find("// Hirer, design step 5: take over and hire.", blk);
    if (blk == std::string::npos || blkEnd == std::string::npos) { Fail("animalsale wiring: the trial's block is not found"); return; }
    const std::string b = h.substr(blk, blkEnd - blk);
    if (b.find("vt0 == (void*)(Base() + (uintptr_t)kBuyAnimalRva)") == std::string::npos) Fail("animalsale wiring: the window is not known by its handler's vtable entry 0 (AnimalBuyingConfirm)");
    if (b.find("if (handler == g_asHandler && win == g_asWin)") == std::string::npos || b.find("AsReadWindow(win, handler, 1);") == std::string::npos
        || b.find("AsReadWindow(win, handler, 0);") == std::string::npos || b.find("const int logIt = (measure && g_asLogged < kAsLogWindowsMax) ? 1 : 0;") == std::string::npos)
        Fail("animalsale wiring: a window is not measured once (its later reads are for the window only)");
    if (b.find("animalsale::Offers(rows, caps, animals)") == std::string::npos || b.find("animalsale::OfferLine(animals, offers)") == std::string::npos)
        Fail("animalsale wiring: the offers and the line do not come from the rule");
    if (b.find("g_asSnap.animals = animals; g_asSnap.offers = offers;") == std::string::npos) Fail("animalsale wiring: the offers are not kept for the window");
    if (b.find("d > animalsale::kNearUnits") == std::string::npos || b.find("net::IsUidMine(u)") == std::string::npos || b.find("IsPlayerFaction(FactionOfPod(c))") == std::string::npos
        || b.find("ReadAnimalAge01(c, &age)") == std::string::npos)
        Fail("animalsale wiring: the animals offered are not this game's own player-faction animals near the trader");
    if (b.find("g_asLogged < kAsLogWindowsMax") == std::string::npos || b.find("[ANIMALSALE] window #") == std::string::npos
        || b.find("rowsInTraderSquad=%d") == std::string::npos || b.find("squad animals NOT listed") == std::string::npos || b.find("price=%d inTraderSquad=%d role=%d") == std::string::npos)
        Fail("animalsale wiring: the measure does not write its spaced lines (rows, squad, offers)");
    /* reads only: no money, no character, no item moved, no engine confirm run */
    const char* const writes[] = { "TakeMoneyPod(", "SetFactionPod(", "RecruitPod(", "KeeperPotWritePod(", "BuyOrigPod(", "BuyCloseWindowPod(", "StoreMoneyAdjust(",
                                   "TakeLocalOwner(", "SendDone(", "Send(", "Hold(", "ItDestroyPod(", "->destroy(" };
    for (size_t i = 0; i < sizeof(writes) / sizeof(writes[0]); ++i)
        if (b.find(writes[i]) != std::string::npos) Fail(std::string("animalsale wiring: the trial's block calls ") + writes[i] + " (it must read only)");
}

/* THE WINDOW (2026-12-08): the rows as the player reads them, the trial's greyed VENDRE, the words, the accents for the font */
void t_animalsale_window()
{
    using namespace animalsale;
    Animal a = AsAnimal("garu", "Garu", 0.5f, 10.0f);
    a.name = "Poussin"; a.strength = 33.4f; a.toughness = 41.6f;
    Offer p; p.verdict = kOfferPrice; p.price = 240;
    WinRow r = WinRowOf(a, p);
    if (r.name != "Poussin" || r.species != "Garu" || r.age != "jeune" || r.strength != "33" || r.toughness != "42" || r.offer != "240 c" || r.priced != 1)
        Fail("animalsale window: a priced row does not read Poussin / Garu / jeune / 33 / 42 / 240 c");
    if (r.sellEnabled != 0 || SellEnabled(kOfferPrice) != 0)
        Fail("animalsale window: THE TRIAL - a VENDRE button is lit (nothing may be sold yet)");
    /* the reasons, short for the column; a price of 0 is never shown as a price */
    Offer nos; nos.verdict = kOfferNotSold;
    Offer full; full.verdict = kOfferStockFull;
    Offer bag; bag.verdict = kOfferBagFull;
    Offer nop; nop.verdict = kOfferNoPrice;
    Offer zero; zero.verdict = kOfferPrice; zero.price = 0;
    if (WinRowOf(a, nos).offer != "n'ach\xC3\xA8te pas cette esp\xC3\xA8" "ce" || WinRowOf(a, full).offer != "stock plein" || WinRowOf(a, bag).offer != "sac non vide"
        || WinRowOf(a, nop).offer != "pas de prix (aucun en vente)" || WinRowOf(a, zero).priced != 0 || WinRowOf(a, zero).offer != "pas de prix (aucun en vente)")
        Fail("animalsale window: a reason is not the expected short words");
    if (WinRowOf(a, nos).priced != 0 || WinRowOf(a, nos).sellEnabled != 0) Fail("animalsale window: a refused row is priced or lit");
    /* no name: the species; unread stats: "?"; a long name cut at a character's edge */
    Animal b = AsAnimal("goat", "Ch\xC3\xA8vre", 0.9f, 0.0f);
    WinRow rb = WinRowOf(b, p);
    if (rb.name != "Ch\xC3\xA8vre" || rb.strength != "?" || rb.toughness != "?" || rb.age != "adulte") Fail("animalsale window: no name / unread stats are not the species / '?'");
    b.name = "?"; if (WinRowOf(b, p).name != "Ch\xC3\xA8vre") Fail("animalsale window: a name '?' is not replaced by the species");
    Animal shownless = AsAnimal("x", "", 0.0f, 0.0f);
    if (WinRowOf(shownless, p).species != "Animal" || WinRowOf(shownless, p).age != "b\xC3\xA9" "b\xC3\xA9") Fail("animalsale window: no species shown is not 'Animal' / a baby is not bebe");
    if (ClipUtf8("abc", 22) != "abc" || ClipUtf8(std::string(30, 'x'), 22) != std::string(19, 'x') + "..." || ClipUtf8("a\x01" "b", 22) != "ab")
        Fail("animalsale window: a name is not cut to 22 bytes with '...' (control bytes dropped)");
    std::string accented;
    for (int i = 0; i < 12; ++i) accented += "\xC3\xA9";   /* 24 bytes of e-acute */
    const std::string cut = ClipUtf8(accented, 22);
    if (cut.size() > 22 || cut != std::string(accented, 0, 18) + "...") Fail("animalsale window: a cut name splits a character (" + cut + ")");
    if (StatText(-1.0f, 1) != "?" || StatText(1e9f, 1) != "?" || StatText(0.4f, 1) != "0" || StatText(99.5f, 1) != "100") Fail("animalsale window: a stat's text is wrong");
    /* at most kWinRowsMax rows, the rest counted */
    std::vector<Animal> many; std::vector<Offer> offs;
    for (int i = 0; i < 11; ++i) { many.push_back(a); offs.push_back(p); }
    if (WinRows(many, offs).size() != (size_t)kWinRowsMax || WinMore(many, offs) != 3 || MoreLine(3) != "Et 3 autres animaux." || MoreLine(1) != "Et 1 autre animal." || !MoreLine(0).empty())
        Fail("animalsale window: more than 8 animals are not cut to 8 rows and counted");
    std::vector<Animal> none; std::vector<Offer> noo;
    if (!WinRows(none, noo).empty() || WinMore(none, noo) != 0) Fail("animalsale window: no animal gives rows");
    /* the window is rebuilt only when what it shows changes */
    const std::vector<WinRow> r1 = WinRows(many, offs);
    std::vector<Offer> offs2 = offs; offs2[2].price = 250;
    if (WinKey(r1, 3) != WinKey(WinRows(many, offs), 3) || WinKey(r1, 3) == WinKey(WinRows(many, offs2), 3) || WinKey(r1, 3) == WinKey(r1, 2))
        Fail("animalsale window: the window's key does not follow what it shows");
    /* the small window's line */
    if (BarLine(0) != "Aucun de vos animaux n'est pr\xC3\xA8s de ce marchand." || BarLine(1) != "Un de vos animaux est pr\xC3\xA8s de ce marchand."
        || BarLine(3) != "3 de vos animaux sont pr\xC3\xA8s de ce marchand.")
        Fail("animalsale window: the small window's line is wrong");
    if (NoteLine() != "La vente arrive bient\xC3\xB4t : rien n'est vendu pour l'instant.") Fail("animalsale window: the trial's line is not 'La vente arrive bientot : rien n'est vendu pour l'instant.'");
    if (ColHead(1) != "Esp\xC3\xA8" "ce" || ColHead(2) != "\xC3\x82" "ge" || ColHead(0) != "Nom" || ColHead(5) != "Offre" || !ColHead(6).empty()) Fail("animalsale window: a column head is wrong");
    /* every word of the windows: plain French, no long dash nor middle dot, no developer word, and every accent probed in the font */
    std::string all = BarTitle() + ListTitle() + OpenCaption() + SellCaption() + CloseCaption() + HeadLine() + NoteLine() + EmptyLine() + BarLine(0) + BarLine(1) + BarLine(5) + MoreLine(1) + MoreLine(4);
    for (int i = 0; i < kCols; ++i) all += ColHead(i);
    for (int v = 0; v <= 4; ++v) all += WinReason(v);
    for (int c = 0; c <= 2; ++c) all += AgeWord(c);
    all += SpeciesShown("Goat") + SpeciesShown("Garru") + SpeciesShown("Pack Bull") + SpeciesShown("Bonedog") + SpeciesShown("Crab") + PriceText(1234);
    const char* const banned[3] = { "\xE2\x80\x94", "\xE2\x80\x93", "\xC2\xB7" };
    for (int i = 0; i < 3; ++i) if (all.find(banned[i]) != std::string::npos) Fail("animalsale window: a long dash or a middle dot in the player's text");
    if (all.find("uid") != std::string::npos || all.find("verdict") != std::string::npos || all.find("[") != std::string::npos || all.find("_") != std::string::npos)
        Fail("animalsale window: a developer word in the player's text");
    const std::vector<unsigned int> cps = CodePoints(all);
    for (size_t i = 0; i < cps.size(); ++i)
    {
        if (cps[i] < 0x80u) continue;
        int probed = 0;
        for (int k = 0; k < kAccentProbeN; ++k) if (kAccentProbe[k] == cps[i]) probed = 1;
        if (!probed) { Fail("animalsale window: a character of the words is not asked of the font (code " + I((int)cps[i]) + ")"); break; }
    }
    /* without the accents: every word in plain ASCII */
    const std::string plain = Ascii(all);
    for (size_t i = 0; i < plain.size(); ++i) if ((unsigned char)plain[i] >= 0x80) { Fail("animalsale window: a word without accents still holds a non-ASCII byte"); break; }
    if (Ascii("b\xC3\xA9" "b\xC3\xA9") != "bebe" || Ascii("\xC3\x82" "ge") != "Age" || Ascii("B\xC5\x93uf") != "Boeuf" || Ascii("bient\xC3\xB4t") != "bientot"
        || Ascii("\xC3\xA0 \xC3\xA7" "a") != "a ca" || Ascii("\xE2\x82\xAC") != "?" || Ascii("\xC3") != "?" || Ascii("ok") != "ok")
        Fail("animalsale window: the words without accents are wrong");
    if (ForFont("b\xC3\xA9" "b\xC3\xA9", 1) != "b\xC3\xA9" "b\xC3\xA9" || ForFont("b\xC3\xA9" "b\xC3\xA9", 0) != "bebe") Fail("animalsale window: ForFont does not follow the font test");
    if (AccentsFromProbe(1, kAccentProbeN, kAccentProbeN) != 1 || AccentsFromProbe(1, kAccentProbeN, kAccentProbeN - 1) != 0 || AccentsFromProbe(0, kAccentProbeN, kAccentProbeN) != 0
        || AccentsFromProbe(1, 2, 2) != 0)
        Fail("animalsale window: the accents are used without every probed code point in a found font");
    const std::vector<unsigned int> c2 = CodePoints("a\xC3\xA9\xC5\x93\xE2\x80\x99\xFF");
    if (c2.size() != 5 || c2[0] != 0x61u || c2[1] != 0xE9u || c2[2] != 0x153u || c2[3] != 0x2019u || c2[4] != 0xFFFDu) Fail("animalsale window: the UTF-8 reading is wrong");
}

/* the windows' states: the small one with the buying window, the list on VENDRE UN ANIMAL, FERMER back, gone when away or closed */
void t_animalsale_states()
{
    using namespace animalsale;
    if (WinNext(kWinNone, 1, 1, 0, 0) != kWinBar) Fail("animalsale states: the small window does not come with the buying window");
    if (WinNext(kWinNone, 1, 1, 1, 0) != kWinBar) Fail("animalsale states: a stale press opens the list straight away");
    if (WinNext(kWinBar, 1, 1, 0, 0) != kWinBar || WinNext(kWinBar, 1, 1, 1, 0) != kWinList) Fail("animalsale states: VENDRE UN ANIMAL does not open the list");
    if (WinNext(kWinBar, 1, 1, 0, 1) != kWinBar) Fail("animalsale states: FERMER on the small window does something");
    if (WinNext(kWinList, 1, 1, 0, 0) != kWinList || WinNext(kWinList, 1, 1, 0, 1) != kWinBar || WinNext(kWinList, 1, 1, 1, 0) != kWinList)
        Fail("animalsale states: the list does not stay, or FERMER does not go back to the small window");
    for (int s = kWinNone; s <= kWinList; ++s)
    {
        if (WinNext(s, 0, 1, 1, 0) != kWinNone) Fail("animalsale states: a window stays after the buying window closed");
        if (WinNext(s, 1, 0, 1, 0) != kWinNone) Fail("animalsale states: a window stays after the player walked away");
    }
    if (WinNext(7, 1, 1, 0, 0) != kWinBar) Fail("animalsale states: an unknown state is not read as the small window");
    if (KeepNear(100.0f, 1) != 1 || KeepNear(kKeepUnits, 1) != 1 || KeepNear(kKeepUnits + 1.0f, 1) != 0 || KeepNear(99999.0f, 0) != 1)
        Fail("animalsale states: near the trader is not within 500 u (nothing read keeps the windows)");
}

/* the bag: an animal with something in its bag is not bought (and not counted in the stock); an unread bag does not refuse */
void t_animalsale_bag()
{
    using namespace animalsale;
    std::vector<Row> rows;
    rows.push_back(AsRow("garu", 0.2f, 10.0f, 600));
    std::vector<Cap> caps; caps.push_back(Cap("garu", 3));
    std::vector<Animal> mine;
    Animal full = AsAnimal("garu", "Garu", 0.2f, 10.0f); full.bagItems = 2;
    Animal unread = AsAnimal("garu", "Garu", 0.2f, 10.0f);
    Animal empty = AsAnimal("garu", "Garu", 0.2f, 10.0f); empty.bagItems = 0;
    if (unread.bagItems != -1) Fail("animalsale bag: an animal's bag is not unread by default");
    mine.push_back(full); mine.push_back(unread); mine.push_back(empty);
    const std::vector<Offer> o = Offers(rows, caps, mine);
    if (o[0].verdict != kOfferBagFull || o[0].price != 0) Fail("animalsale bag: an animal with items in its bag is offered a price");
    if (o[1].verdict != kOfferPrice || o[1].stockNow != 1) Fail("animalsale bag: the full bag counts in the stock, or an unread bag refuses");
    if (o[2].verdict != kOfferPrice || o[2].stockNow != 2) Fail("animalsale bag: an empty bag is not priced in turn (stock 2 of 3)");
    if (std::string(VerdictLogWord(kOfferBagFull)) != "bagFull" || ReasonWords(kOfferBagFull) != "sac non vide" || WinReason(kOfferBagFull) != "sac non vide")
        Fail("animalsale bag: the full bag's words are wrong");
    /* a species he does not sell stays refused whatever the bag */
    Animal crab = AsAnimal("crab", "Crabe", 1.0f, 10.0f); crab.bagItems = 5;
    std::vector<Animal> one(1, crab);
    if (Offers(rows, caps, one)[0].verdict != kOfferNotSold) Fail("animalsale bag: a species not sold is said to have a full bag");
}

/* the windows' wiring: built in hire.cpp, ticked from coop.cpp, nothing sold, the chat line only as a fallback */
void t_animalsale_window_wiring()
{
    std::string h = T313ReadFile("../coop-plugin/hire.cpp");
    std::string c = T313ReadFile("../coop-plugin/coop.cpp");
    std::string hh = T313ReadFile("../coop-plugin/hire.h");
    h.erase(std::remove(h.begin(), h.end(), '\r'), h.end());
    c.erase(std::remove(c.begin(), c.end(), '\r'), c.end());
    hh.erase(std::remove(hh.begin(), hh.end(), '\r'), hh.end());
    if (h.empty() || c.empty() || hh.empty()) { Fail("animalsale window wiring: hire.cpp, coop.cpp or hire.h not readable"); return; }
    const std::string rule = T313ReadFile("../common/animalsale.h");
    if (rule.find("const int kSaleLive = 0;") == std::string::npos) Fail("animalsale window wiring: THE TRIAL - kSaleLive is not 0 (a VENDRE button could be lit)");
    if (hh.find("void AnimalSaleWinTick();") == std::string::npos || hh.find("void AnimalSaleWinTitleTick();") == std::string::npos) Fail("animalsale window wiring: hire.h does not declare the ticks");
    const size_t ui = c.find("coop::CageBtnTick();");
    if (ui == std::string::npos || c.find("coop::AnimalSaleWinTick();", ui) == std::string::npos || c.find("coop::AnimalSaleWinTick();") < c.find("orig_mainLoop(thisptr, time);"))
        Fail("animalsale window wiring: the window's tick is not with the UI ticks after the engine's loop");
    if (c.find("coop::AnimalSaleWinTitleTick();") == std::string::npos || c.find("coop::AnimalSaleWinTitleTick();") < c.find("coop::CageBtnTitleTick();"))
        Fail("animalsale window wiring: the title does not take the window down");
    const size_t blk = h.find("// ---- THE ANIMAL SALE WINDOWS");
    const size_t blkEnd = blk == std::string::npos ? blk : h.find("// Hirer, design step 5: take over and hire.", blk);
    if (blk == std::string::npos || blkEnd == std::string::npos) { Fail("animalsale window wiring: the windows' block is not found"); return; }
    const std::string b = h.substr(blk, blkEnd - blk);
    if (b.find("\"Kenshi_WindowC\"") == std::string::npos || b.find("\"Kenshi_Button2\"") == std::string::npos || b.find("\"Kenshi_TextboxStandardText\"") == std::string::npos
        || b.find("kLayers[2] = { \"Info\", \"Popup\" }") == std::string::npos)
        Fail("animalsale window wiring: the windows are not made with the game's skins on the Info layer, as the CAGE window");
    if (b.find("registerUnlinker(new AswUnlinker())") == std::string::npos) Fail("animalsale window wiring: no destroy notice drops the pointers");
    if (b.find("AswTickCatching(); }") == std::string::npos || b.find("__except (EXCEPTION_EXECUTE_HANDLER) { ++g_aswFaults; g_aswDead = true;") == std::string::npos)
        Fail("animalsale window wiring: the frame work is not behind SEH and a C++ catch");
    if (b.find("void AswOnOpen(MyGUI::Widget*) { ::InterlockedExchange(&g_aswPressOpen, 1); }") == std::string::npos
        || b.find("void AswOnClose(MyGUI::Widget*) { ::InterlockedExchange(&g_aswPressClose, 1); }") == std::string::npos)
        Fail("animalsale window wiring: a click handler does work (it must only raise a flag)");
    /* THE TRIAL: the VENDRE buttons carry no handler and follow SellEnabled; only VENDRE UN ANIMAL and FERMER are wired */
    size_t at = 0; int delegates = 0;
    while ((at = b.find("eventMouseButtonClick +=", at)) != std::string::npos) { ++delegates; ++at; }
    if (delegates != 2 || b.find("b->eventMouseButtonClick += MyGUI::newDelegate(AswOnOpen);") == std::string::npos
        || b.find("c->eventMouseButtonClick += MyGUI::newDelegate(AswOnClose);") == std::string::npos)
        Fail("animalsale window wiring: a VENDRE button is wired (only VENDRE UN ANIMAL and FERMER may be)");
    if (b.find("sb->setEnabled(row.sellEnabled != 0);") == std::string::npos) Fail("animalsale window wiring: the VENDRE button's state does not come from the rule");
    if (b.find("animalsale::WinNext(g_aswState, buyOpen, isNear, pOpen, pClose)") == std::string::npos || b.find("animalsale::KeepNear(g_asSnap.nearestPerson, g_asSnap.personHave)") == std::string::npos
        || b.find("animalsale::WinRows(g_asSnap.animals, g_asSnap.offers)") == std::string::npos)
        Fail("animalsale window wiring: the states or the rows do not come from the rule");
    if (b.find("vt0 == (void*)(Base() + (uintptr_t)kBuyAnimalRva)") == std::string::npos || b.find("handler == g_asSnap.handler") == std::string::npos)
        Fail("animalsale window wiring: the windows do not follow the open animal buying window every frame");
    if (b.find("animalsale::ForFont(s, accents)") == std::string::npos || b.find("f->getGlyphInfo(animalsale::kAccentProbe[i])") == std::string::npos)
        Fail("animalsale window wiring: the words do not follow the font's accents");
    /* the chat line: only the two fallbacks (the windows off after a fault; the window not made) in the whole animal sale code */
    const size_t all0 = h.find("// ---- ANIMAL SALE, THE SHORT TRIAL AND THE [ANIMALSALE] MEASURE");
    const std::string whole = all0 == std::string::npos ? std::string() : h.substr(all0, blkEnd - all0);
    at = 0; int chats = 0;
    while ((at = whole.find("ChatNoticeLine(", at)) != std::string::npos) { ++chats; ++at; }
    const size_t deadAt = whole.find("if (measure && g_aswDead && !line.empty())");
    const size_t fbAt = whole.find("void AswFallback(const char* why)");
    if (chats != 2 || deadAt == std::string::npos || fbAt == std::string::npos
        || whole.find("ChatNoticeLine(-1, std::string(), line)", deadAt) > deadAt + 200 || whole.find("ChatNoticeLine(-1, std::string(), g_asSnap.line)", fbAt) > fbAt + 200)
        Fail("animalsale window wiring: the offer goes to the chat outside its two fallbacks (" + I(chats) + " calls)");
    /* reads only: nothing moves from the windows */
    const char* const writes[] = { "TakeMoneyPod(", "SetFactionPod(", "RecruitPod(", "KeeperPotWritePod(", "BuyOrigPod(", "BuyCloseWindowPod(", "StoreMoneyAdjust(",
                                   "StoreMoneyWriteNow(", "TakeLocalOwner(", "SendDone(", "Send(", "Hold(", "ItDestroyPod(", "->destroy(", "setFaction(" };
    for (size_t i = 0; i < sizeof(writes) / sizeof(writes[0]); ++i)
        if (b.find(writes[i]) != std::string::npos) Fail(std::string("animalsale window wiring: the windows' block calls ") + writes[i] + " (it must move nothing)");
}

}   /* namespace suite */

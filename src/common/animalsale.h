/* animalsale.h - selling an animal to an animal trader: the PURE rule of the short trial (2026-12-08, conseil/seances/
 * 2026-12-08-vente-animaux/ETUDE.md, section 3 and section 7).
 *
 * Nothing here moves anything: hire.cpp reads the open animal buying window (its rows, the trader's squad template, this game's
 * own animals near the trader) and asks this header what the trader WOULD offer. No money, no character, no item changes hands in
 * the trial. Since the user's ask of 2026-12-08 ("des fenetres faites pour plutot qu'un vieux texte dans le chat") the offer shows in
 * a WINDOW OF THE MOD (hire.cpp, the window block): while the game's animal buying window is open a small window "VENTE D'ANIMAUX"
 * offers a VENDRE UN ANIMAL button, which opens the window "VENDRE UN ANIMAL": one row per animal (name, species, age, two stats,
 * the offer or the reason), a greyed VENDRE button on each row, the line "La vente arrive bientot : rien n'est vendu pour
 * l'instant." and FERMER. Its rows, words, button states and the windows' states are below (THE WINDOW). The grey line
 * (OfferLine) stays for the [ANIMALSALE] log and as the chat fallback when the window cannot be made.
 *
 * The owner's decisions (DECISIONS.md, 2026-12-08 evening): "la moitie du prix, a l'age + stats"; the trader always pays; a species
 * this trader does not sell is refused; when the animal joins the stock, the cap per species is the trader's normal maximum.
 *
 * THE FORMULA (study, section 3, way 2 - the engine's own price function is not known yet):
 *   P_equiv = P_esp x F_age(age) x F_stats(mean)       the price this window would show for this animal
 *   offer   = round to 10 c of (0.5 x P_equiv), at least kFloor, at most 0.5 x P_esp x kStatsMax (rounded down to 10 c)
 *   F_age(a)   = 0.35 + 0.65 x a                        (a = CharacterAnimal +0x700, 0..1)
 *   F_stats(m) = m / ref, bounded kStatsMin..kStatsMax  (m = mean of strength, dexterity, toughness, athletics, attack, defence)
 * P_esp and ref come from the window itself: each row of the same species gives P_esp = price / (F_age x F_stats), and ref is the
 * mean of those rows' stats means; P_esp is the mean over the rows. So the offer follows this trader's own prices, and the
 * [ANIMALSALE] measure (hire.cpp) says whether the engine's price really follows age and stats (the coefficients will be recalibrated).
 *
 * A SPECIES IS SOLD by this trader when the window lists one now, or his squad template's "animals" / "animals2" lists name its race.
 * A species he sells but has none of in the window has no price to start from: kOfferNoPrice. Stock full: the window's rows of
 * that species, plus the animals already offered above in the same list, reach the template's maximum (unknown maximum: no cap).
 *
 * Player text: plain French, UTF-8 (MyGUI reads std::string as UTF-8), written with escapes so this file stays ASCII; no long dash,
 * no middle dot, no developer word.
 *
 * C++03 (VS2010 v100): no auto, no nullptr, no range-for, no lambda. Pure: no Windows, no game header.
 */
#pragma once

#include <cmath>
#include <string>
#include <vector>

namespace animalsale {

const float kNearUnits  = 300.0f;   /* this game's own animals listed: within this many units of the trader (the slave selling case's 300) */
const float kBabyBelow  = 0.25f;    /* age class: baby below, young below kYoungBelow, adult above (to be set on what the game shows) */
const float kYoungBelow = 0.75f;
const float kAgeBase    = 0.35f;    /* F_age(a) = kAgeBase + kAgeSlope x a */
const float kAgeSlope   = 0.65f;
const float kStatsMin   = 0.75f;    /* F_stats bounds */
const float kStatsMax   = 1.25f;
const double kHalf      = 0.5;      /* the owner's "la moitie du prix" */
const int   kFloor      = 10;       /* the lowest offer, in cats */
const int   kSanityMax  = 1000000;  /* an offer above this is a misread, never shown as a price */
const int   kLineItemsMax = 6;      /* animals named in the one line; the rest are counted */

const int kAgeBaby = 0, kAgeYoung = 1, kAgeAdult = 2;

const int kOfferPrice     = 0;   /* he would pay `price` */
const int kOfferNotSold   = 1;   /* he does not sell this species: refused */
const int kOfferStockFull = 2;   /* his stock of this species is at his normal maximum */
const int kOfferNoPrice   = 3;   /* he sells it but has none in the window to set a price from */
const int kOfferBagFull   = 4;   /* he would buy it, but its bag holds something (the study's rule: the bag must be empty) */

inline float Clamp01(float a) { return a < 0.0f ? 0.0f : (a > 1.0f ? 1.0f : a); }
inline int AgeClass(float age) { return age < kBabyBelow ? kAgeBaby : (age < kYoungBelow ? kAgeYoung : kAgeAdult); }
/* the player's word (UTF-8) */
inline std::string AgeWord(int cls)
{
    if (cls == kAgeBaby) return std::string("b") + "\xC3\xA9" + "b" + "\xC3\xA9";   /* "bebe" with its two e-acute */
    if (cls == kAgeYoung) return "jeune";
    return "adulte";
}
/* the log's word (ASCII) */
inline const char* AgeLogWord(int cls) { return cls == kAgeBaby ? "baby" : (cls == kAgeYoung ? "young" : "adult"); }
inline const char* VerdictLogWord(int v)
{
    return v == kOfferPrice ? "price" : (v == kOfferNotSold ? "notSold" : (v == kOfferStockFull ? "stockFull" : (v == kOfferNoPrice ? "noPrice" : (v == kOfferBagFull ? "bagFull" : "?"))));
}

inline float AgeFactor(float age) { return kAgeBase + kAgeSlope * Clamp01(age); }
/* F_stats: 1 when either mean is missing or not positive */
inline float StatsFactor(float mean, float ref, int have)
{
    if (!have || !(mean > 0.0f) || !(ref > 0.0f)) return 1.0f;
    const float f = mean / ref;
    return f < kStatsMin ? kStatsMin : (f > kStatsMax ? kStatsMax : f);
}
/* the mean of the six stats the study keeps (strength [0], dexterity [2], toughness [4], athletics [5], attack [39], defence [40]) */
inline float StatsMean6(const float* six)
{
    if (six == 0) return 0.0f;
    float s = 0.0f;
    for (int i = 0; i < 6; ++i) s += six[i];
    return s / 6.0f;
}
inline int Round10(double x) { return (int)(std::floor(x / 10.0 + 0.5) * 10.0); }
inline int Down10(double x) { return (int)(std::floor(x / 10.0) * 10.0); }

/* the offer for one animal from its species' base: half of P_equiv, rounded to 10 c, floor kFloor, ceiling 0.5 x P_esp x kStatsMax */
inline int OfferFromBase(double pEsp, float ref, int refHave, float age, float mean, int have)
{
    if (!(pEsp > 0.0)) return 0;
    const double equiv = pEsp * (double)AgeFactor(age) * (double)StatsFactor(mean, ref, have && refHave);
    int offer = Round10(kHalf * equiv);
    int ceiling = Down10(kHalf * pEsp * (double)kStatsMax);
    if (ceiling < kFloor) ceiling = kFloor;
    if (offer > ceiling) offer = ceiling;
    if (offer < kFloor) offer = kFloor;
    if (offer > kSanityMax) offer = 0;
    return offer;
}

/* one row of the window, as hire.cpp read it */
struct Row
{
    std::string species;   /* the race record's string ID ("" = unread: never matched) */
    float age;             /* 0..1 */
    float statsMean;
    int statsHave;
    int price;             /* the engine's price at +0x20 */
    Row() : age(0.0f), statsMean(0.0f), statsHave(0), price(0) {}
};
/* the species' base, from this window's rows */
struct Base
{
    int rows;      /* rows of the species with a price above 0 */
    double pEsp;   /* mean adult price estimated from them (0 = none) */
    float ref;     /* mean of their stats means (0 = none) */
    int refHave;
    Base() : rows(0), pEsp(0.0), ref(0.0f), refHave(0) {}
};
inline Base BaseOf(const std::vector<Row>& rows, const std::string& species)
{
    Base b;
    if (species.empty()) return b;
    float sum = 0.0f; int nStats = 0;
    for (size_t i = 0; i < rows.size(); ++i)
    {
        const Row& r = rows[i];
        if (r.species != species || r.price <= 0) continue;
        if (r.statsHave && r.statsMean > 0.0f) { sum += r.statsMean; ++nStats; }
    }
    if (nStats > 0) { b.ref = sum / (float)nStats; b.refHave = 1; }
    double total = 0.0;
    for (size_t i = 0; i < rows.size(); ++i)
    {
        const Row& r = rows[i];
        if (r.species != species || r.price <= 0) continue;
        const double div = (double)AgeFactor(r.age) * (double)StatsFactor(r.statsMean, b.ref, r.statsHave && b.refHave);
        if (!(div > 0.0)) continue;
        total += (double)r.price / div;
        ++b.rows;
    }
    if (b.rows > 0) b.pEsp = total / (double)b.rows;
    return b;
}
/* rows of the species in the window (any price) */
inline int RowsOf(const std::vector<Row>& rows, const std::string& species)
{
    int n = 0;
    if (species.empty()) return 0;
    for (size_t i = 0; i < rows.size(); ++i) if (rows[i].species == species) ++n;
    return n;
}

/* one entry of the trader's squad template lists "animals" / "animals2": the race it makes and its maximum */
struct Cap
{
    std::string species;
    int max;
    Cap() : max(0) {}
    Cap(const std::string& s, int m) : species(s), max(m) {}
};
/* the template's maximum for the species (entries added up), -1 when no entry names it */
inline int CapOf(const std::vector<Cap>& caps, const std::string& species)
{
    int total = 0, found = 0;
    if (species.empty()) return -1;
    for (size_t i = 0; i < caps.size(); ++i)
    {
        if (caps[i].species != species) continue;
        found = 1;
        if (caps[i].max > 0) total += caps[i].max;
    }
    return found ? total : -1;
}
/* the maximum of an entry from its three values (min, max, age - the order is read in game: the larger of the first two) */
inline int CapFromValues(int v0, int v1) { const int m = v0 > v1 ? v0 : v1; return m < 0 ? 0 : m; }

/* one of this game's own animals near the trader */
struct Animal
{
    std::string species;   /* race string ID */
    std::string shown;     /* the species as the player reads it (SpeciesShown) */
    float age;
    float statsMean;
    int statsHave;
    std::string name;      /* the animal's name as the game shows it ("" unread: the species is shown) */
    float strength;        /* stats [0] and [4] (toughness), shown in the window when statsHave */
    float toughness;
    int bagItems;          /* items in its inventory (every section), -1 unread: an unread bag does not refuse in the trial */
    Animal() : age(0.0f), statsMean(0.0f), statsHave(0), strength(0.0f), toughness(0.0f), bagItems(-1) {}
};
struct Offer
{
    int verdict;
    int price;      /* kOfferPrice only */
    int stockNow;   /* rows of the species plus the ones offered above */
    int stockMax;   /* -1 unknown */
    Offer() : verdict(kOfferNotSold), price(0), stockNow(0), stockMax(-1) {}
};
/* the offers, in the animals' order: an animal priced above counts in the stock of the next one of its species */
inline std::vector<Offer> Offers(const std::vector<Row>& rows, const std::vector<Cap>& caps, const std::vector<Animal>& animals)
{
    std::vector<Offer> out;
    std::vector<std::string> taken;
    for (size_t i = 0; i < animals.size(); ++i)
    {
        const Animal& a = animals[i];
        Offer o;
        const int inRows = RowsOf(rows, a.species);
        const int cap = CapOf(caps, a.species);
        int already = 0;
        for (size_t k = 0; k < taken.size(); ++k) if (taken[k] == a.species) ++already;
        o.stockNow = inRows + already;
        o.stockMax = cap;
        if (a.species.empty() || (inRows == 0 && cap <= 0)) o.verdict = kOfferNotSold;
        else if (cap > 0 && o.stockNow >= cap) o.verdict = kOfferStockFull;
        else if (a.bagItems > 0) o.verdict = kOfferBagFull;   /* not counted in the stock: it is not sold */
        else
        {
            const Base b = BaseOf(rows, a.species);
            const int p = b.rows > 0 ? OfferFromBase(b.pEsp, b.ref, b.refHave, a.age, a.statsMean, a.statsHave) : 0;
            if (p <= 0) o.verdict = kOfferNoPrice;
            else { o.verdict = kOfferPrice; o.price = p; taken.push_back(a.species); }
        }
        out.push_back(o);
    }
    return out;
}

inline std::string Lower(const std::string& s)
{
    std::string o(s);
    for (size_t i = 0; i < o.size(); ++i) if (o[i] >= 'A' && o[i] <= 'Z') o[i] = (char)(o[i] - 'A' + 'a');
    return o;
}
/* the species as the player reads it: the game's English race names of the animal traders' stock in French; any other name (a
   French game already names its races in French) as the game names it, without '#' (a MyGUI colour code) and at most 24 bytes */
inline std::string SpeciesShown(const std::string& raceName)
{
    const std::string l = Lower(raceName);
    if (l.find("bonedog") != std::string::npos || l.find("bone dog") != std::string::npos) return "Bonedog";
    if (l.find("garru") != std::string::npos || l.find("garu") != std::string::npos) return "Garu";
    if (l.find("bull") != std::string::npos) return "Boeuf";
    if (l.find("goat") != std::string::npos) return std::string("Ch") + "\xC3\xA8" + "vre";
    if (l.find("crab") != std::string::npos) return "Crabe";
    std::string o;
    for (size_t i = 0; i < raceName.size() && o.size() < 24; ++i) if (raceName[i] != '#' && (unsigned char)raceName[i] >= 0x20) o += raceName[i];
    if (o.empty() || o == "?") o = "Animal";
    return o;
}
inline std::string IntText(int v)
{
    char b[16];
    int n = 0;
    unsigned int u = v < 0 ? (unsigned int)(-(v + 1)) + 1u : (unsigned int)v;
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u != 0 && n < 15);
    std::string s(v < 0 ? "-" : "");
    while (n > 0) s += b[--n];
    return s;
}
inline std::string ReasonWords(int verdict)
{
    if (verdict == kOfferStockFull) return "stock plein";
    if (verdict == kOfferNoPrice) return "il n'en a aucun en vente, pas de prix";
    if (verdict == kOfferBagFull) return "sac non vide";
    return std::string("il n'ach") + "\xC3\xA8" + "te pas cette esp" + "\xC3\xA8" + "ce";
}
/* the one grey line: "Ce marchand vous offrirait : Garu (jeune) 240 c, Boeuf (adulte) 900 c. Chevre (adulte) : il n'achete pas cette
   espece. Rien n'est vendu pour l'instant." - at most kLineItemsMax animals named, the rest counted. "" when there is no animal. */
inline std::string OfferLine(const std::vector<Animal>& animals, const std::vector<Offer>& offers)
{
    const size_t n = animals.size() < offers.size() ? animals.size() : offers.size();
    if (n == 0) return std::string();
    std::string priced, refused;
    size_t named = 0;
    for (size_t i = 0; i < n && named < (size_t)kLineItemsMax; ++i)
    {
        const std::string who = animals[i].shown + " (" + AgeWord(AgeClass(animals[i].age)) + ")";
        if (offers[i].verdict == kOfferPrice) priced += (priced.empty() ? "" : ", ") + who + " " + IntText(offers[i].price) + " c";
        else refused += " " + who + " : " + ReasonWords(offers[i].verdict) + ".";
        ++named;
    }
    std::string line = priced.empty() ? std::string("Ce marchand ne vous offrirait rien.") : "Ce marchand vous offrirait : " + priced + ".";
    line += refused;
    if (n > named) line += " Et " + IntText((int)(n - named)) + (n - named == 1 ? " autre animal." : " autres animaux.");
    line += " Rien n'est vendu pour l'instant.";
    return line;
}

/* ---- THE WINDOW (2026-12-08): "VENTE D'ANIMAUX" (the small one, with VENDRE UN ANIMAL) and "VENDRE UN ANIMAL" (the list) ----
   hire.cpp builds both with the game's own skins, as the CAGE and FALLEN windows are built; everything the player reads, every
   button's state and the windows' next state are decided here. */
const int kSaleLive = 0;            /* 0 IN THE TRIAL: every VENDRE button is greyed and nothing is sold */
const int kWinRowsMax = 8;          /* rows of the list; the others are counted under it */
const float kKeepUnits = 500.0f;    /* the windows close when none of this player's people is this near the trader */
const int kNameBytesMax = 22;       /* a longer name is cut (at a character's edge) and ends with "..." */
const int kWinNone = 0, kWinBar = 1, kWinList = 2;

/* the code points the windows' words use beyond ASCII: hire.cpp asks the window's font for each one; a font without all of them
   (the game's own font outside its French locale: codes 32-126 only) gets the words without accents (Ascii) */
const int kAccentProbeN = 6;
const unsigned int kAccentProbe[kAccentProbeN] = { 0xE9u, 0xE8u, 0xE0u, 0xC2u, 0xF4u, 0x153u };   /* e-acute, e-grave, a-grave, A-circumflex, o-circumflex, oe */

inline std::string BarTitle() { return "VENTE D'ANIMAUX"; }
inline std::string ListTitle() { return "VENDRE UN ANIMAL"; }
inline std::string OpenCaption() { return "VENDRE UN ANIMAL"; }
inline std::string SellCaption() { return "VENDRE"; }
inline std::string CloseCaption() { return "FERMER"; }
inline std::string HeadLine() { return "Ce que ce marchand vous offrirait pour vos animaux proches :"; }
inline std::string NoteLine() { return std::string("La vente arrive bient") + "\xC3\xB4" + "t : rien n'est vendu pour l'instant."; }
inline std::string EmptyLine() { return std::string("Aucun de vos animaux n'est assez pr") + "\xC3\xA8" + "s du marchand. Amenez-le plus pr" + "\xC3\xA8" + "s pour voir son offre."; }
/* the column heads: name, species, age, strength, toughness, offer (the VENDRE column has none) */
const int kCols = 6;
inline std::string ColHead(int i)
{
    if (i == 0) return "Nom";
    if (i == 1) return std::string("Esp") + "\xC3\xA8" + "ce";
    if (i == 2) return std::string("\xC3\x82") + "ge";
    if (i == 3) return "Force";
    if (i == 4) return "Endurance";
    if (i == 5) return "Offre";
    return std::string();
}
/* the small window's line: how many of this player's animals are near */
inline std::string BarLine(int nearCount)
{
    const std::string pres = std::string("pr") + "\xC3\xA8" + "s de ce marchand.";
    if (nearCount <= 0) return "Aucun de vos animaux n'est " + pres;
    if (nearCount == 1) return "Un de vos animaux est " + pres;
    return IntText(nearCount) + " de vos animaux sont " + pres;
}
/* under the list when more animals are near than it shows */
inline std::string MoreLine(int more)
{
    if (more <= 0) return std::string();
    return more == 1 ? std::string("Et 1 autre animal.") : "Et " + IntText(more) + " autres animaux.";
}
/* the offer cell when there is no price: short, it fits the column */
inline std::string WinReason(int verdict)
{
    if (verdict == kOfferStockFull) return "stock plein";
    if (verdict == kOfferBagFull) return "sac non vide";
    if (verdict == kOfferNoPrice) return "pas de prix (aucun en vente)";
    return std::string("n'ach") + "\xC3\xA8" + "te pas cette esp" + "\xC3\xA8" + "ce";
}
inline std::string PriceText(int price) { return IntText(price) + " c"; }
/* a stat as a whole number, "?" when unread or out of any sane range */
inline std::string StatText(float v, int have)
{
    if (!have || !(v >= 0.0f) || v > 10000.0f) return "?";
    return IntText((int)std::floor(v + 0.5f));
}
/* at most maxBytes bytes, cut at a UTF-8 character's edge, "..." at the end of a cut text; no control byte */
inline std::string ClipUtf8(const std::string& s, size_t maxBytes)
{
    std::string clean;
    for (size_t i = 0; i < s.size(); ++i) if ((unsigned char)s[i] >= 0x20 && s[i] != 0x7F) clean += s[i];
    if (clean.size() <= maxBytes) return clean;
    size_t cut = maxBytes > 3 ? maxBytes - 3 : 0;
    while (cut > 0 && ((unsigned char)clean[cut] & 0xC0) == 0x80) --cut;   /* never inside a character */
    return clean.substr(0, cut) + "...";
}
/* the VENDRE button: lit only when the sale is live and the trader would pay. In the trial: never. */
inline int SellEnabled(int verdict) { const int priced = verdict == kOfferPrice ? 1 : 0; return (priced != 0 && kSaleLive != 0) ? 1 : 0; }

/* one row of the list, as the player reads it */
struct WinRow
{
    std::string name, species, age, strength, toughness, offer;
    int priced;        /* the offer cell is a price (else a reason) */
    int sellEnabled;   /* the row's VENDRE button is lit */
    WinRow() : priced(0), sellEnabled(0) {}
};
inline WinRow WinRowOf(const Animal& a, const Offer& o)
{
    WinRow r;
    r.species = a.shown.empty() ? std::string("Animal") : a.shown;
    r.name = ClipUtf8(a.name, (size_t)kNameBytesMax);
    if (r.name.empty() || r.name == "?") r.name = r.species;
    r.age = AgeWord(AgeClass(a.age));
    r.strength = StatText(a.strength, a.statsHave);
    r.toughness = StatText(a.toughness, a.statsHave);
    r.priced = (o.verdict == kOfferPrice && o.price > 0) ? 1 : 0;
    r.offer = r.priced ? PriceText(o.price) : WinReason(o.verdict == kOfferPrice ? kOfferNoPrice : o.verdict);
    r.sellEnabled = r.priced ? SellEnabled(o.verdict) : 0;
    return r;
}
/* the list's rows, in the animals' order, at most kWinRowsMax */
inline std::vector<WinRow> WinRows(const std::vector<Animal>& animals, const std::vector<Offer>& offers)
{
    std::vector<WinRow> out;
    const size_t n = animals.size() < offers.size() ? animals.size() : offers.size();
    for (size_t i = 0; i < n && out.size() < (size_t)kWinRowsMax; ++i) out.push_back(WinRowOf(animals[i], offers[i]));
    return out;
}
inline int WinMore(const std::vector<Animal>& animals, const std::vector<Offer>& offers)
{
    const size_t n = animals.size() < offers.size() ? animals.size() : offers.size();
    return n > (size_t)kWinRowsMax ? (int)(n - (size_t)kWinRowsMax) : 0;
}
/* what the list shows, as one text: the window is rebuilt only when it changes */
inline std::string WinKey(const std::vector<WinRow>& rows, int more)
{
    std::string k = IntText(more);
    for (size_t i = 0; i < rows.size(); ++i)
        k += "|" + rows[i].name + "/" + rows[i].species + "/" + rows[i].age + "/" + rows[i].strength + "/" + rows[i].toughness + "/" + rows[i].offer + "/" + IntText(rows[i].sellEnabled);
    return k;
}

/* the windows' next state. buyOpen: the game's animal buying window is open (and read); isNear: one of this player's people is near
   the trader (KeepNear); pressOpen / pressClose: VENDRE UN ANIMAL / FERMER pressed since the last frame. The small window comes with
   the buying window; VENDRE UN ANIMAL opens the list; FERMER goes back to the small window; both go when the buying window closes or
   the player walks away. */
inline int WinNext(int state, int buyOpen, int isNear, int pressOpen, int pressClose)
{
    if (!buyOpen || !isNear) return kWinNone;
    if (state == kWinNone) return kWinBar;
    if (state == kWinBar && pressOpen) return kWinList;
    if (state == kWinList && pressClose) return kWinBar;
    return state == kWinList ? kWinList : kWinBar;
}
/* near: the nearest of this player's people within kKeepUnits of the trader; nothing read (have 0) keeps the windows */
inline int KeepNear(float nearest, int have) { return (!have || nearest <= kKeepUnits) ? 1 : 0; }

/* UTF-8 to code points (a broken byte reads as 0xFFFD) */
inline std::vector<unsigned int> CodePoints(const std::string& s)
{
    std::vector<unsigned int> out;
    for (size_t i = 0; i < s.size(); )
    {
        const unsigned char c = (unsigned char)s[i];
        int extra = c < 0x80 ? 0 : ((c & 0xE0) == 0xC0 ? 1 : ((c & 0xF0) == 0xE0 ? 2 : ((c & 0xF8) == 0xF0 ? 3 : -1)));
        unsigned int cp = extra == 0 ? c : (extra == 1 ? (c & 0x1Fu) : (extra == 2 ? (c & 0x0Fu) : (c & 0x07u)));
        if (extra < 0 || i + (size_t)extra >= s.size()) { out.push_back(0xFFFDu); ++i; continue; }
        int ok = 1;
        for (int k = 1; k <= extra; ++k)
        {
            const unsigned char d = (unsigned char)s[i + (size_t)k];
            if ((d & 0xC0) != 0x80) { ok = 0; break; }
            cp = (cp << 6) | (d & 0x3Fu);
        }
        if (!ok) { out.push_back(0xFFFDu); ++i; continue; }
        out.push_back(cp);
        i += (size_t)extra + 1;
    }
    return out;
}
/* the words without accents, for a font that lacks them: e-acute -> e, a-grave -> a, oe -> oe...; any other non-ASCII -> '?' */
inline std::string Ascii(const std::string& s)
{
    const std::vector<unsigned int> cps = CodePoints(s);
    std::string o;
    for (size_t i = 0; i < cps.size(); ++i)
    {
        const unsigned int c = cps[i];
        if (c < 0x80u) { o += (char)c; continue; }
        if (c >= 0xC0u && c <= 0xC5u) o += 'A';
        else if (c == 0xC7u) o += 'C';
        else if (c >= 0xC8u && c <= 0xCBu) o += 'E';
        else if (c >= 0xCCu && c <= 0xCFu) o += 'I';
        else if (c >= 0xD2u && c <= 0xD6u) o += 'O';
        else if (c >= 0xD9u && c <= 0xDCu) o += 'U';
        else if (c >= 0xE0u && c <= 0xE5u) o += 'a';
        else if (c == 0xE7u) o += 'c';
        else if (c >= 0xE8u && c <= 0xEBu) o += 'e';
        else if (c >= 0xECu && c <= 0xEFu) o += 'i';
        else if (c >= 0xF2u && c <= 0xF6u) o += 'o';
        else if (c >= 0xF9u && c <= 0xFCu) o += 'u';
        else if (c == 0xFFu) o += 'y';
        else if (c == 0x152u) o += "OE";
        else if (c == 0x153u) o += "oe";
        else if (c == 0xA0u) o += ' ';
        else o += '?';
    }
    return o;
}
/* the text for the window's font: as written when the font has the accents, else without them */
inline std::string ForFont(const std::string& s, int accents) { return accents ? s : Ascii(s); }
/* the font test's answer: accents only when the font was found and has every probed code point */
inline int AccentsFromProbe(int fontFound, int probed, int have) { return (fontFound && probed == kAccentProbeN && have == probed) ? 1 : 0; }

}   /* namespace animalsale */

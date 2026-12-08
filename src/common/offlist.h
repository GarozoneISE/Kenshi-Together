/* offlist.h - THE FEATURES SWITCHED OFF AT START-UP, IN ONE PLAIN LINE (lot A of the 2026-12-08 audit, guard G19).
 *
 * An optional address row (a table under src/coop-plugin/addresses, "optional:<feature>") that is not found or does not match switches its feature off
 * and the mod runs (T-1453). Each such row already writes its own [ADDR] optional row line, and the table's long matched line
 * ends with "(features off: <row> (<feature>), ...)". After a Kenshi update the reader wants the FEATURES, not the rows: which
 * part of the mod is off. FeaturesOffLine(missedNames) groups the rows by feature, in the order first seen:
 *   "[ADDR] features OFF in this game, each because an address it needs is missing or does not match this Kenshi (the rest of
 *    the mod runs): navlist (2 rows: A, B); ping-key (1 row: C)"
 * written as an Error line at start-up (addresses.cpp), so it is also in the incident log. "" when nothing is off.
 * missedNames: addresses.cpp g_optMissedNames, "<row> (<feature>)" joined by ", ". A row with no "(feature)" is grouped under
 * "unnamed feature" (the table format asks for one; G19's test checks every optional row of every table names it).
 *
 * PURE: shared with the offline suite. C++03 (VS2010 v100).
 */
#ifndef SW_OFFLIST_H
#define SW_OFFLIST_H

#include <string>
#include <vector>

namespace swofflist {

inline std::string Trim(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
    return s.substr(a, b - a);
}

inline std::string FeaturesOffLine(const std::string& missedNames)
{
    std::vector<std::string> features;
    std::vector<std::vector<std::string> > rows;
    size_t at = 0;
    while (at < missedNames.size())
    {
        /* one entry ends at ", " outside parentheses */
        size_t end = at;
        int depth = 0;
        while (end < missedNames.size())
        {
            const char c = missedNames[end];
            if (c == '(') ++depth;
            else if (c == ')' && depth > 0) --depth;
            else if (c == ',' && depth == 0) break;
            ++end;
        }
        const std::string entry = Trim(missedNames.substr(at, end - at));
        at = end < missedNames.size() ? end + 1 : end;
        if (entry.empty()) continue;
        std::string row = entry, feature = "unnamed feature";
        const size_t open = entry.find(" (");
        if (open != std::string::npos && entry[entry.size() - 1] == ')')
        {
            row = Trim(entry.substr(0, open));
            const std::string f = Trim(entry.substr(open + 2, entry.size() - open - 3));
            if (!f.empty()) feature = f;
        }
        size_t k = 0;
        while (k < features.size() && features[k] != feature) ++k;
        if (k == features.size()) { features.push_back(feature); rows.push_back(std::vector<std::string>()); }
        rows[k].push_back(row);
    }
    if (features.empty()) return std::string();
    std::string s = "[ADDR] features OFF in this game, each because an address it needs is missing or does not match this Kenshi (the rest of the mod runs):";
    for (size_t k = 0; k < features.size(); ++k)
    {
        s += k == 0 ? " " : "; ";
        s += features[k];
        char n[16];
        int d = 0;
        unsigned int v = (unsigned int)rows[k].size();
        do { n[d++] = (char)('0' + (int)(v % 10u)); v /= 10u; } while (v != 0 && d < 15);
        s += " (";
        while (d > 0) s += n[--d];
        s += rows[k].size() == 1 ? " row: " : " rows: ";
        for (size_t r = 0; r < rows[k].size(); ++r) { if (r) s += ", "; s += rows[k][r]; }
        s += ")";
    }
    return s;
}

}   /* namespace swofflist */
#endif

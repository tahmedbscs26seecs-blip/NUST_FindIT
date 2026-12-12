// ---------------------------------------------------------------
// test_search.cpp  -  tests for the search module (Syeda Alayina Asim)
// Build & run from the project root:
//     g++ -std=c++11 -Wall test_search.cpp search.cpp storage.cpp validation.cpp -o test_search
//     ./test_search
// Uses only items made in memory - no files are read or changed.
// ---------------------------------------------------------------
#include "search.h"
#include <iostream>
using namespace std;

int passed = 0, failed = 0;

void check(bool condition, const string& name)
{
    if (condition) { passed++; }
    else           { failed++; cout << "  FAIL: " << name << "\n"; }
}

Item makeItem(int id, const string& type, const string& category, const string& desc,
              const string& colour, const string& location, const string& date)
{
    Item it;
    it.id = id; it.type = type; it.category = category; it.description = desc;
    it.colour = colour; it.location = location; it.date = date;
    it.contact = "0300-0000000"; it.status = STATUS_OPEN;
    it.secretQuestion = ""; it.secretAnswer = "";
    return it;
}

int main()
{
    Item items[MAX_ITEMS];
    int count = 0;
    items[count++] = makeItem(1001, TYPE_LOST,  "Electronics", "Black Casio calculator", "Black", "SEECS", "2026-12-10");
    items[count++] = makeItem(1002, TYPE_FOUND, "Electronics", "Casio calculator with cracked cover", "black", "SEECS", "2026-12-11");
    items[count++] = makeItem(1003, TYPE_FOUND, "Electronics", "Silver USB drive", "Silver", "NBS", "2026-12-11");
    items[count++] = makeItem(1004, TYPE_FOUND, "Keys", "Black Casio keychain", "Black", "SEECS", "2026-12-10");
    items[count++] = makeItem(1005, TYPE_FOUND, "Electronics", "Black Casio calculator", "Black", "SEECS", "2026-12-10");
    items[count++] = makeItem(1006, TYPE_FOUND, "Electronics", "Black Casio calculator", "Black", "SEECS", "2026-12-10");
    items[count - 1].status = STATUS_RETURNED;

    cout << "[1] Keyword, type, location and date filters\n";
    int results[MAX_ITEMS];
    SearchFilter f;
    check(filterItems(items, count, f, results) == 6, "empty filter returns everything");
    f.keywords = "CASIO calc";
    check(filterItems(items, count, f, results) == 4, "keywords are case-insensitive and partial");
    f.keywords = "casio usb";
    check(filterItems(items, count, f, results) == 0, "ALL keywords must match");
    f = SearchFilter(); f.type = TYPE_FOUND; f.location = "NBS";
    check(filterItems(items, count, f, results) == 1 && results[0] == 2, "type + location");
    f = SearchFilter(); f.dateFrom = "2026-12-11"; f.dateTo = "2026-12-11";
    check(filterItems(items, count, f, results) == 2, "single-day date range");
    f = SearchFilter(); f.keywords = "silver"; f.dateFrom = "2026-12-12";
    check(filterItems(items, count, f, results) == 0, "date range can exclude a keyword hit");

    cout << "[2] scoreMatch\n";
    check(scoreMatch(items[0], items[4]) == 100, "identical report scores 100");
    check(scoreMatch(items[0], items[1]) == 30 + 20 + 15 + 18 + 10, "partial match adds up (93)");
    check(scoreMatch(items[0], items[3]) == 0, "different category scores 0");
    Item farAway = makeItem(2000, TYPE_FOUND, "Electronics", "xyz", "Red", "NBS", "2027-06-01");
    check(scoreMatch(items[0], farAway) == 30, "category only = 30");
    Item badDate = farAway; badDate.date = "not-a-date";
    check(scoreMatch(items[0], badDate) == 30, "invalid date gives no date points, no crash");
    Item leap = makeItem(2001, TYPE_FOUND, "Electronics", "xyz", "Red", "NBS", "2028-03-01");
    Item leapLost = makeItem(2002, TYPE_LOST, "Electronics", "abc", "Blue", "SEECS", "2028-02-28");
    check(scoreMatch(leapLost, leap) == 30 + (20 - 2 * 2), "leap year: 28 Feb to 1 Mar 2028 = 2 days");

    cout << "[3] findMatches ranks best first, skips non-Open and Lost items\n";
    int scores[MAX_ITEMS];
    int n = findMatches(items, count, items[0], results, scores);
    check(n == 3, "3 candidates (Returned, Lost and other-category skipped)");
    check(results[0] == 4 && results[1] == 1 && results[2] == 2, "order: 1005, 1002, 1003");
    check(scores[0] >= scores[1] && scores[1] >= scores[2], "scores never go up");
    Item lostKeys = makeItem(3000, TYPE_LOST, "Keys", "Black Casio keychain", "Black", "SEECS", "2026-12-10");
    check(findMatches(items, count, lostKeys, results, scores) == 1 && results[0] == 3 && scores[0] == 100,
          "lost Keys finds only the Found Keys item");

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

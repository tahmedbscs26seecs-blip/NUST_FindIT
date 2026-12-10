// ---------------------------------------------------------------
// test_storage.cpp  -  tests for the storage module
// Build & run from the project root:
//     g++ -std=c++11 -Wall test_storage.cpp storage.cpp -o test_storage
//     ./test_storage
// It uses its own temporary files (test_*.txt) and deletes them,
// so the real data/ files are only READ, never changed.
// ---------------------------------------------------------------
#include "storage.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>
using namespace std;

int passed = 0, failed = 0;

void check(bool condition, const string& name)
{
    if (condition) { passed++; }
    else           { failed++; cout << "  FAIL: " << name << "\n"; }
}

// Runs nothing itself; used to capture what a print function writes.
struct CaptureCout
{
    stringstream buffer;
    streambuf* old;
    CaptureCout()  { old = cout.rdbuf(buffer.rdbuf()); }
    ~CaptureCout() { cout.rdbuf(old); }
    string text()  { return buffer.str(); }
};

Item makeItem(const string& type, const string& category, const string& desc)
{
    Item it;
    it.id = 0;
    it.type = type;
    it.category = category;
    it.description = desc;
    it.colour = "Black";
    it.location = "SEECS";
    it.date = "2026-12-10";
    it.contact = "0300-0000000";
    it.status = "";
    it.secretQuestion = (type == TYPE_FOUND) ? "What is written on it?" : "";
    it.secretAnswer   = (type == TYPE_FOUND) ? "TopSecret" : "";
    return it;
}

void writeFile(const string& path, const string& content)
{
    ofstream f(path.c_str());
    f << content;
}

const string T_ITEMS  = "test_items.txt";
const string T_CLAIMS = "test_claims.txt";

Item  items[MAX_ITEMS];
Claim claims[MAX_CLAIMS];
Item  items2[MAX_ITEMS];

int main()
{
    int count = 0, count2 = 0, claimCount = 0;
    remove(T_ITEMS.c_str());
    remove(T_CLAIMS.c_str());

    cout << "[1] Missing file = empty start\n";
    check(loadItems(items, count, T_ITEMS), "load missing file returns true");
    check(count == 0, "missing file gives 0 items");
    check(nextItemId(items, count) == FIRST_ITEM_ID, "first ID is 1001");

    cout << "[2] Adding items\n";
    int id1 = addItem(items, count, makeItem(TYPE_LOST,  "Electronics", "Black calculator"), T_ITEMS);
    int id2 = addItem(items, count, makeItem(TYPE_FOUND, "Keys", "Three keys on a ring"), T_ITEMS);
    Item lostWithSecret = makeItem(TYPE_LOST, "Bottle", "Blue bottle");
    lostWithSecret.secretAnswer = "should be removed";
    int id3 = addItem(items, count, lostWithSecret, T_ITEMS);
    check(id1 == 1001 && id2 == 1002 && id3 == 1003, "IDs are 1001, 1002, 1003");
    check(count == 3, "count is 3");
    check(items[0].status == STATUS_OPEN, "new item status is Open");
    check(items[2].secretAnswer == "", "Lost item has no secret answer");

    cout << "[3] Save -> load gives the same records\n";
    check(loadItems(items2, count2, T_ITEMS), "reload works");
    check(count2 == 3, "reloaded 3 items");
    bool same = true;
    for (int i = 0; i < 3; i++)
    {
        const Item& a = items[i];
        const Item& b = items2[i];
        if (a.id != b.id || a.type != b.type || a.category != b.category ||
            a.description != b.description || a.colour != b.colour ||
            a.location != b.location || a.date != b.date || a.contact != b.contact ||
            a.status != b.status || a.secretQuestion != b.secretQuestion ||
            a.secretAnswer != b.secretAnswer)
            same = false;
    }
    check(same, "every field identical after reload");
    check(items2[0].secretQuestion == "" && items2[0].secretAnswer == "",
          "empty trailing fields survive reload");

    cout << "[4] Dangerous characters in input\n";
    Item bad = makeItem(TYPE_FOUND, "Other", "  red | blue\nstriped bag  ");
    int idBad = addItem(items, count, bad, T_ITEMS);
    int bi = findItemIndex(items, count, idBad);
    check(bi != -1 && items[bi].description == "red   blue striped bag",
          "'|' and newline replaced, spaces trimmed");
    check(loadItems(items2, count2, T_ITEMS) && count2 == 4, "file still loads 4 items");

    cout << "[5] Find and update status\n";
    check(findItemIndex(items, count, 1002) == 1, "find 1002 at index 1");
    check(findItemIndex(items, count, 9999) == -1, "missing ID gives -1");
    check(updateItemStatus(items, count, 1002, STATUS_CLAIMED, T_ITEMS), "update to Claimed");
    check(!updateItemStatus(items, count, 1002, "Lost forever", T_ITEMS), "invalid status refused");
    check(!updateItemStatus(items, count, 9999, STATUS_RETURNED, T_ITEMS), "missing ID refused");
    loadItems(items2, count2, T_ITEMS);
    check(items2[1].status == STATUS_CLAIMED, "status change was saved to file");

    cout << "[6] Broken lines are skipped, not crashed on\n";
    writeFile(T_ITEMS,
        "1001|Lost|Keys|keys|Silver|NBS|2026-12-01|0300|Open||\n"
        "this line is garbage\n"
        "abc|Lost|Keys|bad id|Silver|NBS|2026-12-01|0300|Open||\n"
        "1002|Missing|Keys|bad type|Silver|NBS|2026-12-01|0300|Open||\n"
        "1003|Lost|Keys|too few fields\n"
        "1001|Lost|Keys|duplicate id|Silver|NBS|2026-12-01|0300|Open||\n"
        "\n"
        "1005|Found|Keys|windows line ending|Silver|NBS|2026-12-01|0300|Open|Q?|A\r\n");
    {
        CaptureCout cap;   // hide the warnings
        loadItems(items2, count2, T_ITEMS);
    }
    check(count2 == 2, "only the 2 good lines loaded");
    check(count2 == 2 && items2[1].secretAnswer == "A", "Windows '\\r' removed");
    check(nextItemId(items2, count2) == 1006, "next ID after a gap is highest + 1");

    cout << "[7] Capacity limit\n";
    remove(T_ITEMS.c_str());
    count = 0;
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        items[count] = makeItem(TYPE_LOST, "Other", "filler");
        items[count].id = FIRST_ITEM_ID + i;
        items[count].status = STATUS_OPEN;
        count++;
    }
    int overflow;
    {
        CaptureCout cap;
        overflow = addItem(items, count, makeItem(TYPE_LOST, "Other", "one too many"), T_ITEMS);
    }
    check(overflow == -1 && count == MAX_ITEMS, "item 501 refused");
    check(saveItems(items, count, T_ITEMS), "save 500 items");
    check(loadItems(items2, count2, T_ITEMS) && count2 == MAX_ITEMS, "load 500 items");

    cout << "[8] Claims\n";
    check(loadClaims(claims, claimCount, T_CLAIMS) && claimCount == 0, "missing claims file = 0");
    Claim c;
    c.id = 0; c.itemId = 1002; c.claimantName = "Ali | Khan"; c.claimantContact = "0300";
    c.answerGiven = "TopSecret"; c.date = "2026-12-10"; c.status = "";
    int c1 = addClaim(claims, claimCount, c, T_CLAIMS);
    c.itemId = 1003;
    int c2 = addClaim(claims, claimCount, c, T_CLAIMS);
    c.itemId = 1002;
    int c3 = addClaim(claims, claimCount, c, T_CLAIMS);
    check(c1 == 1 && c2 == 2 && c3 == 3, "claim IDs 1, 2, 3");
    check(claims[0].status == CLAIM_PENDING, "new claim is Pending");
    check(claims[0].claimantName == "Ali   Khan", "claim text cleaned");
    int idx[MAX_CLAIMS];
    check(getClaimsForItem(claims, claimCount, 1002, idx) == 2 && idx[0] == 0 && idx[1] == 2,
          "2 claims found for item 1002");
    check(updateClaimStatus(claims, claimCount, 2, CLAIM_REJECTED, T_CLAIMS), "reject claim 2");
    check(!updateClaimStatus(claims, claimCount, 2, "Maybe", T_CLAIMS), "invalid claim status refused");
    Claim claims2[10]; int cc2 = 0;
    check(loadClaims(claims2, cc2, T_CLAIMS) && cc2 == 3, "claims reload");
    check(claims2[1].status == CLAIM_REJECTED && claims2[2].itemId == 1002, "claim fields survive reload");

    cout << "[9] Public view never shows the secret answer\n";
    Item secretItem = makeItem(TYPE_FOUND, "Keys", "keys");
    string publicText, adminText;
    { CaptureCout cap; printItemPublic(secretItem); publicText = cap.text(); }
    { CaptureCout cap; printItemAdmin(secretItem);  adminText  = cap.text(); }
    check(publicText.find("TopSecret") == string::npos, "public view hides answer");
    check(publicText.find("What is written on it?") != string::npos, "public view shows question");
    check(adminText.find("TopSecret") != string::npos, "admin view shows answer");

    cout << "[10] Real sample data loads cleanly\n";
    string warnings;
    { CaptureCout cap; loadItems(items, count); loadClaims(claims, claimCount); warnings = cap.text(); }
    check(warnings == "", "no warnings on sample data");
    check(count == 50, "50 sample items");
    check(claimCount == 10, "10 sample claims");
    bool claimsPointAtFound = true;
    for (int i = 0; i < claimCount; i++)
    {
        int k = findItemIndex(items, count, claims[i].itemId);
        if (k == -1 || items[k].type != TYPE_FOUND) claimsPointAtFound = false;
    }
    check(claimsPointAtFound, "every sample claim is on an existing Found item");

    remove(T_ITEMS.c_str());
    remove(T_CLAIMS.c_str());

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    if (failed == 0)
        printSummaryReport(items, count, claims, claimCount);
    return failed == 0 ? 0 : 1;
}

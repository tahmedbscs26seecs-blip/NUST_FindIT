// ---------------------------------------------------------------
// storage.cpp  -  see storage.h for what each function does
// ---------------------------------------------------------------
#include "storage.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdio>     // std::remove, std::rename
using namespace std;

const int ITEM_FIELDS  = 11;   // number of fields in one item line
const int CLAIM_FIELDS = 7;    // number of fields in one claim line

// ===============================================================
// Small helpers (only used inside this file, except cleanField)
// ===============================================================

string cleanField(const string& text)
{
    string result = text;
    for (int i = 0; i < (int)result.length(); i++)
    {
        if (result[i] == FIELD_SEPARATOR || result[i] == '\n' || result[i] == '\r')
            result[i] = ' ';
    }
    // trim spaces/tabs at both ends
    int start = 0;
    while (start < (int)result.length() && (result[start] == ' ' || result[start] == '\t'))
        start++;
    int end = (int)result.length() - 1;
    while (end >= start && (result[end] == ' ' || result[end] == '\t'))
        end--;
    return result.substr(start, end - start + 1);
}

// Splits one line at every '|'. Keeps empty fields (so "a||b" gives 3 fields
// and "a|b|" gives 3 fields, the last one empty). Returns how many fields
// there were; stops storing after maxFields but keeps counting.
static int splitLine(const string& line, string fields[], int maxFields)
{
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == FIELD_SEPARATOR)
        {
            if (count < maxFields) fields[count] = current;
            count++;
            current = "";
        }
        else
        {
            current += line[i];
        }
    }
    if (count < maxFields) fields[count] = current;
    count++;
    return count;
}

// Converts text to a positive whole number. Returns false if it is not one.
static bool toInt(const string& text, int& value)
{
    if (text.length() == 0 || text.length() > 9) return false;
    value = 0;
    for (int i = 0; i < (int)text.length(); i++)
    {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (text[i] - '0');
    }
    return true;
}

// Removes a '\r' left at the end of a line when the file was edited on Windows.
static void stripCarriageReturn(string& line)
{
    if (line.length() > 0 && line[line.length() - 1] == '\r')
        line.erase(line.length() - 1);
}

static bool isBlank(const string& line)
{
    for (int i = 0; i < (int)line.length(); i++)
        if (line[i] != ' ' && line[i] != '\t') return false;
    return true;
}

static bool validItemType(const string& s)   { return s == TYPE_LOST || s == TYPE_FOUND; }
static bool validItemStatus(const string& s) { return s == STATUS_OPEN || s == STATUS_CLAIMED || s == STATUS_RETURNED; }
static bool validClaimStatus(const string& s){ return s == CLAIM_PENDING || s == CLAIM_APPROVED || s == CLAIM_REJECTED; }

static void cleanItem(Item& item)
{
    item.type           = cleanField(item.type);
    item.category       = cleanField(item.category);
    item.description    = cleanField(item.description);
    item.colour         = cleanField(item.colour);
    item.location       = cleanField(item.location);
    item.date           = cleanField(item.date);
    item.contact        = cleanField(item.contact);
    item.status         = cleanField(item.status);
    item.secretQuestion = cleanField(item.secretQuestion);
    item.secretAnswer   = cleanField(item.secretAnswer);
}

static void cleanClaim(Claim& claim)
{
    claim.claimantName    = cleanField(claim.claimantName);
    claim.claimantContact = cleanField(claim.claimantContact);
    claim.answerGiven     = cleanField(claim.answerGiven);
    claim.date            = cleanField(claim.date);
    claim.status          = cleanField(claim.status);
}

// Safe save: write everything to "<path>.tmp" first, then swap it in.
// If the program crashes half-way, the old file is still intact.
static bool replaceFile(const string& tmpPath, const string& path)
{
    remove(path.c_str());   // rename fails on Windows if the target exists
    if (rename(tmpPath.c_str(), path.c_str()) != 0)
    {
        cout << "Error: could not replace " << path << " (new data is in " << tmpPath << ")\n";
        return false;
    }
    return true;
}

// ===============================================================
// Items: load / save
// ===============================================================

bool loadItems(Item items[], int& count, const string& path)
{
    count = 0;
    ifstream file(path.c_str());
    if (!file)
        return true;   // no file yet = first run, start empty

    string line;
    int lineNumber = 0;
    int skipped = 0;
    while (getline(file, line))
    {
        lineNumber++;
        stripCarriageReturn(line);
        if (isBlank(line)) continue;

        if (count >= MAX_ITEMS)
        {
            cout << "Warning: " << path << " has more than " << MAX_ITEMS
                 << " items. The rest were not loaded.\n";
            break;
        }

        string f[ITEM_FIELDS];
        int n = splitLine(line, f, ITEM_FIELDS);
        Item item;
        if (n != ITEM_FIELDS || !toInt(f[0], item.id) ||
            !validItemType(f[1]) || !validItemStatus(f[8]) ||
            findItemIndex(items, count, item.id) != -1)
        {
            cout << "Warning: skipped broken line " << lineNumber << " in " << path << "\n";
            skipped++;
            continue;
        }
        item.type           = f[1];
        item.category       = f[2];
        item.description    = f[3];
        item.colour         = f[4];
        item.location       = f[5];
        item.date           = f[6];
        item.contact        = f[7];
        item.status         = f[8];
        item.secretQuestion = f[9];
        item.secretAnswer   = f[10];
        items[count] = item;
        count++;
    }
    file.close();
    if (skipped > 0)
        cout << skipped << " broken line(s) skipped in " << path << "\n";
    return true;
}

bool saveItems(const Item items[], int count, const string& path)
{
    string tmpPath = path + ".tmp";
    ofstream file(tmpPath.c_str());
    if (!file)
    {
        cout << "Error: could not write " << tmpPath
             << " (does the data folder exist? run from the project root)\n";
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        Item it = items[i];
        cleanItem(it);
        file << it.id             << FIELD_SEPARATOR
             << it.type           << FIELD_SEPARATOR
             << it.category       << FIELD_SEPARATOR
             << it.description    << FIELD_SEPARATOR
             << it.colour         << FIELD_SEPARATOR
             << it.location       << FIELD_SEPARATOR
             << it.date           << FIELD_SEPARATOR
             << it.contact        << FIELD_SEPARATOR
             << it.status         << FIELD_SEPARATOR
             << it.secretQuestion << FIELD_SEPARATOR
             << it.secretAnswer   << "\n";
    }
    file.close();
    if (file.fail())
    {
        cout << "Error: writing " << tmpPath << " failed\n";
        return false;
    }
    return replaceFile(tmpPath, path);
}

// ===============================================================
// Items: IDs, add, find, update
// ===============================================================

int nextItemId(const Item items[], int count)
{
    int highest = FIRST_ITEM_ID - 1;
    for (int i = 0; i < count; i++)
        if (items[i].id > highest) highest = items[i].id;
    return highest + 1;
}

int addItem(Item items[], int& count, Item newItem, const string& path)
{
    if (count >= MAX_ITEMS)
    {
        cout << "Sorry, the system is full (" << MAX_ITEMS << " items).\n";
        return -1;
    }
    cleanItem(newItem);
    newItem.id = nextItemId(items, count);
    newItem.status = STATUS_OPEN;
    if (newItem.type == TYPE_LOST)
    {
        // Lost reports have no secret question
        newItem.secretQuestion = "";
        newItem.secretAnswer = "";
    }
    items[count] = newItem;
    count++;
    if (!saveItems(items, count, path))
        cout << "Warning: the report was added but could not be saved to the file.\n";
    return newItem.id;
}

int findItemIndex(const Item items[], int count, int id)
{
    for (int i = 0; i < count; i++)
        if (items[i].id == id) return i;
    return -1;
}

bool updateItemStatus(Item items[], int count, int id, const string& newStatus,
                      const string& path)
{
    if (!validItemStatus(newStatus)) return false;
    int index = findItemIndex(items, count, id);
    if (index == -1) return false;
    items[index].status = newStatus;
    return saveItems(items, count, path);
}

// ===============================================================
// Claims: load / save
// ===============================================================

bool loadClaims(Claim claims[], int& count, const string& path)
{
    count = 0;
    ifstream file(path.c_str());
    if (!file)
        return true;   // no file yet = no claims

    string line;
    int lineNumber = 0;
    int skipped = 0;
    while (getline(file, line))
    {
        lineNumber++;
        stripCarriageReturn(line);
        if (isBlank(line)) continue;

        if (count >= MAX_CLAIMS)
        {
            cout << "Warning: " << path << " has more than " << MAX_CLAIMS
                 << " claims. The rest were not loaded.\n";
            break;
        }

        string f[CLAIM_FIELDS];
        int n = splitLine(line, f, CLAIM_FIELDS);
        Claim c;
        if (n != CLAIM_FIELDS || !toInt(f[0], c.id) || !toInt(f[1], c.itemId) ||
            !validClaimStatus(f[6]) || findClaimIndex(claims, count, c.id) != -1)
        {
            cout << "Warning: skipped broken line " << lineNumber << " in " << path << "\n";
            skipped++;
            continue;
        }
        c.claimantName    = f[2];
        c.claimantContact = f[3];
        c.answerGiven     = f[4];
        c.date            = f[5];
        c.status          = f[6];
        claims[count] = c;
        count++;
    }
    file.close();
    if (skipped > 0)
        cout << skipped << " broken line(s) skipped in " << path << "\n";
    return true;
}

bool saveClaims(const Claim claims[], int count, const string& path)
{
    string tmpPath = path + ".tmp";
    ofstream file(tmpPath.c_str());
    if (!file)
    {
        cout << "Error: could not write " << tmpPath
             << " (does the data folder exist? run from the project root)\n";
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        Claim c = claims[i];
        cleanClaim(c);
        file << c.id              << FIELD_SEPARATOR
             << c.itemId          << FIELD_SEPARATOR
             << c.claimantName    << FIELD_SEPARATOR
             << c.claimantContact << FIELD_SEPARATOR
             << c.answerGiven     << FIELD_SEPARATOR
             << c.date            << FIELD_SEPARATOR
             << c.status          << "\n";
    }
    file.close();
    if (file.fail())
    {
        cout << "Error: writing " << tmpPath << " failed\n";
        return false;
    }
    return replaceFile(tmpPath, path);
}

// ===============================================================
// Claims: IDs, add, find, update
// ===============================================================

int nextClaimId(const Claim claims[], int count)
{
    int highest = FIRST_CLAIM_ID - 1;
    for (int i = 0; i < count; i++)
        if (claims[i].id > highest) highest = claims[i].id;
    return highest + 1;
}

int addClaim(Claim claims[], int& count, Claim newClaim, const string& path)
{
    if (count >= MAX_CLAIMS)
    {
        cout << "Sorry, the system is full (" << MAX_CLAIMS << " claims).\n";
        return -1;
    }
    cleanClaim(newClaim);
    newClaim.id = nextClaimId(claims, count);
    newClaim.status = CLAIM_PENDING;
    claims[count] = newClaim;
    count++;
    if (!saveClaims(claims, count, path))
        cout << "Warning: the claim was added but could not be saved to the file.\n";
    return newClaim.id;
}

int findClaimIndex(const Claim claims[], int count, int claimId)
{
    for (int i = 0; i < count; i++)
        if (claims[i].id == claimId) return i;
    return -1;
}

bool updateClaimStatus(Claim claims[], int count, int claimId, const string& newStatus,
                       const string& path)
{
    if (!validClaimStatus(newStatus)) return false;
    int index = findClaimIndex(claims, count, claimId);
    if (index == -1) return false;
    claims[index].status = newStatus;
    return saveClaims(claims, count, path);
}

int getClaimsForItem(const Claim claims[], int count, int itemId, int indexes[])
{
    int found = 0;
    for (int i = 0; i < count; i++)
        if (claims[i].itemId == itemId)
        {
            indexes[found] = i;
            found++;
        }
    return found;
}

// ===============================================================
// Viewing
// ===============================================================

static void printItemCommon(const Item& item)
{
    cout << "----------------------------------------------------\n";
    cout << "ID: " << item.id << "   [" << item.type << "]   Status: " << item.status << "\n";
    cout << "  Category    : " << item.category << "\n";
    cout << "  Description : " << item.description << "\n";
    cout << "  Colour      : " << item.colour << "\n";
    cout << "  Location    : " << item.location << "\n";
    cout << "  Date        : " << item.date << "\n";
    cout << "  Contact     : " << item.contact << "\n";
    if (item.type == TYPE_FOUND && item.secretQuestion != "")
        cout << "  Verification question: " << item.secretQuestion << "\n";
}

void printItemPublic(const Item& item)
{
    printItemCommon(item);   // secret answer is deliberately left out
}

void printItemAdmin(const Item& item)
{
    printItemCommon(item);
    if (item.type == TYPE_FOUND)
        cout << "  Secret answer (ADMIN): " << item.secretAnswer << "\n";
}

void listItems(const Item items[], int count, const string& typeFilter, bool adminView)
{
    int shown = 0;
    for (int i = 0; i < count; i++)
    {
        if (typeFilter != "" && items[i].type != typeFilter) continue;
        if (adminView) printItemAdmin(items[i]);
        else           printItemPublic(items[i]);
        shown++;
    }
    if (shown == 0)
        cout << "No items to show.\n";
    else
        cout << "----------------------------------------------------\n"
             << shown << " item(s) shown.\n";
}

void printClaim(const Claim& claim)
{
    cout << "----------------------------------------------------\n";
    cout << "Claim #" << claim.id << " on item " << claim.itemId
         << "   Status: " << claim.status << "\n";
    cout << "  Claimant : " << claim.claimantName << "\n";
    cout << "  Contact  : " << claim.claimantContact << "\n";
    cout << "  Answer   : " << claim.answerGiven << "\n";
    cout << "  Date     : " << claim.date << "\n";
}

void listClaims(const Claim claims[], int count, const string& statusFilter)
{
    int shown = 0;
    for (int i = 0; i < count; i++)
    {
        if (statusFilter != "" && claims[i].status != statusFilter) continue;
        printClaim(claims[i]);
        shown++;
    }
    if (shown == 0)
        cout << "No claims to show.\n";
    else
        cout << "----------------------------------------------------\n"
             << shown << " claim(s) shown.\n";
}

// ===============================================================
// Admin summary report
// ===============================================================

void printSummaryReport(const Item items[], int itemCount,
                        const Claim claims[], int claimCount)
{
    int lost = 0, found = 0, open = 0, claimed = 0, returned = 0;

    // Build the category list from the data itself
    string categories[MAX_ITEMS];
    int catReported[MAX_ITEMS];
    int catReturned[MAX_ITEMS];
    int catPending[MAX_ITEMS];
    int catCount = 0;

    for (int i = 0; i < itemCount; i++)
    {
        const Item& it = items[i];
        if (it.type == TYPE_LOST) lost++; else found++;
        if (it.status == STATUS_OPEN)          open++;
        else if (it.status == STATUS_CLAIMED)  claimed++;
        else if (it.status == STATUS_RETURNED) returned++;

        int c = -1;
        for (int k = 0; k < catCount; k++)
            if (categories[k] == it.category) { c = k; break; }
        if (c == -1)
        {
            c = catCount;
            categories[c] = it.category;
            catReported[c] = 0; catReturned[c] = 0; catPending[c] = 0;
            catCount++;
        }
        catReported[c]++;
        if (it.status == STATUS_RETURNED) catReturned[c]++;
        else                              catPending[c]++;
    }

    int pendingClaims = 0, approvedClaims = 0, rejectedClaims = 0;
    for (int i = 0; i < claimCount; i++)
    {
        if (claims[i].status == CLAIM_PENDING)       pendingClaims++;
        else if (claims[i].status == CLAIM_APPROVED) approvedClaims++;
        else if (claims[i].status == CLAIM_REJECTED) rejectedClaims++;
    }

    cout << "\n================ FindIt NUST - Summary Report ================\n";
    cout << "Total items reported : " << itemCount
         << "   (Lost: " << lost << ", Found: " << found << ")\n";
    cout << "Returned             : " << returned << "\n";
    cout << "Still pending        : " << (open + claimed)
         << "   (Open: " << open << ", Claimed awaiting pickup: " << claimed << ")\n";

    cout << "\n" << left << setw(22) << "Category"
         << right << setw(10) << "Reported" << setw(10) << "Returned"
         << setw(10) << "Pending" << "\n";
    cout << "--------------------------------------------------------------\n";
    for (int k = 0; k < catCount; k++)
    {
        cout << left << setw(22) << categories[k]
             << right << setw(10) << catReported[k] << setw(10) << catReturned[k]
             << setw(10) << catPending[k] << "\n";
    }
    if (catCount == 0)
        cout << "(no items yet)\n";

    cout << "\nClaims: " << claimCount << " total   (Pending: " << pendingClaims
         << ", Approved: " << approvedClaims << ", Rejected: " << rejectedClaims << ")\n";
    cout << "==============================================================\n\n";
}

// ---------------------------------------------------------------
// search.cpp  -  see search.h for what each function does
// Owner: Syeda Alayina Asim
// ---------------------------------------------------------------
#include "search.h"
#include "storage.h"      // findItemIndex, printItemPublic
#include "validation.h"   // toLowerStr, isValidDate, getValidInt, getYesNo, ...
#include <iostream>
using namespace std;

// Points in scoreMatch (they add up to a maximum of 100).
const int POINTS_CATEGORY = 30;
const int POINTS_LOCATION = 20;
const int POINTS_COLOUR   = 15;
const int POINTS_DATE     = 20;   // minus 2 for every day apart
const int POINTS_PER_WORD = 5;    // per shared description word...
const int MAX_WORD_POINTS = 15;   // ...up to this many points
const int MAX_WORDS       = 30;   // most words we look at in one text
const int MAX_SHOWN       = 10;   // most matches viewMatches prints

// Everyday words that say nothing about an object.
static const int NUM_COMMON = 16;
static const string COMMON_WORDS[NUM_COMMON] = {
    "the", "and", "with", "for", "has", "have", "was", "near",
    "from", "this", "that", "its", "are", "lost", "found", "left"
};

// ===============================================================
// Helpers (only used inside this file)
// ===============================================================

static bool isCommonWord(const string& word)
{
    for (int i = 0; i < NUM_COMMON; i++)
        if (word == COMMON_WORDS[i]) return true;
    return false;
}

// Splits text into lowercase words (letters and digits only) and stores them
// in words[]. With skipCommon, words shorter than 3 letters and common words
// are dropped. Returns how many words were stored.
static int splitWords(const string& text, string words[], bool skipCommon)
{
    int n = 0;
    string word = "";
    string s = toLowerStr(text) + " ";   // the extra space ends the last word
    for (size_t i = 0; i < s.length(); i++)
    {
        if ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= '0' && s[i] <= '9'))
        {
            word += s[i];
            continue;
        }
        bool keep = !word.empty() && !(skipCommon && (word.length() < 3 || isCommonWord(word)));
        if (keep && n < MAX_WORDS)
            words[n++] = word;
        word = "";
    }
    return n;
}

// True if every keyword appears somewhere in the item's text fields.
static bool hasAllKeywords(const Item& item, const string& keywords)
{
    string text = toLowerStr(item.description + " " + item.category + " " +
                             item.colour + " " + item.location);
    string words[MAX_WORDS];
    int n = splitWords(keywords, words, false);
    for (int i = 0; i < n; i++)
        if (text.find(words[i]) == string::npos) return false;
    return true;
}

// Counts days since a fixed starting point (date must already be valid).
static int dayNumber(const string& date)
{
    int y = stoi(date.substr(0, 4));
    int m = stoi(date.substr(5, 2));
    int d = stoi(date.substr(8, 2));
    if (m <= 2) { y--; m += 12; }   // treat Jan/Feb as months 13/14 of last year
    return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d;
}

// Number of days between two dates, or -1 if either date is not valid.
static int daysApart(const string& a, const string& b)
{
    if (!isValidDate(a) || !isValidDate(b)) return -1;
    int diff = dayNumber(a) - dayNumber(b);
    return diff < 0 ? -diff : diff;
}

// ===============================================================
// Search and filters
// ===============================================================

bool matchesFilter(const Item& item, const SearchFilter& filter)
{
    if (filter.type != ""     && item.type != filter.type)         return false;
    if (filter.location != "" && item.location != filter.location) return false;
    // YYYY-MM-DD dates sort correctly as plain text, so < and > work.
    if (filter.dateFrom != "" && item.date < filter.dateFrom)      return false;
    if (filter.dateTo != ""   && item.date > filter.dateTo)        return false;
    return hasAllKeywords(item, filter.keywords);
}

int filterItems(const Item items[], int count, const SearchFilter& filter, int results[])
{
    int found = 0;
    for (int i = 0; i < count; i++)
        if (matchesFilter(items[i], filter))
            results[found++] = i;
    return found;
}

// ===============================================================
// Matching a Lost item against Found items
// ===============================================================

int scoreMatch(const Item& lost, const Item& found)
{
    if (lost.category != found.category) return 0;   // a different kind of object is never a match
    int score = POINTS_CATEGORY;

    if (lost.location == found.location)
        score += POINTS_LOCATION;

    string lostColour = toLowerStr(lost.colour), foundColour = toLowerStr(found.colour);
    if (lostColour != "" && foundColour != "" &&
        (lostColour.find(foundColour) != string::npos ||
         foundColour.find(lostColour) != string::npos))   // "Dark Blue" matches "Blue"
        score += POINTS_COLOUR;

    int days = daysApart(lost.date, found.date);
    if (days >= 0 && days < 10)
        score += POINTS_DATE - 2 * days;

    string lostWords[MAX_WORDS], foundWords[MAX_WORDS];
    int lostCount  = splitWords(lost.description,  lostWords,  true);
    int foundCount = splitWords(found.description, foundWords, true);
    int wordPoints = 0;
    for (int i = 0; i < lostCount; i++)
        for (int j = 0; j < foundCount; j++)
            if (lostWords[i] == foundWords[j])
            {
                wordPoints += POINTS_PER_WORD;
                break;
            }
    return score + (wordPoints > MAX_WORD_POINTS ? MAX_WORD_POINTS : wordPoints);
}

int findMatches(const Item items[], int count, const Item& lost, int results[], int scores[])
{
    int n = 0;
    for (int i = 0; i < count; i++)
    {
        if (items[i].type != TYPE_FOUND || items[i].status != STATUS_OPEN) continue;
        int score = scoreMatch(lost, items[i]);
        if (score == 0) continue;

        // Insert in sorted position (highest score first; ties keep file order).
        int pos = n;
        while (pos > 0 && scores[pos - 1] < score)
        {
            results[pos] = results[pos - 1];
            scores[pos]  = scores[pos - 1];
            pos--;
        }
        results[pos] = i;
        scores[pos]  = score;
        n++;
    }
    return n;
}

// ===============================================================
// Screens the user sees
// ===============================================================

void searchMenu(const Item items[], int count)
{
    SearchFilter filter;
    cout << "\n--- Search items ---\n";

    if (getYesNo("Search by keyword(s)?"))
        filter.keywords = getNonEmptyString("Keyword(s): ");

    int choice = getValidInt("Type: 1) Any  2) Lost  3) Found\nEnter choice: ", 1, 3);
    if (choice == 2) filter.type = TYPE_LOST;
    if (choice == 3) filter.type = TYPE_FOUND;

    if (getYesNo("Filter by location?"))
        filter.location = selectLocation();

    if (getYesNo("Filter by date range?"))
    {
        filter.dateFrom = getValidDate("From date (YYYY-MM-DD): ");
        filter.dateTo   = getValidDate("To date   (YYYY-MM-DD): ");
        while (filter.dateTo < filter.dateFrom)
        {
            cout << "  Error: the 'To' date cannot be before the 'From' date.\n";
            filter.dateTo = getValidDate("To date   (YYYY-MM-DD): ");
        }
    }

    int results[MAX_ITEMS];
    int n = filterItems(items, count, filter, results);
    if (n == 0)
    {
        cout << "\nNo items match your search.\n";
        return;
    }
    for (int i = 0; i < n; i++)
        printItemPublic(items[results[i]]);
    cout << "----------------------------------------------------\n"
         << n << " item(s) found.\n";
}

void viewMatches(const Item items[], int count)
{
    int id = getValidInt("\nEnter the ID of your LOST item: ", FIRST_ITEM_ID, 99999);
    int index = findItemIndex(items, count, id);
    if (index == -1)
    {
        cout << "No item with ID " << id << " exists.\n";
        return;
    }
    if (items[index].type != TYPE_LOST)
    {
        cout << "Item " << id << " is a Found item. Please enter the ID of a Lost item.\n";
        return;
    }

    int results[MAX_ITEMS], scores[MAX_ITEMS];
    int n = findMatches(items, count, items[index], results, scores);
    if (n == 0)
    {
        cout << "No possible matches found yet. Please check again later.\n";
        return;
    }
    int shown = (n < MAX_SHOWN) ? n : MAX_SHOWN;
    cout << "\nBest matches for item " << id << " (" << shown << " of " << n << "):\n";
    for (int i = 0; i < shown; i++)
    {
        cout << "\nMatch " << (i + 1) << "  -  score " << scores[i] << "/100\n";
        printItemPublic(items[results[i]]);
    }
}

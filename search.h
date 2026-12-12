#ifndef SEARCH_H
#define SEARCH_H
#include "models.h"
// ---------------------------------------------------------------
// search.h  -  Search, filtering and lost/found matching for FindIt NUST
// Owner: Syeda Alayina Asim
//
// How the rest of the program uses it (in main), after loadItems():
//     searchMenu(items, itemCount);    // menu option "Search"
//     viewMatches(items, itemCount);   // menu option "View matches"
// ---------------------------------------------------------------

// What the user wants to search for. An empty string means "don't filter on this".
struct SearchFilter
{
    std::string keywords;   // words that must ALL appear (description/category/colour/location)
    std::string type;       // "", TYPE_LOST or TYPE_FOUND
    std::string location;   // "" or one of the location menu names
    std::string dateFrom;   // "" or YYYY-MM-DD (start of range)
    std::string dateTo;     // "" or YYYY-MM-DD (end of range)
};

// True if the item passes every filter that was filled in.
bool matchesFilter(const Item& item, const SearchFilter& filter);
// Fills results[] with the array positions of all matching items. Returns how many.
int  filterItems(const Item items[], int count, const SearchFilter& filter, int results[]);

// Score (0-100) of how well a Found item matches a Lost item. 0 = not a match.
int  scoreMatch(const Item& lost, const Item& found);
// Fills results[] / scores[] with every possible Found match for a Lost item,
// best score first. Returns how many.
int  findMatches(const Item items[], int count, const Item& lost, int results[], int scores[]);

// Interactive screens (these ask the user questions and print results).
void searchMenu(const Item items[], int count);
void viewMatches(const Item items[], int count);

#endif

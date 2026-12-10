#ifndef VALIDATION_H
#define VALIDATION_H
#include <string>
// ---------------------------------------------------------------
// validation.h  -  Safe input helpers for FindIt NUST
// Owner: Ahmed Ali Ashraf
//
// Everything reads with getline(), so the input buffer never gets
// stuck and typing letters instead of numbers can't crash/loop.
// ---------------------------------------------------------------
// Fixed lists (shared by everyone so spelling is always consistent)
const int NUM_CATEGORIES = 7;
const int NUM_LOCATIONS  = 10;
// Removes leading/trailing spaces, tabs, newlines.
std::string trim(const std::string &s);
// Returns a lowercase copy of s (used for case-insensitive comparison).
std::string toLowerStr(const std::string &s);
// Asks until the user enters a whole number between minVal and maxVal.
int getValidInt(const std::string &prompt, int minVal, int maxVal);
// Asks until the user enters something non-blank that has no '|'
// (the '|' character is our file separator, so it is forbidden).
std::string getNonEmptyString(const std::string &prompt);
// Checks that a string is a real date in YYYY-MM-DD format
// (handles month lengths and leap years).
bool isValidDate(const std::string &date);
// Asks until the user enters a valid YYYY-MM-DD date. Returns it.
std::string getValidDate(const std::string &prompt);
// Numbered menus - return the chosen category / location text.
std::string selectCategory();
std::string selectLocation();
// Asks a yes/no question. Returns true for y/yes, false for n/no.
bool getYesNo(const std::string &prompt);
#endif
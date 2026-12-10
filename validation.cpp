#include "validation.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace std;

// Fixed lists - change them here and every menu updates automatically.
static const string CATEGORIES[NUM_CATEGORIES] = {
    "Electronics",
    "ID Card / Documents",
    "Keys",
    "Bottle / Tumbler",
    "Stationery / Calculator",
    "Bag / Wallet",
    "Other"
};

static const string LOCATIONS[NUM_LOCATIONS] = {
    "SEECS", "NBS", "SADA", "SMME", "Central Library",
    "C1", "C2", "Concordia", "Hostels", "Other"
};

// ---------------------------------------------------------------
// Small string helpers
// ---------------------------------------------------------------
string trim(const string &s)
{
    const string whitespace = " \t\r\n";
    size_t start = s.find_first_not_of(whitespace);
    if (start == string::npos)
        return "";                       // string is all blanks
    size_t end = s.find_last_not_of(whitespace);
    return s.substr(start, end - start + 1);
}

string toLowerStr(const string &s)
{
    string result = s;
    for (size_t i = 0; i < result.length(); i++)
    {
        if (result[i] >= 'A' && result[i] <= 'Z')
            result[i] = result[i] - 'A' + 'a';
    }
    return result;
}

// Reads one full line. If input ends (Ctrl+Z / closed stdin), exit
// cleanly instead of looping forever.
static string readLine()
{
    string line;
    if (!getline(cin, line))
    {
        cout << "\nInput closed. Exiting program.\n";
        exit(0);
    }
    return line;
}

// ---------------------------------------------------------------
// getValidInt
// ---------------------------------------------------------------
int getValidInt(const string &prompt, int minVal, int maxVal)
{
    while (true)
    {
        cout << prompt;
        string input = trim(readLine());

        if (input.empty())
        {
            cout << "  Error: input cannot be empty.\n";
            continue;
        }

        // Allow an optional leading '-' then digits only.
        size_t i = 0;
        if (input[0] == '-')
            i = 1;

        bool allDigits = (i < input.length());   // need at least 1 digit
        for (size_t j = i; j < input.length(); j++)
        {
            if (input[j] < '0' || input[j] > '9')
            {
                allDigits = false;
                break;
            }
        }

        // Max 9 digits so the number can never overflow an int.
        if (!allDigits || input.length() - i > 9)
        {
            cout << "  Error: please enter a whole number.\n";
            continue;
        }

        int value = stoi(input);
        if (value < minVal || value > maxVal)
        {
            cout << "  Error: number must be between " << minVal
                 << " and " << maxVal << ".\n";
            continue;
        }
        return value;
    }
}

// ---------------------------------------------------------------
// getNonEmptyString
// ---------------------------------------------------------------
string getNonEmptyString(const string &prompt)
{
    while (true)
    {
        cout << prompt;
        string input = trim(readLine());

        if (input.empty())
        {
            cout << "  Error: this field cannot be blank.\n";
            continue;
        }
        if (input.find('|') != string::npos)
        {
            cout << "  Error: the '|' character is not allowed.\n";
            continue;
        }
        return input;
    }
}

// ---------------------------------------------------------------
// Dates
// ---------------------------------------------------------------
static bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

bool isValidDate(const string &date)
{
    // Must look exactly like YYYY-MM-DD (10 characters).
    if (date.length() != 10 || date[4] != '-' || date[7] != '-')
        return false;

    for (int i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7)
            continue;
        if (date[i] < '0' || date[i] > '9')
            return false;
    }

    int year  = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day   = stoi(date.substr(8, 2));

    if (year < 2000 || year > 2100)
        return false;
    if (month < 1 || month > 12)
        return false;

    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year))
        daysInMonth[1] = 29;

    return day >= 1 && day <= daysInMonth[month - 1];
}

string getValidDate(const string &prompt)
{
    while (true)
    {
        cout << prompt;
        string input = trim(readLine());

        if (isValidDate(input))
            return input;

        cout << "  Error: enter a real date as YYYY-MM-DD (e.g. 2026-12-10).\n";
    }
}

// ---------------------------------------------------------------
// Numbered menus
// ---------------------------------------------------------------
string selectCategory()
{
    cout << "\nSelect category:\n";
    for (int i = 0; i < NUM_CATEGORIES; i++)
        cout << "  " << (i + 1) << ". " << CATEGORIES[i] << "\n";

    int choice = getValidInt("Enter choice: ", 1, NUM_CATEGORIES);
    return CATEGORIES[choice - 1];
}

string selectLocation()
{
    cout << "\nSelect location:\n";
    for (int i = 0; i < NUM_LOCATIONS; i++)
        cout << "  " << (i + 1) << ". " << LOCATIONS[i] << "\n";

    int choice = getValidInt("Enter choice: ", 1, NUM_LOCATIONS);
    return LOCATIONS[choice - 1];
}

// ---------------------------------------------------------------
// Yes / No
// ---------------------------------------------------------------
bool getYesNo(const string &prompt)
{
    while (true)
    {
        cout << prompt << " (y/n): ";
        string input = toLowerStr(trim(readLine()));

        if (input == "y" || input == "yes")
            return true;
        if (input == "n" || input == "no")
            return false;

        cout << "  Error: please type y or n.\n";
    }
}
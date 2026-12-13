// ---------------------------------------------------------------
// main.cpp  -  FindIt NUST: main menu loop
// Owner: Ahmed Ali Ashraf
// ---------------------------------------------------------------
#include <iostream>
#include <filesystem>
#include "models.h"
#include "storage.h"
#include "validation.h"
#include "search.h"
#include "claims_admin.h"
using namespace std;

// Creates the data/ folder on first run so saving never fails.
static void ensureDataFolder()
{
    error_code ec;
    filesystem::create_directories("data", ec);
    if (ec)
        cout << "Warning: could not create the data folder. Records may not be saved.\n";
}

// Asks the questions for one Lost or Found report and stores it.
static void reportItem(Item items[], int& itemCount, const string& type)
{
    cout << "\n=========== Report a " << type << " Item ===========\n";
    Item it;
    it.id          = 0;                       // addItem assigns the real ID
    it.type        = type;
    it.status      = STATUS_OPEN;
    it.category    = selectCategory();
    it.description = getNonEmptyString("Short description (e.g. black Casio calculator): ");
    it.colour      = getNonEmptyString("Colour: ");
    it.location    = selectLocation();
    it.date        = getValidDate(type == TYPE_LOST ? "Date lost (YYYY-MM-DD): "
                                                    : "Date found (YYYY-MM-DD): ");
    it.contact     = getNonEmptyString("Your contact (phone/email): ");

    if (type == TYPE_FOUND)
    {
        cout << "\nSet a verification question only the real owner can answer\n"
             << "(e.g. \"What is the wallpaper on the phone?\"). Do NOT put the answer in the description.\n";
        it.secretQuestion = getNonEmptyString("Verification question: ");
        it.secretAnswer   = getNonEmptyString("Correct answer (kept private, admin only): ");
    }
    else
    {
        it.secretQuestion = "";
        it.secretAnswer   = "";
    }

    int newId = addItem(items, itemCount, it);
    if (newId == -1)
        cout << "Sorry, the system is full. Your report could not be saved.\n";
    else
        cout << "\nReport saved. Your item ID is " << newId << " - please remember it.\n";
}

static void showMenu()
{
    cout << "\n=========== FindIt NUST - Lost & Found ===========\n";
    cout << " 1. Report a LOST item\n";
    cout << " 2. Report a FOUND item\n";
    cout << " 3. View all Lost items\n";
    cout << " 4. View all Found items\n";
    cout << " 5. Search items\n";
    cout << " 6. View possible matches for my Lost item\n";
    cout << " 7. Claim a Found item\n";
    cout << " 8. Admin panel\n";
    cout << " 0. Exit\n";
}

int main()
{
    static Item  items[MAX_ITEMS];
    static Claim claims[MAX_CLAIMS];
    int itemCount  = 0;
    int claimCount = 0;

    ensureDataFolder();
    if (!loadItems(items, itemCount))
        cout << "Warning: items file exists but could not be read.\n";
    if (!loadClaims(claims, claimCount))
        cout << "Warning: claims file exists but could not be read.\n";

    cout << "Welcome to FindIt NUST. Loaded " << itemCount << " item(s) and "
         << claimCount << " claim(s).\n";

    int choice;
    do
    {
        showMenu();
        choice = getValidInt("Choice: ", 0, 8);

        switch (choice)
        {
        case 1: reportItem(items, itemCount, TYPE_LOST);                 break;
        case 2: reportItem(items, itemCount, TYPE_FOUND);                break;
        case 3: listItems(items, itemCount, TYPE_LOST);                  break;
        case 4: listItems(items, itemCount, TYPE_FOUND);                 break;
        case 5: searchMenu(items, itemCount);                            break;
        case 6: viewMatches(items, itemCount);                           break;
        case 7: submitClaim(items, itemCount, claims, claimCount);       break;
        case 8: adminMenu(items, itemCount, claims, claimCount);         break;
        case 0: cout << "\nGoodbye! All records are saved.\n";           break;
        }
    } while (choice != 0);

    return 0;
}
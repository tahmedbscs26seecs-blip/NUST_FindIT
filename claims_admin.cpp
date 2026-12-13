// ---------------------------------------------------------------
// claims_admin.cpp  -  see claims_admin.h
// ---------------------------------------------------------------
#include "claims_admin.h"
#include "storage.h"
#include "validation.h"
#include <iostream>
#include <ctime>
using namespace std;

// ===============================================================
// Helpers
// ===============================================================

// Today's date as YYYY-MM-DD.
static string todayDate()
{
    time_t now = time(0);
    tm* local = localtime(&now);
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    return string(buffer);
}

bool answersMatch(const string& expected, const string& given)
{
    string a = toLowerStr(trim(expected));
    string b = toLowerStr(trim(given));
    return a != "" && a == b;
}

// ===============================================================
// Claim process (normal users)
// ===============================================================

void submitClaim(const Item items[], int itemCount, Claim claims[], int& claimCount)
{
    cout << "\n=========== Claim a Found Item ===========\n";

    // Are there any Found items that can still be claimed?
    int available = 0;
    for (int i = 0; i < itemCount; i++)
        if (items[i].type == TYPE_FOUND && items[i].status == STATUS_OPEN)
            available++;
    if (available == 0)
    {
        cout << "There are no Found items waiting to be claimed right now.\n";
        return;
    }

    if (getYesNo("Show the list of Found items first?"))
    {
        // Only Open Found items can be claimed, so only show those.
        for (int i = 0; i < itemCount; i++)
            if (items[i].type == TYPE_FOUND && items[i].status == STATUS_OPEN)
                printItemPublic(items[i]);
        cout << "----------------------------------------------------\n";
    }

    int id = getValidInt("Enter the ID of the Found item (0 to cancel): ", 0, 999999);
    if (id == 0)
    {
        cout << "Claim cancelled.\n";
        return;
    }

    int index = findItemIndex(items, itemCount, id);
    if (index == -1 || items[index].type != TYPE_FOUND)
    {
        cout << "No Found item with ID " << id << ".\n";
        return;
    }
    if (items[index].status != STATUS_OPEN)
    {
        cout << "Item " << id << " is no longer available to claim (status: "
             << items[index].status << ").\n";
        return;
    }
    if (items[index].secretQuestion == "")
    {
        cout << "This item has no verification question, so it cannot be claimed "
             << "online. Please contact: " << items[index].contact << "\n";
        return;
    }

    cout << "\nYou are claiming:\n";
    printItemPublic(items[index]);
    cout << "----------------------------------------------------\n";
    cout << "Only the real owner should know the answer to the question above.\n";

    Claim c;
    c.itemId          = id;
    c.claimantName    = getNonEmptyString("Your name: ");
    c.claimantContact = getNonEmptyString("Your contact number: ");

    // One pending claim per person per item.
    int existing[MAX_CLAIMS];
    int n = getClaimsForItem(claims, claimCount, id, existing);
    for (int k = 0; k < n; k++)
    {
        const Claim& old = claims[existing[k]];
        if (old.status == CLAIM_PENDING && old.claimantContact == c.claimantContact)
        {
            cout << "You already have a pending claim (#" << old.id
                 << ") on this item. Please wait for the admin.\n";
            return;
        }
    }

    c.answerGiven = getNonEmptyString("Answer to the verification question: ");
    c.date        = todayDate();
    c.id          = 0;                 // addClaim assigns the real ID
    c.status      = CLAIM_PENDING;     // addClaim also sets this

    int newId = addClaim(claims, claimCount, c);
    if (newId == -1)
        cout << "Sorry, your claim could not be submitted.\n";
    else
        cout << "\nClaim #" << newId << " submitted. Status: Pending.\n"
             << "The admin will check your answer and contact you.\n";
}

// ===============================================================
// Admin panel
// ===============================================================

static bool adminLogin()
{
    cout << "\n=========== Admin Login ===========\n";
    for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; attempt++)
    {
        string password = getNonEmptyString("Password: ");
        if (password == ADMIN_PASSWORD)
        {
            cout << "Login successful.\n";
            return true;
        }
        cout << "Wrong password. Attempts left: " << (MAX_LOGIN_ATTEMPTS - attempt) << "\n";
    }
    cout << "Too many wrong attempts. Returning to main menu.\n";
    return false;
}

// Reject every OTHER pending claim on this item (it has just been claimed).
static void rejectOtherPendingClaims(Claim claims[], int claimCount, int itemId, int keepClaimId)
{
    for (int i = 0; i < claimCount; i++)
    {
        if (claims[i].itemId == itemId && claims[i].id != keepClaimId &&
            claims[i].status == CLAIM_PENDING)
        {
            updateClaimStatus(claims, claimCount, claims[i].id, CLAIM_REJECTED);
            cout << "  (Claim #" << claims[i].id << " on the same item was rejected automatically.)\n";
        }
    }
}

static void reviewClaim(Item items[], int itemCount, Claim claims[], int claimCount)
{
    cout << "\n--- Pending claims ---\n";
    listClaims(claims, claimCount, CLAIM_PENDING);

    int claimId = getValidInt("Enter claim ID to review (0 to go back): ", 0, 999999);
    if (claimId == 0)
        return;

    int ci = findClaimIndex(claims, claimCount, claimId);
    if (ci == -1)
    {
        cout << "No claim with ID " << claimId << ".\n";
        return;
    }
    if (claims[ci].status != CLAIM_PENDING)
    {
        cout << "Claim " << claimId << " is already " << claims[ci].status << ".\n";
        return;
    }

    int ii = findItemIndex(items, itemCount, claims[ci].itemId);
    if (ii == -1)
    {
        cout << "The item for this claim no longer exists.\n";
        return;
    }

    cout << "\n=========== Review ===========\n";
    cout << "ITEM (as recorded by the finder):\n";
    printItemAdmin(items[ii]);
    cout << "\nCLAIM:\n";
    printClaim(claims[ci]);
    cout << "----------------------------------------------------\n";

    bool match = answersMatch(items[ii].secretAnswer, claims[ci].answerGiven);
    bool itemOpen = (items[ii].status == STATUS_OPEN);

    cout << "Correct answer : " << items[ii].secretAnswer << "\n";
    cout << "Claimant said  : " << claims[ci].answerGiven << "\n";
    cout << "Result         : " << (match ? "ANSWER MATCHES" : "ANSWER DOES NOT MATCH") << "\n\n";

    bool canApprove = match && itemOpen;
    if (match && !itemOpen)
        cout << "This item is already " << items[ii].status << ", so it cannot be approved.\n";
    if (!match)
        cout << "A wrong answer cannot be approved. You can only reject this claim.\n";

    if (canApprove)
        cout << "1. Approve   2. Reject   0. Back\n";
    else
        cout << "2. Reject   0. Back\n";

    int choice;
    while (true)
    {
        choice = getValidInt("Choice: ", 0, 2);
        if (choice == 1 && !canApprove)
        {
            cout << "  Approval is not allowed for this claim.\n";
            continue;
        }
        break;
    }

    if (choice == 1)
    {
        updateClaimStatus(claims, claimCount, claimId, CLAIM_APPROVED);
        updateItemStatus(items, itemCount, items[ii].id, STATUS_CLAIMED);
        cout << "Claim #" << claimId << " APPROVED. Item " << items[ii].id
             << " is now marked Claimed.\n";
        cout << "Hand the item to " << claims[ci].claimantName
             << " (" << claims[ci].claimantContact << "), then use "
             << "\"Mark item as returned\".\n";
        rejectOtherPendingClaims(claims, claimCount, items[ii].id, claimId);
    }
    else if (choice == 2)
    {
        updateClaimStatus(claims, claimCount, claimId, CLAIM_REJECTED);
        cout << "Claim #" << claimId << " REJECTED.\n";
    }
}

static void markItemReturned(Item items[], int itemCount)
{
    int id = getValidInt("Enter the item ID to mark as Returned (0 to go back): ", 0, 999999);
    if (id == 0)
        return;

    int index = findItemIndex(items, itemCount, id);
    if (index == -1)
    {
        cout << "No item with ID " << id << ".\n";
        return;
    }
    const Item& it = items[index];

    if (it.status == STATUS_RETURNED)
    {
        cout << "Item " << id << " is already Returned.\n";
        return;
    }
    // A Found item may only be returned after its claim was approved.
    if (it.type == TYPE_FOUND && it.status != STATUS_CLAIMED)
    {
        cout << "A Found item can only be returned after a claim on it is approved.\n";
        return;
    }

    printItemPublic(it);
    if (!getYesNo("Mark this item as Returned?"))
    {
        cout << "Cancelled.\n";
        return;
    }
    if (updateItemStatus(items, itemCount, id, STATUS_RETURNED))
        cout << "Item " << id << " marked as Returned.\n";
    else
        cout << "Could not update the item.\n";
}

void adminMenu(Item items[], int itemCount, Claim claims[], int& claimCount)
{
    if (!adminLogin())
        return;

    int choice;
    do
    {
        cout << "\n=========== Admin Panel ===========\n";
        cout << " 1. View pending claims\n";
        cout << " 2. Review a claim (approve / reject)\n";
        cout << " 3. Mark item as returned\n";
        cout << " 4. View all items (with secret answers)\n";
        cout << " 5. View all claims\n";
        cout << " 6. Summary report\n";
        cout << " 0. Log out\n";
        choice = getValidInt("Choice: ", 0, 6);

        switch (choice)
        {
        case 1: listClaims(claims, claimCount, CLAIM_PENDING);              break;
        case 2: reviewClaim(items, itemCount, claims, claimCount);          break;
        case 3: markItemReturned(items, itemCount);                         break;
        case 4: listItems(items, itemCount, "", true);                      break;
        case 5: listClaims(claims, claimCount);                             break;
        case 6: printSummaryReport(items, itemCount, claims, claimCount);   break;
        case 0: cout << "Logged out.\n";                                    break;
        }
    } while (choice != 0);
}
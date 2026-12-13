// ---------------------------------------------------------------
// claims_core.cpp  -  see claims_core.h
// ---------------------------------------------------------------
#include "claims_core.h"
#include "claims_admin.h"   // answersMatch
#include "storage.h"
#include "validation.h"     // trim
#include <ctime>
using namespace std;

string todayDateString()
{
    time_t now = time(0);
    tm* local = localtime(&now);
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    return string(buffer);
}

bool submitClaimCore(const Item items[], int itemCount, Claim claims[], int& claimCount,
                     int itemId, const string& name, const string& contact,
                     const string& answer, int& newClaimId, string& error)
{
    string n = trim(name), c = trim(contact), a = trim(answer);
    if (n == "" || c == "" || a == "") { error = "Name, contact and answer cannot be blank."; return false; }
    if (n.find('|') != string::npos || c.find('|') != string::npos || a.find('|') != string::npos)
    { error = "The '|' character is not allowed."; return false; }

    int index = findItemIndex(items, itemCount, itemId);
    if (index == -1 || items[index].type != TYPE_FOUND)
    { error = "No Found item with ID " + to_string(itemId) + "."; return false; }
    if (items[index].status != STATUS_OPEN)
    { error = "Item " + to_string(itemId) + " is no longer available to claim (" + items[index].status + ")."; return false; }
    if (items[index].secretQuestion == "")
    { error = "This item has no verification question. Please contact " + items[index].contact + "."; return false; }

    int existing[MAX_CLAIMS];
    int k = getClaimsForItem(claims, claimCount, itemId, existing);
    for (int i = 0; i < k; i++)
        if (claims[existing[i]].status == CLAIM_PENDING && claims[existing[i]].claimantContact == c)
        { error = "You already have a pending claim (#" + to_string(claims[existing[i]].id) + ") on this item."; return false; }

    Claim claim;
    claim.id = 0;
    claim.itemId = itemId;
    claim.claimantName = n;
    claim.claimantContact = c;
    claim.answerGiven = a;
    claim.date = todayDateString();
    claim.status = CLAIM_PENDING;
    newClaimId = addClaim(claims, claimCount, claim);
    if (newClaimId == -1) { error = "The claim could not be saved (system full)."; return false; }
    return true;
}

bool approveClaimCore(Item items[], int itemCount, Claim claims[], int claimCount,
                      int claimId, int& autoRejected, string& error)
{
    autoRejected = 0;
    int ci = findClaimIndex(claims, claimCount, claimId);
    if (ci == -1) { error = "No claim with ID " + to_string(claimId) + "."; return false; }
    if (claims[ci].status != CLAIM_PENDING) { error = "Claim " + to_string(claimId) + " is already " + claims[ci].status + "."; return false; }
    int ii = findItemIndex(items, itemCount, claims[ci].itemId);
    if (ii == -1) { error = "The item for this claim no longer exists."; return false; }
    if (items[ii].status != STATUS_OPEN) { error = "Item is already " + items[ii].status + ", so it cannot be approved."; return false; }
    if (!answersMatch(items[ii].secretAnswer, claims[ci].answerGiven))
    { error = "The answer does not match. A wrong answer cannot be approved."; return false; }

    int itemId = items[ii].id;
    updateClaimStatus(claims, claimCount, claimId, CLAIM_APPROVED);
    updateItemStatus(items, itemCount, itemId, STATUS_CLAIMED);
    for (int i = 0; i < claimCount; i++)
        if (claims[i].itemId == itemId && claims[i].id != claimId && claims[i].status == CLAIM_PENDING)
        {
            updateClaimStatus(claims, claimCount, claims[i].id, CLAIM_REJECTED);
            autoRejected++;
        }
    return true;
}

bool rejectClaimCore(Claim claims[], int claimCount, int claimId, string& error)
{
    int ci = findClaimIndex(claims, claimCount, claimId);
    if (ci == -1) { error = "No claim with ID " + to_string(claimId) + "."; return false; }
    if (claims[ci].status != CLAIM_PENDING) { error = "Claim " + to_string(claimId) + " is already " + claims[ci].status + "."; return false; }
    return updateClaimStatus(claims, claimCount, claimId, CLAIM_REJECTED);
}

bool markReturnedCore(Item items[], int itemCount, int itemId, string& error)
{
    int index = findItemIndex(items, itemCount, itemId);
    if (index == -1) { error = "No item with ID " + to_string(itemId) + "."; return false; }
    if (items[index].status == STATUS_RETURNED) { error = "Item " + to_string(itemId) + " is already Returned."; return false; }
    if (items[index].type == TYPE_FOUND && items[index].status != STATUS_CLAIMED)
    { error = "A Found item can only be returned after a claim on it is approved."; return false; }
    return updateItemStatus(items, itemCount, itemId, STATUS_RETURNED);
}

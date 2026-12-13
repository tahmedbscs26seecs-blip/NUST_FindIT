#ifndef CLAIMS_ADMIN_H
#define CLAIMS_ADMIN_H
#include <string>
#include "models.h"

// ---------------------------------------------------------------
// claims_admin.h  -  Claim process and admin panel  (Ahmed)
//
// Saving is done by Tooba's storage functions (addClaim,
// updateClaimStatus, updateItemStatus), so nothing here needs to
// call save by hand.
// ---------------------------------------------------------------

const std::string ADMIN_PASSWORD = "nustadmin123";
const int MAX_LOGIN_ATTEMPTS = 3;

// True if the claimant's answer matches the finder's secret answer.
// Ignores capital letters and spaces at the start/end.
bool answersMatch(const std::string& expected, const std::string& given);

// A user claims a Found item by answering its verification question.
// The claim is saved as Pending - nothing is approved here.
void submitClaim(const Item items[], int itemCount, Claim claims[], int& claimCount);

// Password check, then the admin panel (review claims, mark returned,
// view everything, summary report).
void adminMenu(Item items[], int itemCount, Claim claims[], int& claimCount);

#endif
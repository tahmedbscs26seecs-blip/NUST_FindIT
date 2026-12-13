#ifndef CLAIMS_CORE_H
#define CLAIMS_CORE_H
#include <string>
#include "models.h"

// ---------------------------------------------------------------
// claims_core.h  -  Claim / admin RULES with no console input/output.
// Used by the GUI (the console menus in claims_admin.cpp ask the same
// questions and enforce the same rules by themselves).
// Every function returns true on success. On failure it returns false
// and puts a readable reason in 'error'. Saving to the files is done
// by Tooba's storage functions underneath, as before.
// ---------------------------------------------------------------

// Today's date as YYYY-MM-DD.
std::string todayDateString();

// A user claims an Open Found item by answering its verification question.
// Saves the claim as Pending. newClaimId receives the new claim's ID.
bool submitClaimCore(const Item items[], int itemCount, Claim claims[], int& claimCount,
                     int itemId, const std::string& name, const std::string& contact,
                     const std::string& answer, int& newClaimId, std::string& error);

// Admin approves a Pending claim. Refused if the answer does not match or
// the item is no longer Open. Marks the item Claimed and auto-rejects the
// other Pending claims on it (autoRejected = how many).
bool approveClaimCore(Item items[], int itemCount, Claim claims[], int claimCount,
                      int claimId, int& autoRejected, std::string& error);

// Admin rejects a Pending claim.
bool rejectClaimCore(Claim claims[], int claimCount, int claimId, std::string& error);

// Admin marks an item Returned. A Found item must be Claimed first.
bool markReturnedCore(Item items[], int itemCount, int itemId, std::string& error);

#endif

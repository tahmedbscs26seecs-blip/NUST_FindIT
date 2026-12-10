#ifndef STORAGE_H
#define STORAGE_H
#include "models.h"
// ---------------------------------------------------------------
// storage.h  -  Records, unique IDs, text-file save/load, viewing
//               and the admin summary report.
//
// How the rest of the program uses it (in main):
//
//     Item  items[MAX_ITEMS];   int itemCount  = 0;
//     Claim claims[MAX_CLAIMS]; int claimCount = 0;
//     loadItems(items, itemCount);
//     loadClaims(claims, claimCount);
//
// After that, ALWAYS change records through addItem / updateItemStatus /
// addClaim / updateClaimStatus. They save to the file automatically,
// so nobody else has to remember to call save.
//
// The "path" parameters at the end of some functions have defaults
// (the real data files). Leave them out; they exist only for testing.
// ---------------------------------------------------------------

// ----- Loading and saving -----
// Load returns false only if the file exists but cannot be read.
// A missing file is treated as "no records yet" (first run).
// Broken lines are skipped and reported, never crash the program.
bool loadItems(Item items[], int& count, const std::string& path = ITEMS_FILE);
bool saveItems(const Item items[], int count, const std::string& path = ITEMS_FILE);
bool loadClaims(Claim claims[], int& count, const std::string& path = CLAIMS_FILE);
bool saveClaims(const Claim claims[], int count, const std::string& path = CLAIMS_FILE);

// ----- Items -----
int  nextItemId(const Item items[], int count);
// Gives the item a new ID and status Open, cleans the text, stores it
// and saves. Returns the new ID, or -1 if the array is full.
int  addItem(Item items[], int& count, Item newItem, const std::string& path = ITEMS_FILE);
// Returns the array index of the item with this ID, or -1 if not found.
int  findItemIndex(const Item items[], int count, int id);
// Changes status (STATUS_OPEN / CLAIMED / RETURNED) and saves.
// Returns false if the ID does not exist or the status is not allowed.
bool updateItemStatus(Item items[], int count, int id, const std::string& newStatus,
                      const std::string& path = ITEMS_FILE);

// ----- Claims -----
int  nextClaimId(const Claim claims[], int count);
// Gives the claim a new ID and status Pending, stores it and saves.
// Returns the new claim ID, or -1 if the array is full.
int  addClaim(Claim claims[], int& count, Claim newClaim, const std::string& path = CLAIMS_FILE);
int  findClaimIndex(const Claim claims[], int count, int claimId);
// Changes status (CLAIM_PENDING / APPROVED / REJECTED) and saves.
bool updateClaimStatus(Claim claims[], int count, int claimId, const std::string& newStatus,
                       const std::string& path = CLAIMS_FILE);
// Fills indexes[] with the array positions of every claim on this item.
// Returns how many were found.
int  getClaimsForItem(const Claim claims[], int count, int itemId, int indexes[]);

// ----- Viewing -----
// Public view: NEVER shows the secret answer. Use for normal users.
void printItemPublic(const Item& item);
// Admin view: shows every field, including the secret answer.
void printItemAdmin(const Item& item);
// Lists items. typeFilter = "" for all, or TYPE_LOST / TYPE_FOUND.
// adminView = true shows secret answers.
void listItems(const Item items[], int count, const std::string& typeFilter = "",
               bool adminView = false);
void printClaim(const Claim& claim);
// statusFilter = "" for all, or CLAIM_PENDING / APPROVED / REJECTED.
void listClaims(const Claim claims[], int count, const std::string& statusFilter = "");

// ----- Admin summary report -----
// Totals reported / returned / still pending, broken down by category,
// plus claim totals.
void printSummaryReport(const Item items[], int itemCount,
                        const Claim claims[], int claimCount);

// ----- Helper other modules may find useful -----
// Replaces '|' and line breaks (which would break the file) with spaces
// and trims spaces at both ends.
std::string cleanField(const std::string& text);

#endif

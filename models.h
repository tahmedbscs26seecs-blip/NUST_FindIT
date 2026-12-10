#ifndef MODELS_H
#define MODELS_H
#include <string>
// ---------------------------------------------------------------
// models.h  -  Shared data definitions for FindIt NUST
// Agreed by the whole team. Tell the group chat BEFORE changing it,
// because every module depends on it.
// ---------------------------------------------------------------
// ----- Capacity limits -----
const int MAX_ITEMS  = 500;
const int MAX_CLAIMS = 500;
const int FIRST_ITEM_ID  = 1001;   // IDs start here
const int FIRST_CLAIM_ID = 1;
// ----- File paths (run the program from the project root) -----
const std::string ITEMS_FILE  = "data/items.txt";
const std::string CLAIMS_FILE = "data/claims.txt";
const char FIELD_SEPARATOR = '|';  // separates fields in the text files
// ----- Allowed values (use these constants instead of retyping strings) -----
// Item.type
const std::string TYPE_LOST  = "Lost";
const std::string TYPE_FOUND = "Found";
// Item.status
const std::string STATUS_OPEN     = "Open";
const std::string STATUS_CLAIMED  = "Claimed";
const std::string STATUS_RETURNED = "Returned";
// Claim.status
const std::string CLAIM_PENDING  = "Pending";
const std::string CLAIM_APPROVED = "Approved";
const std::string CLAIM_REJECTED = "Rejected";
// ---------------------------------------------------------------
// One lost or found report
// ---------------------------------------------------------------
struct Item
{
    int id;                      // unique, starts at 1001
    std::string type;            // TYPE_LOST or TYPE_FOUND
    std::string category;        // from selectCategory()
    std::string description;     // public description
    std::string colour;
    std::string location;        // from selectLocation()
    std::string date;            // YYYY-MM-DD
    std::string contact;         // reporter's phone/email
    std::string status;          // STATUS_OPEN / CLAIMED / RETURNED
    std::string secretQuestion;  // Found items: question only the owner can answer
    std::string secretAnswer;    // Found items: NEVER shown publicly, admin only
};
// ---------------------------------------------------------------
// One claim made on a Found item
// ---------------------------------------------------------------
struct Claim
{
    int id;                      // unique, starts at 1
    int itemId;                  // the Found item being claimed
    std::string claimantName;
    std::string claimantContact; // claimant's phone/email
    std::string answerGiven;     // claimant's answer to the item's secretQuestion (admin only)
    std::string date;            // YYYY-MM-DD the claim was made
    std::string status;          // CLAIM_PENDING / APPROVED / REJECTED
};
#endif

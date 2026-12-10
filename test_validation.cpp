// Quick manual test for validation.cpp (NOT part of the final program).
#include <iostream>
#include "validation.h"
using namespace std;
int main()
{
    int n = getValidInt("Enter a number 1-10: ", 1, 10);
    cout << "Got number: " << n << "\n";
    string name = getNonEmptyString("Enter an item description: ");
    cout << "Got text: [" << name << "]\n";
    string date = getValidDate("Enter a date (YYYY-MM-DD): ");
    cout << "Got date: " << date << "\n";
    cout << "Category: " << selectCategory() << "\n";
    cout << "Location: " << selectLocation() << "\n";
    cout << "Yes? " << (getYesNo("Continue") ? "yes" : "no") << "\n";
    return 0;
}
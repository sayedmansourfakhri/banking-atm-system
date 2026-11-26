#include "SavingsAccount.h"

#include "Utils.h"

double SavingsAccount::withdrawLimit() const {
    double available = getBalance() - MIN_BALANCE;
    return available > 0 ? available : 0.0;
}

void SavingsAccount::applyMonthEnd() {
    if (getBalance() <= 0) return;
    double interest = getBalance() * ANNUAL_INTEREST / 12.0;
    addToBalance(interest, "INTEREST", "Monthly interest (6% p.a.)");
}

std::string SavingsAccount::rulesSummary() const {
    return "Savings: 6% yearly interest paid monthly, minimum balance " + utils::money(MIN_BALANCE) + ".";
}

#include "CurrentAccount.h"

#include "Utils.h"

double CurrentAccount::withdrawLimit() const {
    double available = getBalance() + OVERDRAFT_LIMIT;
    return available > 0 ? available : 0.0;
}

void CurrentAccount::applyMonthEnd() {
    if (getBalance() < FEE_THRESHOLD) {
        addToBalance(-MONTHLY_FEE, "FEE", "Monthly maintenance fee");
    }
}

std::string CurrentAccount::rulesSummary() const {
    return "Current: no interest, overdraft up to " + utils::money(OVERDRAFT_LIMIT) + ", " +
           utils::money(MONTHLY_FEE) + " monthly fee if balance is below " + utils::money(FEE_THRESHOLD) + ".";
}

#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h"

// Inheritance: a SavingsAccount IS an Account with its own rules.
// - Earns 6% yearly interest, added monthly
// - Must keep a minimum balance of Rs 1,000
class SavingsAccount : public Account {
public:
    using Account::Account;

    static constexpr double ANNUAL_INTEREST = 0.06;
    static constexpr double MIN_BALANCE = 1000.0;

    std::string typeName() const override { return "Savings"; }
    double withdrawLimit() const override;
    void applyMonthEnd() override;
    std::string rulesSummary() const override;
};

#endif

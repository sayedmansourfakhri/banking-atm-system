#ifndef CURRENT_ACCOUNT_H
#define CURRENT_ACCOUNT_H

#include "Account.h"

// Inheritance: a CurrentAccount IS an Account with different rules.
// - No interest
// - Overdraft allowed down to -Rs 10,000
// - Rs 100 monthly maintenance fee when the balance is below Rs 5,000
class CurrentAccount : public Account {
public:
    using Account::Account;

    static constexpr double OVERDRAFT_LIMIT = 10000.0;
    static constexpr double FEE_THRESHOLD = 5000.0;
    static constexpr double MONTHLY_FEE = 100.0;

    std::string typeName() const override { return "Current"; }
    double withdrawLimit() const override;
    void applyMonthEnd() override;
    std::string rulesSummary() const override;
};

#endif

#ifndef BANK_H
#define BANK_H

#include <map>
#include <memory>
#include <string>
#include "Account.h"

enum class AccountType { Savings, Current };

enum class LoginResult { Success, NotFound, WrongPin, Locked };

// The Bank owns every account and saves them to text files so data
// survives when the program closes.
class Bank {
public:
    explicit Bank(std::string dataFolder = "data");

    Account& openAccount(AccountType type, const std::string& name, const std::string& pin, double deposit);
    LoginResult login(long number, const std::string& pin, Account*& out);
    bool transfer(Account& from, long toNumber, double amount, std::string& error);

    Account* find(long number);
    bool closeAccount(long number);
    void applyMonthEnd();

    const std::map<long, std::unique_ptr<Account>>& all() const { return accounts; }
    double totalDeposits() const;

    bool load();
    bool save() const;

private:
    std::map<long, std::unique_ptr<Account>> accounts;  // sorted by account number
    long nextNumber = 100001;
    std::string folder;

    std::string accountsFile() const { return folder + "/accounts.txt"; }
    std::string historyFile() const { return folder + "/transactions.txt"; }
    static std::unique_ptr<Account> make(AccountType type, long number, const std::string& name,
                                         const std::string& pin, double balance);
};

#endif

#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include <vector>
#include "Transaction.h"

// Abstract base class for all account types.
// Encapsulation: balance, PIN and history are private and can only change
// through deposit(), withdraw() and the other member functions.
class Account {
public:
    Account(long accNumber, std::string name, const std::string& pin, double openingBalance);
    virtual ~Account() = default;

    // ----- Polymorphic behaviour (each account type decides its own rules) -----
    virtual std::string typeName() const = 0;             // "Savings" or "Current"
    virtual double withdrawLimit() const = 0;             // how much can be taken out right now
    virtual void applyMonthEnd() = 0;                     // interest or maintenance fee
    virtual std::string rulesSummary() const = 0;         // shown to the customer

    // ----- Common operations -----
    bool deposit(double amount, const std::string& note = "Cash deposit");
    bool withdraw(double amount, const std::string& note = "Cash withdrawal");

    bool verifyPin(const std::string& pin) const;
    bool changePin(const std::string& oldPin, const std::string& newPin);

    // Wrong-PIN protection: 3 failed attempts lock the account
    void recordFailedLogin();
    void resetFailedLogins() { failedLogins = 0; }
    bool isLocked() const { return locked; }
    void unlock() { locked = false; failedLogins = 0; }
    int attemptsLeft() const { return MAX_ATTEMPTS - failedLogins; }

    // ----- Getters -----
    long getNumber() const { return number; }
    const std::string& getHolderName() const { return holderName; }
    double getBalance() const { return balance; }
    const std::vector<Transaction>& getHistory() const { return history; }

    // ----- File storage -----
    std::string serialize() const;
    void restoreState(const std::string& storedPinHash, double storedBalance, bool storedLock);
    void addLoadedTransaction(const Transaction& t) { history.push_back(t); }

    static std::string hashPin(const std::string& pin, long accountNumber);

    static constexpr int MAX_ATTEMPTS = 3;

protected:
    // Derived classes use these to post interest/fees.
    void addToBalance(double amount, const std::string& type, const std::string& note);

private:
    long number;
    std::string holderName;
    std::string pinHash;
    double balance;
    int failedLogins = 0;
    bool locked = false;
    std::vector<Transaction> history;
};

#endif

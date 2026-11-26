#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <string>

// One entry in an account's history (deposit, withdrawal, transfer, interest, fee).
class Transaction {
public:
    Transaction() = default;
    Transaction(std::string txType, double txAmount, double txBalanceAfter, std::string txNote);

    const std::string& getType() const { return type; }
    double getAmount() const { return amount; }
    double getBalanceAfter() const { return balanceAfter; }
    const std::string& getTimestamp() const { return timestamp; }
    const std::string& getNote() const { return note; }

    // Save/load as one line of text: type|amount|balanceAfter|timestamp|note
    std::string serialize() const;
    static bool deserialize(const std::string& line, Transaction& out);

private:
    std::string type;
    double amount = 0.0;
    double balanceAfter = 0.0;
    std::string timestamp;
    std::string note;

    static std::string now();
};

#endif

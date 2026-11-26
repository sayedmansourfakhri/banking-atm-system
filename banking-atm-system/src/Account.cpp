#include "Account.h"

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

namespace {
    // Money is rounded to 2 decimal places after every change,
    // so floating-point errors never build up.
    double round2(double x) { return std::round(x * 100.0) / 100.0; }
    constexpr double EPS = 0.005;
}

Account::Account(long accNumber, std::string name, const std::string& pin, double openingBalance)
    : number(accNumber), holderName(std::move(name)),
      pinHash(hashPin(pin, accNumber)), balance(round2(openingBalance)) {
    if (balance > 0) history.emplace_back("OPEN", balance, balance, "Opening deposit");
}

// FNV-1a hash with the account number as salt.
// The PIN is never stored as plain text in the data file.
std::string Account::hashPin(const std::string& pin, long accountNumber) {
    std::uint64_t h = 14695981039346656037ULL;
    const std::string input = std::to_string(accountNumber) + ":" + pin + ":mf-bank";
    for (unsigned char c : input) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << std::setw(16) << std::setfill('0') << h;
    return out.str();
}

bool Account::deposit(double amount, const std::string& note) {
    amount = round2(amount);
    if (amount <= 0) return false;
    balance = round2(balance + amount);
    history.emplace_back("DEPOSIT", amount, balance, note);
    return true;
}

bool Account::withdraw(double amount, const std::string& note) {
    amount = round2(amount);
    if (amount <= 0 || amount > withdrawLimit() + EPS) return false;
    balance = round2(balance - amount);
    history.emplace_back("WITHDRAW", amount, balance, note);
    return true;
}

void Account::addToBalance(double amount, const std::string& type, const std::string& note) {
    amount = round2(amount);
    if (std::fabs(amount) < EPS) return;
    balance = round2(balance + amount);
    history.emplace_back(type, std::fabs(amount), balance, note);
}

bool Account::verifyPin(const std::string& pin) const {
    return hashPin(pin, number) == pinHash;
}

bool Account::changePin(const std::string& oldPin, const std::string& newPin) {
    if (!verifyPin(oldPin)) return false;
    pinHash = hashPin(newPin, number);
    return true;
}

void Account::recordFailedLogin() {
    if (++failedLogins >= MAX_ATTEMPTS) locked = true;
}

std::string Account::serialize() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << typeName() << '|' << number << '|' << holderName << '|' << pinHash << '|'
        << balance << '|' << (locked ? 1 : 0);
    return out.str();
}

void Account::restoreState(const std::string& storedPinHash, double storedBalance, bool storedLock) {
    pinHash = storedPinHash;
    balance = round2(storedBalance);
    locked = storedLock;
    failedLogins = storedLock ? MAX_ATTEMPTS : 0;
    history.clear();
}

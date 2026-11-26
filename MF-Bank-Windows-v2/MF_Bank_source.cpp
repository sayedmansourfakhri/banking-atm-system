// =============================================================
//  MF Bank - Bank & ATM Management System  (single-file version)
//  Author : Mansour Fakhri, BS Computer Science, Bahria University
//
//  HOW TO RUN
//   - Dev-C++ / Code::Blocks : open this file and press F11 (Compile & Run)
//       Old Dev-C++ 5.11 only: first go to Tools > Compiler Options, tick
//       "Add the following commands when calling the compiler", type
//       -std=c++11 in the box, click OK. (Needed once.)
//   - Any online C++ compiler: paste the whole file and click Run
//   - Command line           : g++ -std=c++11 MF_Bank.cpp -o MF_Bank
//
//  Data is saved in mfbank_accounts.txt and mfbank_transactions.txt
//  next to the program. Admin password: admin123
//  (The multi-file version of this project is on GitHub.)
// =============================================================
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// ===================== Utils.h =====================
// Small helpers for safe console input and nice output.
namespace utils {
    std::string readLine(const std::string& prompt);
    int readInt(const std::string& prompt, int min, int max);
    long readLong(const std::string& prompt);
    double readAmount(const std::string& prompt);
    std::string readPin(const std::string& prompt);
    std::string readName(const std::string& prompt);
    bool confirm(const std::string& question);

    std::string money(double amount);                       // "Rs 12,500.00"
    std::vector<std::string> split(const std::string& s, char delim);
    void line(char c = '-', int width = 60);
    void title(const std::string& text);
    void pause();
}

// ===================== Transaction.h =====================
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

// ===================== Account.h =====================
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

// ===================== SavingsAccount.h =====================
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

// ===================== CurrentAccount.h =====================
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

// ===================== Bank.h =====================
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

    std::string accountsFile() const { return folder + "accounts.txt"; }
    std::string historyFile() const { return folder + "transactions.txt"; }
    static std::unique_ptr<Account> make(AccountType type, long number, const std::string& name,
                                         const std::string& pin, double balance);
};

// Definitions of static constants (needed by C++11/C++14 compilers)
constexpr int Account::MAX_ATTEMPTS;
constexpr double SavingsAccount::ANNUAL_INTEREST;
constexpr double SavingsAccount::MIN_BALANCE;
constexpr double CurrentAccount::OVERDRAFT_LIMIT;
constexpr double CurrentAccount::FEE_THRESHOLD;
constexpr double CurrentAccount::MONTHLY_FEE;

// ===================== Utils.cpp =====================
namespace utils {

namespace {
    std::string trim(const std::string& s) {
        std::size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        std::size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    bool allDigits(const std::string& s) {
        if (s.empty()) return false;
        for (unsigned char c : s) if (!std::isdigit(c)) return false;
        return true;
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) {
        // Input closed (Ctrl+Z / Ctrl+D). All data is already saved after every change.
        std::cout << "\n\nInput closed. Goodbye!\n";
        std::exit(0);
    }
    return trim(s);
}

int readInt(const std::string& prompt, int min, int max) {
    while (true) {
        std::string s = readLine(prompt);
        if (allDigits(s) && s.size() <= 9) {
            int v = std::stoi(s);
            if (v >= min && v <= max) return v;
        }
        std::cout << "  Please enter a number from " << min << " to " << max << ".\n";
    }
}

long readLong(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt);
        if (allDigits(s) && s.size() <= 9) return std::stol(s);
        std::cout << "  Please enter digits only.\n";
    }
}

double readAmount(const std::string& prompt) {
    const double MAX_AMOUNT = 10000000.0;  // Rs 1 crore per transaction
    while (true) {
        std::string s = readLine(prompt);
        // Accept numbers like 500, 1500.5, 1500.75 (max 2 decimals). No signs, letters or commas.
        std::size_t dot = s.find('.');
        std::string whole = s.substr(0, dot);
        std::string frac = dot == std::string::npos ? "" : s.substr(dot + 1);
        bool ok = allDigits(whole) && whole.size() <= 9 &&
                  (dot == std::string::npos || (allDigits(frac) && frac.size() <= 2));
        if (ok) {
            double v = std::stod(s);
            if (v > 0 && v <= MAX_AMOUNT) return std::round(v * 100.0) / 100.0;
        }
        std::cout << "  Enter a positive amount up to " << money(MAX_AMOUNT) << " (max 2 decimals, e.g. 2500 or 2500.50).\n";
    }
}

std::string readPin(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt);
        if (s.size() == 4 && allDigits(s)) return s;
        std::cout << "  PIN must be exactly 4 digits.\n";
    }
}

std::string readName(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt);
        bool ok = s.size() >= 3 && s.size() <= 40;
        for (unsigned char c : s) {
            if (!(std::isalpha(c) || c == ' ' || c == '.' || c == '-')) { ok = false; break; }
        }
        if (ok) return s;
        std::cout << "  Name must be 3-40 letters (spaces, '.' and '-' allowed).\n";
    }
}

bool confirm(const std::string& question) {
    while (true) {
        std::string s = readLine(question + " (y/n): ");
        if (s == "y" || s == "Y") return true;
        if (s == "n" || s == "N") return false;
        std::cout << "  Please type y or n.\n";
    }
}

std::string money(double amount) {
    long long cents = std::llround(std::fabs(amount) * 100.0);
    bool negative = amount < 0 && cents > 0;  // never print "-Rs 0.00"
    std::string whole = std::to_string(cents / 100);
    for (int i = static_cast<int>(whole.size()) - 3; i > 0; i -= 3) whole.insert(static_cast<std::size_t>(i), ",");
    std::ostringstream out;
    out << (negative ? "-Rs " : "Rs ") << whole << '.' << std::setw(2) << std::setfill('0') << (cents % 100);
    return out.str();
}

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : s) {
        if (c == delim) { parts.push_back(cur); cur.clear(); }
        else cur += c;
    }
    parts.push_back(cur);
    return parts;
}

void line(char c, int width) { std::cout << std::string(static_cast<std::size_t>(width), c) << '\n'; }

void title(const std::string& text) {
    std::cout << '\n';
    line('=');
    std::cout << "  " << text << '\n';
    line('=');
}

void pause() { readLine("\nPress Enter to continue..."); }

}  // namespace utils

// ===================== Transaction.cpp =====================
Transaction::Transaction(std::string txType, double txAmount, double txBalanceAfter, std::string txNote)
    : type(std::move(txType)), amount(txAmount), balanceAfter(txBalanceAfter),
      timestamp(now()), note(std::move(txNote)) {}

std::string Transaction::now() {
    std::time_t t = std::time(nullptr);
    std::tm* local = std::localtime(&t);
    char buf[32] = "unknown";
    if (local) std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", local);
    return buf;
}

std::string Transaction::serialize() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << type << '|' << amount << '|' << balanceAfter << '|' << timestamp << '|' << note;
    return out.str();
}

bool Transaction::deserialize(const std::string& line, Transaction& out) {
    std::vector<std::string> parts = utils::split(line, '|');
    if (parts.size() != 5) return false;
    try {
        out.type = parts[0];
        out.amount = std::stod(parts[1]);
        out.balanceAfter = std::stod(parts[2]);
        out.timestamp = parts[3];
        out.note = parts[4];
    } catch (...) {
        return false;
    }
    return true;
}

// ===================== Account.cpp =====================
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

// ===================== SavingsAccount.cpp =====================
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

// ===================== CurrentAccount.cpp =====================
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

// ===================== Bank.cpp =====================
Bank::Bank(std::string dataFolder) : folder(std::move(dataFolder)) {}

std::unique_ptr<Account> Bank::make(AccountType type, long number, const std::string& name,
                                    const std::string& pin, double balance) {
    if (type == AccountType::Savings) return std::unique_ptr<Account>(new SavingsAccount(number, name, pin, balance));
    return std::unique_ptr<Account>(new CurrentAccount(number, name, pin, balance));
}

Account& Bank::openAccount(AccountType type, const std::string& name, const std::string& pin, double deposit) {
    long number = nextNumber++;
    accounts[number] = make(type, number, name, pin, deposit);
    save();
    return *accounts[number];
}

Account* Bank::find(long number) {
    auto it = accounts.find(number);
    return it == accounts.end() ? nullptr : it->second.get();
}

LoginResult Bank::login(long number, const std::string& pin, Account*& out) {
    out = find(number);
    if (!out) return LoginResult::NotFound;
    if (out->isLocked()) return LoginResult::Locked;
    if (!out->verifyPin(pin)) {
        out->recordFailedLogin();
        save();
        return out->isLocked() ? LoginResult::Locked : LoginResult::WrongPin;
    }
    out->resetFailedLogins();
    return LoginResult::Success;
}

bool Bank::transfer(Account& from, long toNumber, double amount, std::string& error) {
    if (amount <= 0) { error = "Amount must be greater than zero."; return false; }
    if (toNumber == from.getNumber()) { error = "You cannot transfer to your own account."; return false; }
    Account* to = find(toNumber);
    if (!to) { error = "Receiving account " + std::to_string(toNumber) + " does not exist."; return false; }
    if (amount > from.withdrawLimit() + 0.005) {
        error = "Insufficient funds. You can transfer up to " + utils::money(from.withdrawLimit()) + ".";
        return false;
    }
    // Both steps succeed together: the limit was checked above.
    from.withdraw(amount, "Transfer to " + std::to_string(toNumber) + " (" + to->getHolderName() + ")");
    to->deposit(amount, "Transfer from " + std::to_string(from.getNumber()) + " (" + from.getHolderName() + ")");
    save();
    return true;
}

bool Bank::closeAccount(long number) {
    bool removed = accounts.erase(number) > 0;
    if (removed) save();
    return removed;
}

void Bank::applyMonthEnd() {
    for (auto& entry : accounts) entry.second->applyMonthEnd();  // polymorphic call
    save();
}

double Bank::totalDeposits() const {
    double total = 0;
    for (const auto& entry : accounts) total += entry.second->getBalance();
    return total;
}

// ------------------------------------------------------------------
// File storage
//   data/accounts.txt      first line: NEXT|<next account number>
//                          then: Type|Number|Name|PinHash|Balance|Locked
//   data/transactions.txt  Number|Type|Amount|BalanceAfter|Time|Note
// ------------------------------------------------------------------
bool Bank::save() const {

    std::ofstream acc(accountsFile(), std::ios::trunc);
    std::ofstream his(historyFile(), std::ios::trunc);
    if (!acc || !his) return false;

    acc << "NEXT|" << nextNumber << '\n';
    for (const auto& entry : accounts) {
        const Account& a = *entry.second;
        acc << a.serialize() << '\n';
        for (const Transaction& t : a.getHistory()) his << a.getNumber() << '|' << t.serialize() << '\n';
    }
    return static_cast<bool>(acc) && static_cast<bool>(his);
}

bool Bank::load() {
    std::ifstream acc(accountsFile());
    if (!acc) return false;  // first run: no data yet

    accounts.clear();
    std::string line;
    while (std::getline(acc, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // files edited on Windows
        std::vector<std::string> p = utils::split(line, '|');
        try {
            if (p.size() == 2 && p[0] == "NEXT") {
                nextNumber = std::stol(p[1]);
            } else if (p.size() == 6 && (p[0] == "Savings" || p[0] == "Current")) {
                AccountType type = p[0] == "Savings" ? AccountType::Savings : AccountType::Current;
                long number = std::stol(p[1]);
                auto a = make(type, number, p[2], "", 0);
                a->restoreState(p[3], std::stod(p[4]), p[5] == "1");
                if (number >= nextNumber) nextNumber = number + 1;
                accounts[number] = std::move(a);
            }
        } catch (...) {
            // skip a damaged line instead of crashing
        }
    }

    std::ifstream his(historyFile());
    while (his && std::getline(his, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::size_t bar = line.find('|');
        if (bar == std::string::npos) continue;
        try {
            Account* a = find(std::stol(line.substr(0, bar)));
            Transaction t;
            if (a && Transaction::deserialize(line.substr(bar + 1), t)) a->addLoadedTransaction(t);
        } catch (...) {
        }
    }
    return true;
}

// ===================== main.cpp =====================
// =============================================================
//  MF Bank - Bank & ATM Management System
//  Author : Mansour Fakhri (BS Computer Science, Bahria University)
//  Shows  : classes, encapsulation, inheritance, polymorphism,
//           abstract classes, smart pointers, STL and file handling
// =============================================================

using utils::money;

namespace {

// Change this before using the program for real.
const std::string ADMIN_PASSWORD = "admin123";
constexpr double MIN_OPEN_SAVINGS = 1000.0;
constexpr double MIN_OPEN_CURRENT = 500.0;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

void printAccountRow(const Account& a) {
    std::cout << std::left << std::setw(9) << a.getNumber()
              << std::setw(22) << a.getHolderName().substr(0, 21)
              << std::setw(9) << a.typeName()
              << std::right << std::setw(18) << money(a.getBalance())
              << (a.isLocked() ? "   LOCKED" : "") << '\n';
}

void printTableHeader() {
    std::cout << std::left << std::setw(9) << "Acc No" << std::setw(22) << "Name" << std::setw(9) << "Type"
              << std::right << std::setw(18) << "Balance" << '\n';
    utils::line();
}

// ---------------------------------------------------------------- open account
void openAccountFlow(Bank& bank) {
    utils::title("OPEN A NEW ACCOUNT");
    std::cout << "  1. Savings account  (6% yearly interest, min balance Rs 1,000)\n"
              << "  2. Current account  (overdraft up to Rs 10,000, no interest)\n"
              << "  0. Cancel\n";
    int choice = utils::readInt("Choose: ", 0, 2);
    if (choice == 0) return;

    AccountType type = choice == 1 ? AccountType::Savings : AccountType::Current;
    double minDeposit = type == AccountType::Savings ? MIN_OPEN_SAVINGS : MIN_OPEN_CURRENT;

    std::string name = utils::readName("Full name: ");

    std::string pin;
    while (true) {
        pin = utils::readPin("Choose a 4-digit PIN: ");
        if (utils::readPin("Confirm PIN: ") == pin) break;
        std::cout << "  PINs do not match. Try again.\n";
    }

    double deposit;
    while (true) {
        deposit = utils::readAmount("Opening deposit (minimum " + money(minDeposit) + "): ");
        if (deposit >= minDeposit) break;
        std::cout << "  Opening deposit must be at least " << money(minDeposit) << ".\n";
    }

    Account& acc = bank.openAccount(type, name, pin, deposit);
    std::cout << "\n  Account opened successfully!\n"
              << "  Account number : " << acc.getNumber() << "   <-- keep this safe\n"
              << "  Type           : " << acc.typeName() << '\n'
              << "  Balance        : " << money(acc.getBalance()) << '\n';
    utils::pause();
}

// ---------------------------------------------------------------- customer (ATM)
void customerSession(Bank& bank, Account& acc) {
    while (true) {
        utils::title("WELCOME, " + acc.getHolderName() + "  (Acc " + std::to_string(acc.getNumber()) + ")");
        std::cout << "  1. Check balance\n  2. Deposit\n  3. Withdraw\n  4. Transfer money\n"
                  << "  5. Mini statement\n  6. Change PIN\n  7. Account details\n  0. Logout\n";
        int choice = utils::readInt("Choose: ", 0, 7);

        switch (choice) {
        case 0:
            std::cout << "  Logged out. Thank you for banking with MF Bank.\n";
            return;

        case 1:
            std::cout << "\n  Current balance : " << money(acc.getBalance())
                      << "\n  Available       : " << money(acc.withdrawLimit()) << '\n';
            break;

        case 2: {
            double amount = utils::readAmount("Amount to deposit: ");
            acc.deposit(amount);
            bank.save();
            std::cout << "  Deposited " << money(amount) << ". New balance: " << money(acc.getBalance()) << '\n';
            break;
        }

        case 3: {
            std::cout << "  You can withdraw up to " << money(acc.withdrawLimit()) << ".\n";
            double amount = utils::readAmount("Amount to withdraw: ");
            if (acc.withdraw(amount)) {
                bank.save();
                std::cout << "  Please collect " << money(amount) << ". New balance: " << money(acc.getBalance()) << '\n';
            } else {
                std::cout << "  Withdrawal declined: amount is more than your available " << money(acc.withdrawLimit()) << ".\n";
            }
            break;
        }

        case 4: {
            long to = utils::readLong("Receiver's account number: ");
            Account* receiver = bank.find(to);
            if (!receiver) { std::cout << "  No account found with number " << to << ".\n"; break; }
            if (receiver == &acc) { std::cout << "  You cannot transfer to your own account.\n"; break; }
            std::cout << "  Receiver: " << receiver->getHolderName() << '\n';
            double amount = utils::readAmount("Amount to transfer: ");
            if (amount > acc.withdrawLimit() + 0.005) {
                std::cout << "  Insufficient funds. You can transfer up to " << money(acc.withdrawLimit()) << ".\n";
                break;
            }
            if (!utils::confirm("  Send " + money(amount) + " to " + receiver->getHolderName() + "?")) {
                std::cout << "  Transfer cancelled.\n";
                break;
            }
            std::string error;
            if (bank.transfer(acc, to, amount, error))
                std::cout << "  Transfer successful. New balance: " << money(acc.getBalance()) << '\n';
            else
                std::cout << "  Transfer failed: " << error << '\n';
            break;
        }

        case 5: {
            const auto& h = acc.getHistory();
            std::cout << "\n  Last " << std::min<std::size_t>(10, h.size()) << " transactions\n";
            utils::line();
            if (h.empty()) std::cout << "  No transactions yet.\n";
            std::size_t start = h.size() > 10 ? h.size() - 10 : 0;
            for (std::size_t i = start; i < h.size(); ++i) {
                const Transaction& t = h[i];
                bool out = t.getType() == "WITHDRAW" || t.getType() == "FEE";
                std::cout << "  " << t.getTimestamp() << "  " << std::left << std::setw(9) << t.getType()
                          << std::right << std::setw(16) << ((out ? "-" : "+") + money(t.getAmount()))
                          << "  bal " << money(t.getBalanceAfter()) << "\n     " << t.getNote() << '\n';
            }
            utils::line();
            std::cout << "  Current balance: " << money(acc.getBalance()) << '\n';
            break;
        }

        case 6: {
            std::string oldPin = utils::readPin("Current PIN: ");
            if (!acc.verifyPin(oldPin)) { std::cout << "  Incorrect current PIN.\n"; break; }
            std::string newPin = utils::readPin("New 4-digit PIN: ");
            if (newPin == oldPin) { std::cout << "  New PIN must be different from the old one.\n"; break; }
            if (utils::readPin("Confirm new PIN: ") != newPin) { std::cout << "  PINs do not match. PIN not changed.\n"; break; }
            acc.changePin(oldPin, newPin);
            bank.save();
            std::cout << "  PIN changed successfully.\n";
            break;
        }

        case 7:
            std::cout << "\n  Account number : " << acc.getNumber()
                      << "\n  Holder         : " << acc.getHolderName()
                      << "\n  Type           : " << acc.typeName()
                      << "\n  Balance        : " << money(acc.getBalance())
                      << "\n  Rules          : " << acc.rulesSummary() << '\n';
            break;
        }
        utils::pause();
    }
}

void loginFlow(Bank& bank) {
    utils::title("CUSTOMER LOGIN (ATM)");
    long number = utils::readLong("Account number: ");
    std::string pin = utils::readPin("PIN: ");

    Account* acc = nullptr;
    switch (bank.login(number, pin, acc)) {
    case LoginResult::Success:
        customerSession(bank, *acc);
        return;
    case LoginResult::NotFound:
        std::cout << "  No account found with that number.\n";
        break;
    case LoginResult::WrongPin:
        std::cout << "  Wrong PIN. " << acc->attemptsLeft() << " attempt(s) left before the account is locked.\n";
        break;
    case LoginResult::Locked:
        std::cout << "  This account is LOCKED after 3 wrong PINs. Please contact the bank (admin) to unlock it.\n";
        break;
    }
    utils::pause();
}

// ---------------------------------------------------------------- admin
void adminPanel(Bank& bank) {
    utils::title("ADMIN LOGIN");
    bool ok = false;
    for (int attempt = 1; attempt <= 3 && !ok; ++attempt) {
        ok = utils::readLine("Admin password: ") == ADMIN_PASSWORD;
        if (!ok) std::cout << "  Wrong password (" << 3 - attempt << " attempt(s) left).\n";
    }
    if (!ok) { utils::pause(); return; }

    while (true) {
        utils::title("ADMIN PANEL");
        std::cout << "  1. List all accounts\n  2. Search accounts\n  3. Unlock an account\n"
                  << "  4. Close an account\n  5. Run month-end (interest & fees)\n  6. Bank summary\n  0. Back\n";
        int choice = utils::readInt("Choose: ", 0, 6);
        if (choice == 0) return;

        switch (choice) {
        case 1:
            std::cout << '\n';
            if (bank.all().empty()) { std::cout << "  No accounts yet.\n"; break; }
            printTableHeader();
            for (const auto& entry : bank.all()) printAccountRow(*entry.second);
            break;

        case 2: {
            std::string q = lower(utils::readLine("Account number or part of a name: "));
            if (q.empty()) { std::cout << "  Search text cannot be empty.\n"; break; }
            int found = 0;
            for (const auto& entry : bank.all()) {
                const Account& a = *entry.second;
                if (std::to_string(a.getNumber()) == q || lower(a.getHolderName()).find(q) != std::string::npos) {
                    if (found++ == 0) { std::cout << '\n'; printTableHeader(); }
                    printAccountRow(a);
                }
            }
            if (found == 0) std::cout << "  No matching accounts.\n";
            break;
        }

        case 3: {
            Account* a = bank.find(utils::readLong("Account number to unlock: "));
            if (!a) std::cout << "  Account not found.\n";
            else if (!a->isLocked()) std::cout << "  That account is not locked.\n";
            else { a->unlock(); bank.save(); std::cout << "  Account " << a->getNumber() << " unlocked.\n"; }
            break;
        }

        case 4: {
            long number = utils::readLong("Account number to close: ");
            Account* a = bank.find(number);
            if (!a) { std::cout << "  Account not found.\n"; break; }
            if (a->getBalance() < 0) {
                std::cout << "  Cannot close: the customer owes " << money(-a->getBalance()) << " (overdraft).\n";
                break;
            }
            std::cout << "  " << a->getHolderName() << " - balance " << money(a->getBalance()) << '\n';
            if (!utils::confirm("  Close this account and pay out the balance in cash?")) {
                std::cout << "  Cancelled.\n";
                break;
            }
            double payout = a->getBalance();
            bank.closeAccount(number);
            std::cout << "  Account " << number << " closed. Cash paid out: " << money(payout) << ".\n";
            break;
        }

        case 5:
            if (utils::confirm("  Add monthly interest to savings and charge fees on current accounts?")) {
                bank.applyMonthEnd();
                std::cout << "  Month-end processing complete.\n";
            }
            break;

        case 6: {
            int savings = 0, current = 0, locked = 0;
            for (const auto& entry : bank.all()) {
                (entry.second->typeName() == "Savings" ? savings : current)++;
                if (entry.second->isLocked()) locked++;
            }
            std::cout << "\n  Total accounts   : " << bank.all().size()
                      << "\n  Savings accounts : " << savings
                      << "\n  Current accounts : " << current
                      << "\n  Locked accounts  : " << locked
                      << "\n  Net balance      : " << money(bank.totalDeposits()) << '\n';
            break;
        }
        }
        utils::pause();
    }
}

}  // namespace

int main() {
    Bank bank("mfbank_");   // creates mfbank_accounts.txt and mfbank_transactions.txt next to the program
    bank.load();

    while (true) {
        utils::title("MF BANK  -  Bank & ATM Management System");
        std::cout << "  1. Open a new account\n  2. Customer login (ATM)\n  3. Admin panel\n  0. Exit\n";
        int choice = utils::readInt("Choose: ", 0, 3);
        if (choice == 0) break;
        if (choice == 1) openAccountFlow(bank);
        else if (choice == 2) loginFlow(bank);
        else adminPanel(bank);
    }

    bank.save();
    std::cout << "\nAll data saved. Goodbye!\n";
    return 0;
}

#include "Bank.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include "CurrentAccount.h"
#include "SavingsAccount.h"
#include "Utils.h"

Bank::Bank(std::string dataFolder) : folder(std::move(dataFolder)) {}

std::unique_ptr<Account> Bank::make(AccountType type, long number, const std::string& name,
                                    const std::string& pin, double balance) {
    if (type == AccountType::Savings) return std::make_unique<SavingsAccount>(number, name, pin, balance);
    return std::make_unique<CurrentAccount>(number, name, pin, balance);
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
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);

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

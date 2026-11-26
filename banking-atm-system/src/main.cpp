// =============================================================
//  MF Bank - Bank & ATM Management System
//  Author : Mansour Fakhri (BS Computer Science, Bahria University)
//  Shows  : classes, encapsulation, inheritance, polymorphism,
//           abstract classes, smart pointers, STL and file handling
// =============================================================
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include "Bank.h"
#include "Utils.h"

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
    Bank bank("data");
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

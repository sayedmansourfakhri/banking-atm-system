# MF Bank – Bank & ATM Management System (C++)

A console banking system written in modern C++17. Customers can open Savings or Current accounts, log in with a PIN like at an ATM, deposit, withdraw, transfer money and view statements. Bank staff get an admin panel. All data is saved to files, so nothing is lost when the program closes.

Built as an Object-Oriented Programming project at **Bahria University Islamabad** by **Mansour Fakhri**.

![ATM session](banking-atm-system/screenshots/02_atm_withdraw.jpg)

## Screenshots

| Open an account | Transfer & mini statement |
|---|---|
| ![Open account](banking-atm-system/screenshots/01_open_account.jpg) | ![Transfer and statement](banking-atm-system/screenshots/03_transfer_statement.jpg) |
| **Admin panel** | **3 wrong PINs lock the account** |
| ![Admin panel](banking-atm-system/screenshots/04_admin_panel.jpg) | ![Security lockout](banking-atm-system/screenshots/05_security_lockout.jpg) |

## Features

**Customers (ATM)**
- Open a **Savings** or **Current** account with a 4-digit PIN (entered twice to confirm)
- Log in with account number + PIN; **3 wrong PINs lock the account**
- Check balance and available amount
- Deposit and withdraw, with each account type's own limits
- Transfer money to another account, with the receiver's name shown and a confirmation step
- Mini statement of the last 10 transactions with date, time and running balance
- Change PIN

**Admin panel** (password: `admin123`; change `ADMIN_PASSWORD` in `banking-atm-system/src/main.cpp`)
- List and search accounts by number or name
- Unlock locked accounts
- Close accounts (refused if the customer owes an overdraft)
- Run month-end: adds interest to Savings and charges fees on Current accounts
- Bank summary: account counts, locked accounts, net balance

**Account rules**

| | Savings | Current |
|---|---|---|
| Minimum opening deposit | Rs 1,000 | Rs 500 |
| Interest | 6% per year, paid monthly | none |
| Withdraw limit | must keep Rs 1,000 minimum | overdraft down to −Rs 10,000 |
| Monthly fee | none | Rs 100 if balance is below Rs 5,000 |

## OOP concepts used

| Concept | Where |
|---|---|
| **Classes & objects** | `Account`, `SavingsAccount`, `CurrentAccount`, `Transaction`, `Bank` |
| **Encapsulation** | Balance, PIN and history are `private`; they change only through `deposit()`, `withdraw()`, `changePin()` |
| **Abstraction** | `Account` is an abstract class with pure virtual functions (`typeName`, `withdrawLimit`, `applyMonthEnd`, `rulesSummary`) |
| **Inheritance** | `SavingsAccount` and `CurrentAccount` inherit from `Account` |
| **Polymorphism** | `withdraw()` asks `withdrawLimit()`, which behaves differently per account type; `Bank::applyMonthEnd()` calls `applyMonthEnd()` on every account through a base-class pointer |
| **Smart pointers / RAII** | Accounts are stored as `std::unique_ptr<Account>` in a `std::map`, so there is no manual `delete` and no memory leaks |
| **File handling** | `data/accounts.txt` and `data/transactions.txt`, saved after every change |
| **STL** | `std::map`, `std::vector`, `std::string`, `<filesystem>`, `<algorithm>` |

## Project structure

```
banking-atm-system/        C++ source code (multi-file project)
  include/
    Account.h              abstract base class
    SavingsAccount.h       derived class
    CurrentAccount.h       derived class
    Transaction.h          one history entry
    Bank.h                 manages all accounts + file storage
    Utils.h                safe input + money formatting
  src/
    *.cpp                  implementations
    main.cpp               menus (customer, admin)
  screenshots/             images used in this README
  Makefile, CMakeLists.txt
MF-Bank-Windows-v2/        ready-to-run Windows .exe + single-file version
```

## How to build and run

**Quickest (Windows):** download [`MF-Bank.exe`](MF-Bank-Windows-v2/MF-Bank.exe) (click *Download raw file*), then double-click it. If Windows shows "Windows protected your PC", click *More info* → *Run anyway*. A single-file version of the code is in [`MF_Bank_source.cpp`](MF-Bank-Windows-v2/MF_Bank_source.cpp) and runs in Dev-C++ or any online compiler.

**Build from source:**

Needs a **C++17** compiler (GCC 9+, Clang 10+, or Visual Studio 2019+).

**Windows (MinGW / MSYS2) or Linux / macOS:**
```bash
cd banking-atm-system
g++ -std=c++17 -Iinclude src/*.cpp -o bank
./bank          # on Windows: bank.exe
```
or simply `make run`.

**Visual Studio / CLion:** open the `banking-atm-system` folder; it will detect `CMakeLists.txt` automatically.

> Note: the old Dev-C++ 5.11 compiler (GCC 4.9) is too old for C++17. Use VS Code with MinGW-w64, Code::Blocks 20.03+ or Visual Studio.

## Reliability and testing

- Builds with **zero warnings** under `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`
- Tested with AddressSanitizer and UndefinedBehaviorSanitizer: no memory errors or undefined behaviour
- Every input is validated: letters in amounts, negative numbers, more than 2 decimals, too-long numbers, wrong PIN formats and empty input are all rejected safely
- Money is rounded to 2 decimal places after every operation, so floating-point errors never build up
- Damaged lines in the data files are skipped instead of crashing the program
- Closing the input (Ctrl+Z / Ctrl+D) exits cleanly; data is already saved
- Stress-tested with 60,000 random inputs; every saved balance matched its transaction history

## Security note

PINs are stored **hashed** (FNV-1a with the account number as salt), never as plain text. This is fine for a university project, but a real bank would use a slow password hash such as bcrypt or Argon2, plus encryption and a database.

## Author

**Mansour Fakhri**, BS Computer Science, Bahria University Islamabad
[LinkedIn](https://www.linkedin.com/in/mansourfakhri) · [GitHub](https://github.com/sayedmansourfakhri) · [Portfolio](https://sayedmansourfakhri.github.io)

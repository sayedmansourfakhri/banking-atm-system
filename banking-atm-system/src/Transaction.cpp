#include "Transaction.h"

#include <ctime>
#include <iomanip>
#include <sstream>
#include <utility>
#include <vector>
#include "Utils.h"

Transaction::Transaction(std::string txType, double txAmount, double txBalanceAfter, std::string txNote)
    : type(std::move(txType)), amount(txAmount), balanceAfter(txBalanceAfter),
      timestamp(now()), note(std::move(txNote)) {}

std::string Transaction::now() {
    std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M");
    return out.str();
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

#include "Utils.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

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

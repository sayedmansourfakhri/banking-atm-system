#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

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

#endif

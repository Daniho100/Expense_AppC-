#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <fstream>

namespace util {

inline std::vector<std::string> split_lines(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream iss(s);
    std::string line;
    while (std::getline(iss, line)) out.push_back(line);
    return out;
}

inline bool is_number(const std::string& s) {
    std::istringstream iss(s);
    double d;
    return (iss >> d) && iss.eof();
}

inline std::string trim(const std::string &str) {
    const char* ws = " \t\n\r";
    size_t start = str.find_first_not_of(ws);
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(ws);
    return str.substr(start, end - start + 1);
}

} 

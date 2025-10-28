#pragma once

#include <string>
#include <sstream>
#include <iomanip>

struct Expense {
    int id;
    std::string date; 
    std::string category;
    std::string description;
    double amount;

    Expense() : id(-1), amount(0.0) {}
    Expense(int _id, const std::string& _date, const std::string& _cat,
            const std::string& _desc, double _amt)
        : id(_id), date(_date), category(_cat), description(_desc), amount(_amt) {}

    std::string to_csv() const {
        std::ostringstream oss;
        auto esc = [](const std::string &s){
            std::string r;
            for (char c : s) {
                if (c == '"') r += "\\\"";
                else r += c;
            }
            return r;
        };
        oss << id << "," << date << ",\"" << esc(category)
            << "\",\"" << esc(description) << "\"," << amount;
        return oss.str();
    }
};

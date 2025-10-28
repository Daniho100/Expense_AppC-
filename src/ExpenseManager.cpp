#include "ExpenseManager.hpp"
#include "Utils.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>

ExpenseManager::ExpenseManager() : next_id(1) {}

Expense ExpenseManager::add_expense(const std::string& date,
                                    const std::string& category,
                                    const std::string& description,
                                    double amount) {
    Expense e(next_id++, date, category, description, amount);
    expenses.push_back(e);
    return e;
}

bool ExpenseManager::remove_expense(int id) {
    auto it = std::remove_if(expenses.begin(), expenses.end(),
                             [id](const Expense& e){ return e.id == id; });
    if (it == expenses.end()) return false;
    expenses.erase(it, expenses.end());
    return true;
}

std::vector<Expense> ExpenseManager::list_all() const {
    return expenses;
}

bool ExpenseManager::export_csv(const std::string& path) const {
    std::ofstream ofs(path);
    if (!ofs) return false;
    ofs << "id,date,category,description,amount\n";
    for (const auto& e : expenses)
        ofs << e.to_csv() << "\n";
    return true;
}

bool ExpenseManager::export_json(const std::string& path) const {
    json j = json::array();
    for (const auto& e : expenses) {
        j.push_back({
            {"id", e.id},
            {"date", e.date},
            {"category", e.category},
            {"description", e.description},
            {"amount", e.amount}
        });
    }
    std::ofstream ofs(path);
    if (!ofs) return false;
    ofs << std::setw(2) << j << std::endl;
    return true;
}

bool ExpenseManager::import_csv(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs) return false;
    std::string line;
    if (!std::getline(ifs, line)) return false;

    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string token;
        std::vector<std::string> toks;

        while (std::getline(iss, token, ','))
            toks.push_back(util::trim(token));

        if (toks.size() < 5) continue;
        std::string date = toks[1];
        std::string category = toks[2];
        std::string description = toks[3];
        double amount = 0.0;

        try { amount = std::stod(toks[4]); } catch (...) { continue; }
        add_expense(date, category, description, amount);
    }
    return true;
}

double ExpenseManager::total_amount() const {
    double sum = 0.0;
    for (const auto &e : expenses) sum += e.amount;
    return sum;
}

std::map<std::string, double> ExpenseManager::sum_by_category() const {
    std::map<std::string, double> out;
    for (const auto &e : expenses)
        out[e.category] += e.amount;
    return out;
}

std::map<std::string, double> ExpenseManager::sum_by_month() const {
    std::map<std::string, double> out;
    for (const auto &e : expenses) {
        if (e.date.size() >= 7) {
            std::string ym = e.date.substr(0, 7); 
            out[ym] += e.amount;
        }
    }
    return out;
}

Expense* ExpenseManager::find_by_id(int id) {
    for (auto &e : expenses)
        if (e.id == id)
            return &e;
    return nullptr;
}

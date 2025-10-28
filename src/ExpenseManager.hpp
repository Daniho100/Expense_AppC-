#pragma once

#include "Expense.hpp"
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <numeric>

#include <nlohmann/json.hpp>
using json = nlohmann::json;

class ExpenseManager {
public:
    ExpenseManager();

    // CRUD
    Expense add_expense(const std::string& date,
                        const std::string& category,
                        const std::string& description,
                        double amount);
    bool remove_expense(int id);
    std::vector<Expense> list_all() const;

    bool export_csv(const std::string& path) const;
    bool export_json(const std::string& path) const;
    bool import_csv(const std::string& path);

    // Reports
    double total_amount() const;
    std::map<std::string, double> sum_by_category() const;
    std::map<std::string, double> sum_by_month() const;

    // Utilities
    Expense* find_by_id(int id);

private:
    std::vector<Expense> expenses;
    int next_id;
};

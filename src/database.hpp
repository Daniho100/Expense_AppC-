#pragma once

#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <chrono>
#include <sqlite3.h>

#include "Expense.hpp"

// Database class responsible for all persistence,
// authentication, caching, and report generation.
class Database {
public:
    explicit Database(const std::string& db_path);
    ~Database();

    // --- Lifecycle ---
    bool init();  // Initialize the DB, create tables, prepare statements.

    // --- Authentication ---
    // Returns user_id (>0) on success, -1 on failure.
    int register_user(const std::string& username, const std::string& password);
    int login_user(const std::string& username, const std::string& password);

    // --- Expenses ---
    bool add_expense(int user_id, const Expense& e);
    std::vector<Expense> get_all(int user_id);
    bool remove_expense(int user_id, int expense_id);

    // --- Reports ---
    std::map<std::string, double> monthly_summary(int user_id);
    std::map<std::string, double> category_summary(int user_id);

    // --- Cache ---
    void clear_cache_for_user(int user_id);

private:
    // SQLite connection
    sqlite3* db;
    std::string db_path;
    std::mutex db_mutex;

    // Prepared statements
    sqlite3_stmt* stmt_insert_expense;
    sqlite3_stmt* stmt_select_all;
    sqlite3_stmt* stmt_delete_expense;

    // Caching structures
    struct CachedReport {
        std::map<std::string, double> data;
        std::chrono::steady_clock::time_point expires_at;
    };
    std::mutex cache_mutex;
    std::map<int, CachedReport> monthly_cache;
    std::map<int, CachedReport> category_cache;
    const std::chrono::seconds cache_ttl = std::chrono::seconds(60);

    // --- Internal helpers ---
    void prepare_statements();
    void finalize_statements();

    // --- Auth helpers ---
    bool username_exists(const std::string& username);
    std::string make_password_hash(const std::string& password);
    bool verify_password(const std::string& stored, const std::string& password);
    static std::string to_hex(const unsigned char* data, size_t len);
    static std::vector<unsigned char> from_hex(const std::string& hex);
};

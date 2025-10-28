#include "database.hpp"
#include "Expense.hpp"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <random>
#include <stdexcept>

#include <openssl/evp.h>
#include <openssl/rand.h>

static constexpr int PBKDF2_ITER = 100000;
static constexpr int SALT_LEN = 16;
static constexpr int HASH_LEN = 32;

std::string Database::to_hex(const unsigned char* data, size_t len) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i)
        oss << std::setw(2) << static_cast<int>(data[i]);
    return oss.str();
}

std::vector<unsigned char> Database::from_hex(const std::string& hex) {
    std::vector<unsigned char> out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        std::string byte = hex.substr(i, 2);
        unsigned char val = static_cast<unsigned char>(std::stoul(byte, nullptr, 16));
        out.push_back(val);
    }
    return out;
}

Database::Database(const std::string& path)
    : db(nullptr), db_path(path),
      stmt_insert_expense(nullptr),
      stmt_select_all(nullptr),
      stmt_delete_expense(nullptr) {}

Database::~Database() {
    std::lock_guard<std::mutex> lk(db_mutex);
    finalize_statements();
    if (db) sqlite3_close(db);
}

// -------------------- Initialization --------------------
bool Database::init() {
    std::lock_guard<std::mutex> lk(db_mutex);

    int rc = sqlite3_open(db_path.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "Cannot open database: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    const char* sql_users = R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            password TEXT NOT NULL
        );
    )";

    const char* sql_expenses = R"(
        CREATE TABLE IF NOT EXISTS expenses (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL,
            date TEXT NOT NULL,
            category TEXT NOT NULL,
            description TEXT,
            amount REAL NOT NULL,
            FOREIGN KEY (user_id) REFERENCES users(id)
        );
    )";

    char* err = nullptr;
    if (sqlite3_exec(db, sql_users, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "SQL error (users): " << err << "\n";
        sqlite3_free(err);
        return false;
    }
    if (sqlite3_exec(db, sql_expenses, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "SQL error (expenses): " << err << "\n";
        sqlite3_free(err);
        return false;
    }

    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA journal_mode = WAL;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA synchronous = NORMAL;", nullptr, nullptr, nullptr);

    prepare_statements();
    return true;
}

void Database::prepare_statements() {
    if (!db) return;
    finalize_statements();

    const char* ins_sql = "INSERT INTO expenses (user_id, date, category, description, amount) VALUES (?, ?, ?, ?, ?);";
    sqlite3_prepare_v2(db, ins_sql, -1, &stmt_insert_expense, nullptr);

    const char* sel_sql = "SELECT id, date, category, description, amount FROM expenses WHERE user_id = ? ORDER BY id DESC;";
    sqlite3_prepare_v2(db, sel_sql, -1, &stmt_select_all, nullptr);

    const char* del_sql = "DELETE FROM expenses WHERE id = ? AND user_id = ?;";
    sqlite3_prepare_v2(db, del_sql, -1, &stmt_delete_expense, nullptr);
}

void Database::finalize_statements() {
    if (stmt_insert_expense) { sqlite3_finalize(stmt_insert_expense); stmt_insert_expense = nullptr; }
    if (stmt_select_all) { sqlite3_finalize(stmt_select_all); stmt_select_all = nullptr; }
    if (stmt_delete_expense) { sqlite3_finalize(stmt_delete_expense); stmt_delete_expense = nullptr; }
}

bool Database::username_exists(const std::string& username) {
    const char* sql = "SELECT 1 FROM users WHERE username = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return exists;
}

std::string Database::make_password_hash(const std::string& password) {
    unsigned char salt[SALT_LEN];
    if (!RAND_bytes(salt, SALT_LEN)) {
        std::random_device rd;
        for (int i = 0; i < SALT_LEN; ++i) salt[i] = rd() & 0xFF;
    }

    unsigned char hash[HASH_LEN];
    if (PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                          salt, SALT_LEN, PBKDF2_ITER,
                          EVP_sha256(), HASH_LEN, hash) != 1) {
        throw std::runtime_error("PBKDF2 failure");
    }

    std::ostringstream oss;
    oss << to_hex(salt, SALT_LEN) << ":" << to_hex(hash, HASH_LEN) << ":" << PBKDF2_ITER;
    return oss.str();
}

bool Database::verify_password(const std::string& stored, const std::string& password) {
    size_t p1 = stored.find(':'), p2 = stored.find(':', p1 + 1);
    if (p1 == std::string::npos || p2 == std::string::npos) return false;

    std::string salt_hex = stored.substr(0, p1);
    std::string hash_hex = stored.substr(p1 + 1, p2 - p1 - 1);
    int iter = std::stoi(stored.substr(p2 + 1));

    auto salt = from_hex(salt_hex);
    unsigned char hash[HASH_LEN];
    if (PKCS5_PBKDF2_HMAC(password.c_str(), (int)password.size(),
                          salt.data(), (int)salt.size(), iter,
                          EVP_sha256(), HASH_LEN, hash) != 1)
        return false;

    return to_hex(hash, HASH_LEN) == hash_hex;
}

int Database::register_user(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lk(db_mutex);
    if (!db || username.empty() || password.empty() || username_exists(username))
        return -1;

    std::string hash = make_password_hash(password);
    const char* sql = "INSERT INTO users (username, password) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, hash.c_str(), -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) return -1;

    return (int)sqlite3_last_insert_rowid(db);
}

int Database::login_user(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lk(db_mutex);
    const char* sql = "SELECT id, password FROM users WHERE username = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);

    int user_id = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user_id = sqlite3_column_int(stmt, 0);
        const char* stored = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        if (!verify_password(stored, password)) user_id = -1;
    }
    sqlite3_finalize(stmt);
    return user_id;
}

bool Database::add_expense(int user_id, const Expense& e) {
    std::lock_guard<std::mutex> lk(db_mutex);
    if (!stmt_insert_expense) return false;

    sqlite3_reset(stmt_insert_expense);
    sqlite3_bind_int(stmt_insert_expense, 1, user_id);
    sqlite3_bind_text(stmt_insert_expense, 2, e.date.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt_insert_expense, 3, e.category.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt_insert_expense, 4, e.description.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt_insert_expense, 5, e.amount);

    if (sqlite3_step(stmt_insert_expense) != SQLITE_DONE)
        return false;

    clear_cache_for_user(user_id);
    return true;
}

std::vector<Expense> Database::get_all(int user_id) {
    std::lock_guard<std::mutex> lk(db_mutex);
    std::vector<Expense> result;
    if (!stmt_select_all) return result;

    sqlite3_reset(stmt_select_all);
    sqlite3_bind_int(stmt_select_all, 1, user_id);

    while (sqlite3_step(stmt_select_all) == SQLITE_ROW) {
        Expense e;
        e.id = sqlite3_column_int(stmt_select_all, 0);
        e.date = reinterpret_cast<const char*>(sqlite3_column_text(stmt_select_all, 1));
        e.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt_select_all, 2));
        e.description = reinterpret_cast<const char*>(sqlite3_column_text(stmt_select_all, 3));
        e.amount = sqlite3_column_double(stmt_select_all, 4);
        result.push_back(e);
    }
    return result;
}

bool Database::remove_expense(int user_id, int expense_id) {
    std::lock_guard<std::mutex> lk(db_mutex);
    if (!stmt_delete_expense) return false;

    sqlite3_reset(stmt_delete_expense);
    sqlite3_bind_int(stmt_delete_expense, 1, expense_id);
    sqlite3_bind_int(stmt_delete_expense, 2, user_id);

    if (sqlite3_step(stmt_delete_expense) != SQLITE_DONE)
        return false;

    clear_cache_for_user(user_id);
    return true;
}

void Database::clear_cache_for_user(int user_id) {
    std::lock_guard<std::mutex> clk(cache_mutex);
    monthly_cache.erase(user_id);
    category_cache.erase(user_id);
}

std::map<std::string, double> Database::monthly_summary(int user_id) {
    {
        std::lock_guard<std::mutex> clk(cache_mutex);
        auto it = monthly_cache.find(user_id);
        if (it != monthly_cache.end() && std::chrono::steady_clock::now() < it->second.expires_at)
            return it->second.data;
    }

    std::map<std::string, double> result;
    const char* sql = "SELECT substr(date,1,7) AS month, SUM(amount) FROM expenses WHERE user_id = ? GROUP BY month;";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, user_id);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string month = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        double total = sqlite3_column_double(stmt, 1);
        result[month] = total;
    }
    sqlite3_finalize(stmt);

    std::lock_guard<std::mutex> clk(cache_mutex);
    monthly_cache[user_id] = {result, std::chrono::steady_clock::now() + cache_ttl};
    return result;
}

std::map<std::string, double> Database::category_summary(int user_id) {
    {
        std::lock_guard<std::mutex> clk(cache_mutex);
        auto it = category_cache.find(user_id);
        if (it != category_cache.end() && std::chrono::steady_clock::now() < it->second.expires_at)
            return it->second.data;
    }

    std::map<std::string, double> result;
    const char* sql = "SELECT category, SUM(amount) FROM expenses WHERE user_id = ? GROUP BY category;";
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, user_id);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string cat = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        double total = sqlite3_column_double(stmt, 1);
        result[cat] = total;
    }
    sqlite3_finalize(stmt);

    std::lock_guard<std::mutex> clk(cache_mutex);
    category_cache[user_id] = {result, std::chrono::steady_clock::now() + cache_ttl};
    return result;
}

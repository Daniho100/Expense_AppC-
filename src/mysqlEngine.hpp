#pragma once
#include "IDatabaseEngine.hpp"
#include "connectionPool.hpp"
#include <string>
#include <memory>
#include <mysql/mysql.h>

class MySQLEngine : public IDatabaseEngine {
public:
    MySQLEngine(const std::string& host, int port,
                const std::string& user, const std::string& pass,
                const std::string& dbname);

    ~MySQLEngine();

    bool init() override;
    int register_user(const std::string&, const std::string&) override;
    int login_user(const std::string&, const std::string&) override;
    bool add_expense(int, const Expense&) override;
    std::vector<Expense> get_all(int) override;
    bool remove_expense(int, int) override;
    std::map<std::string,double> monthly_summary(int) override;
    std::map<std::string,double> category_summary(int) override;

private:
    std::string host_;
    int port_;
    std::string user_, pass_, dbname_;

    ConnectionPool<MYSQL> pool_;

    std::shared_ptr<MYSQL> create_connection();
};

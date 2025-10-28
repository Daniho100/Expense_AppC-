#include <iostream>
#include <limits>
#include "database.hpp"
#include "Expense.hpp"

void show_menu() {
    std::cout << "\n=== Expense Tracker Menu ===\n";
    std::cout << "1. Add Expense\n";
    std::cout << "2. List All Expenses\n";
    std::cout << "3. Delete Expense\n";
    std::cout << "4. Monthly Summary\n";
    std::cout << "5. Category Summary\n";
    std::cout << "6. Logout\n";
    std::cout << "7. Exit\n";
    std::cout << "Choose an option: ";
}

int main() {
    Database db("expense.db");

    if (!db.init()) {
        std::cerr << " Database initialization failed!\n";
        return 1;
    }

    std::cout << " Database ready!\n";

    int user_id = -1;
    while (user_id == -1) {
        std::cout << "\n=== Login / Register ===\n";
        std::cout << "1. Login\n2. Register\nChoice: ";
        int choice;
        std::cin >> choice;

        std::string username, password;
        std::cout << "Username: ";
        std::cin >> username;
        std::cout << "Password: ";
        std::cin >> password;

        if (choice == 1) {
            user_id = db.login_user(username, password);
            if (user_id > 0)
                std::cout << " Login successful! (User ID: " << user_id << ")\n";
            else
                std::cout << " Login failed.\n";
        } else if (choice == 2) {
            user_id = db.register_user(username, password);
            if (user_id > 0)
                std::cout << " Registration successful! Logged in.\n";
            else
                std::cout << " Registration failed.\n";
        } else {
            std::cout << "Invalid option.\n";
        }
    }

    bool running = true;
    while (running) {
        show_menu();
        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1: {
                Expense e;
                std::cout << "Enter date (YYYY-MM-DD): ";
                std::cin >> e.date;
                std::cout << "Enter category: ";
                std::cin >> e.category;
                std::cout << "Enter description: ";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::getline(std::cin, e.description);
                std::cout << "Enter amount: ";
                std::cin >> e.amount;

                if (db.add_expense(user_id, e))
                    std::cout << " Expense added!\n";
                else
                    std::cout << " Failed to add expense.\n";
                break;
            }

            case 2: {
                auto all = db.get_all(user_id);
                std::cout << "\n--- All Expenses ---\n";
                for (const auto& exp : all) {
                    std::cout << exp.id << " | " << exp.date << " | " << exp.category
                              << " | " << exp.description << " | $" << exp.amount << "\n";
                }
                if (all.empty()) std::cout << "(No expenses found)\n";
                break;
            }

            case 3: {
                int id;
                std::cout << "Enter expense ID to delete: ";
                std::cin >> id;
                if (db.remove_expense(user_id, id))
                    std::cout << " Expense deleted!\n";
                else
                    std::cout << " Failed to delete expense.\n";
                break;
            }

            case 4: {
                auto summary = db.monthly_summary(user_id);
                std::cout << "\n--- Monthly Summary ---\n";
                for (auto& [month, total] : summary)
                    std::cout << month << ": $" << total << "\n";
                break;
            }

            case 5: {
                auto summary = db.category_summary(user_id);
                std::cout << "\n--- Category Summary ---\n";
                for (auto& [cat, total] : summary)
                    std::cout << cat << ": $" << total << "\n";
                break;
            }

            case 6:
                std::cout << "Logging out...\n";
                user_id = -1;
                main(); 
                return 0;

            case 7:
                std::cout << " Exiting...\n";
                running = false;
                break;

            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }

    return 0;
}

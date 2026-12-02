#include "gui/MainWindow.hpp"
#include "service/FinanceService.hpp"

#include <FL/Fl.H>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <vector>

namespace {

class MemoryCategoryRepository : public ICategoryRepository {
public:
    void add(const Category& category) override {
        categories_.emplace_back(nextId_++, category.name(), category.type());
    }

    std::vector<Category> getAll() const override {
        return categories_;
    }

    std::optional<Category> getById(int id) const override {
        for (const Category& category : categories_) {
            if (category.id() == id) {
                return category;
            }
        }
        return std::nullopt;
    }

    void remove(int id) override {
        const auto position = std::find_if(categories_.begin(), categories_.end(), [id](const Category& category) {
            return category.id() == id;
        });
        if (position == categories_.end()) {
            throw std::runtime_error("Category not found");
        }
        categories_.erase(position);
    }

    std::vector<Category> getByType(TransactionType type) const override {
        std::vector<Category> selected;
        for (const Category& category : categories_) {
            if (category.type() == type) {
                selected.push_back(category);
            }
        }
        return selected;
    }

    const std::vector<Category>& items() const {
        return categories_;
    }

private:
    std::vector<Category> categories_;
    std::int64_t nextId_ = 1;
};

class MemoryTransactionRepository : public ITransactionRepository {
public:
    explicit MemoryTransactionRepository(const MemoryCategoryRepository& categories) : categories_(categories) {}

    void add(const Transaction& transaction) override {
        transactions_.push_back(Transaction(
            nextId_++,
            transaction.amount(),
            transaction.type(),
            transaction.description(),
            transaction.date(),
            transaction.categoryId()));
    }

    std::vector<Transaction> getAll() const override {
        std::vector<Transaction> ordered = transactions_;
        std::sort(ordered.begin(), ordered.end(), [](const Transaction& left, const Transaction& right) {
            if (left.date().year() != right.date().year()) {
                return left.date().year() > right.date().year();
            }
            if (left.date().month() != right.date().month()) {
                return left.date().month() > right.date().month();
            }
            if (left.date().day() != right.date().day()) {
                return left.date().day() > right.date().day();
            }
            return left.id() > right.id();
        });
        return ordered;
    }

    std::optional<Transaction> getById(int id) const override {
        for (const Transaction& transaction : transactions_) {
            if (transaction.id() == id) {
                return transaction;
            }
        }
        return std::nullopt;
    }

    void update(const Transaction& transaction) override {
        for (Transaction& current : transactions_) {
            if (current.id() == transaction.id()) {
                current = transaction;
                return;
            }
        }
        throw std::runtime_error("Transaction not found");
    }

    void remove(int id) override {
        const auto position = std::find_if(transactions_.begin(), transactions_.end(), [id](const Transaction& transaction) {
            return transaction.id() == id;
        });
        if (position == transactions_.end()) {
            throw std::runtime_error("Transaction not found");
        }
        transactions_.erase(position);
    }

    Statistics getMonthlyStatistics(int year, int month) const override {
        std::int64_t income = 0;
        std::int64_t expense = 0;
        std::vector<CategoryExpense> expenses;
        for (const Transaction& transaction : transactions_) {
            if (transaction.date().year() != year || transaction.date().month() != month) {
                continue;
            }
            if (transaction.type() == TransactionType::Income) {
                income += transaction.amount();
                continue;
            }
            expense += transaction.amount();
            bool found = false;
            for (const CategoryExpense& item : expenses) {
                if (item.categoryId() == transaction.categoryId()) {
                    found = true;
                    break;
                }
            }
            if (found) {
                continue;
            }
            std::int64_t total = 0;
            for (const Transaction& other : transactions_) {
                if (other.type() == TransactionType::Expense && other.categoryId() == transaction.categoryId() && other.date().year() == year && other.date().month() == month) {
                    total += other.amount();
                }
            }
            std::string name = "Category";
            for (const Category& category : categories_.items()) {
                if (category.id() == transaction.categoryId()) {
                    name = category.name();
                    break;
                }
            }
            expenses.emplace_back(transaction.categoryId(), std::move(name), total);
        }
        return Statistics(income, expense, std::move(expenses));
    }

    std::int64_t getBalance() const override {
        std::int64_t income = 0;
        std::int64_t expense = 0;
        for (const Transaction& transaction : transactions_) {
            if (transaction.type() == TransactionType::Income) {
                income += transaction.amount();
            } else {
                expense += transaction.amount();
            }
        }
        return income - expense;
    }

private:
    const MemoryCategoryRepository& categories_;
    std::vector<Transaction> transactions_;
    std::int64_t nextId_ = 1;
};

}

int main(int argc, char** argv) {
    MemoryCategoryRepository categories;
    MemoryTransactionRepository transactions(categories);
    FinanceService service(transactions, categories);
    service.addCategory("Salary", TransactionType::Income);
    service.addCategory("Food", TransactionType::Expense);

    Fl::scheme("gtk+");
    MainWindow window(service);
    window.show(argc, argv);
    return Fl::run();
}

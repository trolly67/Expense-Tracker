#include "service/FinanceService.hpp"

#include <limits>
#include <stdexcept>

namespace {

void validateMonth(int year, int month) {
    if (year < 1 || year > 9999 || month < 1 || month > 12) {
        throw std::invalid_argument("Invalid date");
    }
}

}

FinanceService::FinanceService(ITransactionRepository& transactions, ICategoryRepository& categories)
    : transactions_(transactions), categories_(categories) {}

void FinanceService::addIncome(std::int64_t amount, std::int64_t categoryId, std::string description, Date date) {
    addTransaction(TransactionType::Income, amount, categoryId, std::move(description), date);
}

void FinanceService::addExpense(std::int64_t amount, std::int64_t categoryId, std::string description, Date date) {
    addTransaction(TransactionType::Expense, amount, categoryId, std::move(description), date);
}

std::vector<Transaction> FinanceService::getTransactions() const {
    return transactions_.getAll();
}

std::optional<Transaction> FinanceService::getTransactionById(int id) const {
    return transactions_.getById(id);
}

void FinanceService::editTransaction(
    int id,
    std::int64_t amount,
    std::int64_t categoryId,
    std::string description,
    Date date) {
    const std::optional<Transaction> existing = transactions_.getById(id);
    if (!existing) {
        throw std::runtime_error("Transaction not found");
    }
    ensureCategoryMatches(categoryId, existing->type());
    transactions_.update(Transaction(
        existing->id(),
        amount,
        existing->type(),
        std::move(description),
        date,
        categoryId));
}

void FinanceService::deleteTransaction(int id) {
    if (!transactions_.getById(id)) {
        throw std::runtime_error("Transaction not found");
    }
    transactions_.remove(id);
}

std::vector<Category> FinanceService::getCategories() const {
    return categories_.getAll();
}

std::vector<Category> FinanceService::getCategoriesByType(TransactionType type) const {
    return categories_.getByType(type);
}

void FinanceService::addCategory(std::string name, TransactionType type) {
    const Category category(0, std::move(name), type);
    ensureCategoryNameAvailable(category);
    categories_.add(category);
}

void FinanceService::deleteCategory(int id) {
    if (!categories_.getById(id)) {
        throw std::runtime_error("Category not found");
    }
    for (const Transaction& transaction : transactions_.getAll()) {
        if (transaction.categoryId() == id) {
            throw std::runtime_error("Category is used by transactions");
        }
    }
    categories_.remove(id);
}

std::int64_t FinanceService::getBalance() const {
    return transactions_.getBalance();
}

Statistics FinanceService::getMonthlyStatistics(int year, int month) const {
    validateMonth(year, month);
    return transactions_.getMonthlyStatistics(year, month);
}

void FinanceService::addTransaction(
    TransactionType type,
    std::int64_t amount,
    std::int64_t categoryId,
    std::string description,
    Date date) {
    ensureCategoryMatches(categoryId, type);
    transactions_.add(Transaction(0, amount, type, std::move(description), date, categoryId));
}

void FinanceService::ensureCategoryMatches(std::int64_t categoryId, TransactionType type) const {
    if (categoryId <= 0 || categoryId > std::numeric_limits<int>::max()) {
        throw std::runtime_error("Category does not exist");
    }
    const std::optional<Category> category = categories_.getById(static_cast<int>(categoryId));
    if (!category) {
        throw std::runtime_error("Category does not exist");
    }
    if (category->type() != type) {
        throw std::runtime_error("Category type does not match transaction type");
    }
}

void FinanceService::ensureCategoryNameAvailable(const Category& category) const {
    for (const Category& existing : categories_.getByType(category.type())) {
        if (existing.name() == category.name()) {
            throw std::runtime_error("Category name already exists");
        }
    }
}

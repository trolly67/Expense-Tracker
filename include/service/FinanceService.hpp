#pragma once

#include "repository/ICategoryRepository.hpp"
#include "repository/ITransactionRepository.hpp"

#include <cstdint>
#include <string>

class FinanceService {
public:
    FinanceService(ITransactionRepository& transactions, ICategoryRepository& categories);

    void addIncome(std::int64_t amount, std::int64_t categoryId, std::string description, Date date);
    void addExpense(std::int64_t amount, std::int64_t categoryId, std::string description, Date date);
    std::vector<Transaction> getTransactions() const;
    std::optional<Transaction> getTransactionById(int id) const;
    void editTransaction(int id, std::int64_t amount, std::int64_t categoryId, std::string description, Date date);
    void deleteTransaction(int id);
    std::vector<Category> getCategories() const;
    std::vector<Category> getCategoriesByType(TransactionType type) const;
    void addCategory(std::string name, TransactionType type);
    void deleteCategory(int id);
    std::int64_t getBalance() const;
    Statistics getMonthlyStatistics(int year, int month) const;

private:
    void addTransaction(
        TransactionType type,
        std::int64_t amount,
        std::int64_t categoryId,
        std::string description,
        Date date);
    void ensureCategoryMatches(std::int64_t categoryId, TransactionType type) const;
    void ensureCategoryNameAvailable(const Category& category) const;

    ITransactionRepository& transactions_;
    ICategoryRepository& categories_;
};

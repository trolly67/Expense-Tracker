#pragma once

#include <cstdint>
#include <string>
#include <vector>

class CategoryExpense {
public:
    CategoryExpense(std::int64_t categoryId, std::string categoryName, std::int64_t amount);

    std::int64_t categoryId() const;
    const std::string& categoryName() const;
    std::int64_t amount() const;

private:
    std::int64_t categoryId_;
    std::string categoryName_;
    std::int64_t amount_;
};

class Statistics {
public:
    Statistics(
        std::int64_t totalIncome,
        std::int64_t totalExpense,
        std::vector<CategoryExpense> expensesByCategory);

    std::int64_t totalIncome() const;
    std::int64_t totalExpense() const;
    std::int64_t balance() const;
    const std::vector<CategoryExpense>& expensesByCategory() const;

private:
    std::int64_t totalIncome_;
    std::int64_t totalExpense_;
    std::vector<CategoryExpense> expensesByCategory_;
};

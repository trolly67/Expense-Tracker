#include "domain/Statistics.hpp"

#include "domain/Category.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace {

void validateTotal(std::int64_t value, const char* message) {
    if (value < 0) {
        throw std::invalid_argument(message);
    }
}

}

CategoryExpense::CategoryExpense(std::int64_t categoryId, std::string categoryName, std::int64_t amount)
    : categoryId_(categoryId),
      categoryName_(normalizedCategoryName(std::move(categoryName))),
      amount_(amount) {
    if (categoryId_ <= 0) {
        throw std::invalid_argument("Category does not exist");
    }
    if (amount_ <= 0) {
        throw std::invalid_argument("Amount must be positive");
    }
}

std::int64_t CategoryExpense::categoryId() const {
    return categoryId_;
}

const std::string& CategoryExpense::categoryName() const {
    return categoryName_;
}

std::int64_t CategoryExpense::amount() const {
    return amount_;
}

Statistics::Statistics(
    std::int64_t totalIncome,
    std::int64_t totalExpense,
    std::vector<CategoryExpense> expensesByCategory)
    : totalIncome_(totalIncome),
      totalExpense_(totalExpense),
      expensesByCategory_(std::move(expensesByCategory)) {
    validateTotal(totalIncome_, "Total income must not be negative");
    validateTotal(totalExpense_, "Total expense must not be negative");

    std::int64_t expenseSum = 0;
    for (std::size_t i = 0; i < expensesByCategory_.size(); ++i) {
        const CategoryExpense& expense = expensesByCategory_[i];
        for (std::size_t j = 0; j < i; ++j) {
            if (expensesByCategory_[j].categoryId() == expense.categoryId()) {
                throw std::invalid_argument("Duplicate expense category");
            }
        }
        if (expense.amount() > std::numeric_limits<std::int64_t>::max() - expenseSum) {
            throw std::invalid_argument("Expense total is too large");
        }
        expenseSum += expense.amount();
    }
    if (expenseSum != totalExpense_) {
        throw std::invalid_argument("Category expenses must match total expense");
    }
}

std::int64_t Statistics::totalIncome() const {
    return totalIncome_;
}

std::int64_t Statistics::totalExpense() const {
    return totalExpense_;
}

std::int64_t Statistics::balance() const {
    return totalIncome_ - totalExpense_;
}

const std::vector<CategoryExpense>& Statistics::expensesByCategory() const {
    return expensesByCategory_;
}

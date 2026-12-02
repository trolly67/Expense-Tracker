#include "domain/Transaction.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    constexpr int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month];
}

void validateAmount(std::int64_t amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Amount must be positive");
    }
}

void validateCategoryId(std::int64_t categoryId) {
    if (categoryId <= 0) {
        throw std::invalid_argument("Category does not exist");
    }
}

void validateId(std::int64_t id) {
    if (id < 0) {
        throw std::invalid_argument("Transaction id must not be negative");
    }
}

}

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) {
        throw std::invalid_argument("Invalid date");
    }
}

int Date::year() const {
    return year_;
}

int Date::month() const {
    return month_;
}

int Date::day() const {
    return day_;
}

std::string Date::toIsoString() const {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << year_ << '-'
        << std::setw(2) << month_ << '-'
        << std::setw(2) << day_;
    return out.str();
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

Transaction::Transaction(
    std::int64_t id,
    std::int64_t amount,
    TransactionType type,
    std::string description,
    Date date,
    std::int64_t categoryId)
    : id_(id),
      amount_(amount),
      type_(type),
      description_(std::move(description)),
      date_(date),
      categoryId_(categoryId) {
    validateId(id_);
    validateAmount(amount_);
    validateCategoryId(categoryId_);
}

std::int64_t Transaction::id() const {
    return id_;
}

std::int64_t Transaction::amount() const {
    return amount_;
}

TransactionType Transaction::type() const {
    return type_;
}

const std::string& Transaction::description() const {
    return description_;
}

const Date& Transaction::date() const {
    return date_;
}

std::int64_t Transaction::categoryId() const {
    return categoryId_;
}

void Transaction::setAmount(std::int64_t amount) {
    validateAmount(amount);
    amount_ = amount;
}

void Transaction::setDescription(std::string description) {
    description_ = std::move(description);
}

void Transaction::setDate(Date date) {
    date_ = date;
}

void Transaction::setCategoryId(std::int64_t categoryId) {
    validateCategoryId(categoryId);
    categoryId_ = categoryId;
}

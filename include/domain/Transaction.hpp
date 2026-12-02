#pragma once

#include "domain/TransactionType.hpp"

#include <cstdint>
#include <string>

class Date {
public:
    Date(int year, int month, int day);

    int year() const;
    int month() const;
    int day() const;
    std::string toIsoString() const;

    bool operator==(const Date& other) const;

private:
    int year_;
    int month_;
    int day_;
};

class Transaction {
public:
    Transaction(
        std::int64_t id,
        std::int64_t amount,
        TransactionType type,
        std::string description,
        Date date,
        std::int64_t categoryId);

    std::int64_t id() const;
    std::int64_t amount() const;
    TransactionType type() const;
    const std::string& description() const;
    const Date& date() const;
    std::int64_t categoryId() const;

    void setAmount(std::int64_t amount);
    void setDescription(std::string description);
    void setDate(Date date);
    void setCategoryId(std::int64_t categoryId);

private:
    std::int64_t id_;
    std::int64_t amount_;
    TransactionType type_;
    std::string description_;
    Date date_;
    std::int64_t categoryId_;
};

#pragma once

#include "domain/Statistics.hpp"
#include "domain/Transaction.hpp"

#include <cstdint>
#include <optional>
#include <vector>

class ITransactionRepository {
public:
    virtual ~ITransactionRepository() = default;

    virtual void add(const Transaction& transaction) = 0;
    virtual std::vector<Transaction> getAll() const = 0;
    virtual std::optional<Transaction> getById(int id) const = 0;
    virtual void update(const Transaction& transaction) = 0;
    virtual void remove(int id) = 0;
    virtual Statistics getMonthlyStatistics(int year, int month) const = 0;
    virtual std::int64_t getBalance() const = 0;
};

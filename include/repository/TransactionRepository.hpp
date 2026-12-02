#pragma once

#include "repository/DatabaseConnection.hpp"
#include "repository/ITransactionRepository.hpp"

class TransactionRepository : public ITransactionRepository {
public:
    explicit TransactionRepository(DatabaseConnection& connection);

    void add(const Transaction& transaction) override;
    std::vector<Transaction> getAll() const override;
    std::optional<Transaction> getById(int id) const override;
    void update(const Transaction& transaction) override;
    void remove(int id) override;
    Statistics getMonthlyStatistics(int year, int month) const override;
    std::int64_t getBalance() const override;

private:
    DatabaseConnection& connection_;
};

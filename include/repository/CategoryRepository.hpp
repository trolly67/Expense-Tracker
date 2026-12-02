#pragma once

#include "repository/DatabaseConnection.hpp"
#include "repository/ICategoryRepository.hpp"

class CategoryRepository : public ICategoryRepository {
public:
    explicit CategoryRepository(DatabaseConnection& connection);

    void add(const Category& category) override;
    std::vector<Category> getAll() const override;
    std::optional<Category> getById(int id) const override;
    void remove(int id) override;
    std::vector<Category> getByType(TransactionType type) const override;

private:
    DatabaseConnection& connection_;
};

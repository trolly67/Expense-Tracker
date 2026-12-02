#pragma once

#include "domain/Category.hpp"
#include "domain/TransactionType.hpp"

#include <optional>
#include <vector>

class ICategoryRepository {
public:
    virtual ~ICategoryRepository() = default;

    virtual void add(const Category& category) = 0;
    virtual std::vector<Category> getAll() const = 0;
    virtual std::optional<Category> getById(int id) const = 0;
    virtual void remove(int id) = 0;
    virtual std::vector<Category> getByType(TransactionType type) const = 0;
};

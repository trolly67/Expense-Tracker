#pragma once

#include "domain/TransactionType.hpp"

#include <cstdint>
#include <string>

std::string normalizedCategoryName(std::string name);

class Category {
public:
    Category(std::int64_t id, std::string name, TransactionType type);

    std::int64_t id() const;
    const std::string& name() const;
    TransactionType type() const;

    void setName(std::string name);

private:
    std::int64_t id_;
    std::string name_;
    TransactionType type_;
};

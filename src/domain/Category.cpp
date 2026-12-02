#include "domain/Category.hpp"

#include <cctype>
#include <stdexcept>

namespace {

bool isSpace(unsigned char symbol) {
    return std::isspace(symbol) != 0;
}

void validateId(std::int64_t id) {
    if (id < 0) {
        throw std::invalid_argument("Category id must not be negative");
    }
}

}

std::string normalizedCategoryName(std::string name) {
    std::size_t begin = 0;
    while (begin < name.size() && isSpace(static_cast<unsigned char>(name[begin]))) {
        ++begin;
    }
    std::size_t end = name.size();
    while (end > begin && isSpace(static_cast<unsigned char>(name[end - 1]))) {
        --end;
    }
    name = name.substr(begin, end - begin);
    if (name.empty()) {
        throw std::invalid_argument("Category name must not be empty");
    }
    if (name.size() > 100) {
        throw std::invalid_argument("Category name is too long");
    }
    return name;
}

Category::Category(std::int64_t id, std::string name, TransactionType type)
    : id_(id), name_(normalizedCategoryName(std::move(name))), type_(type) {
    validateId(id_);
}

std::int64_t Category::id() const {
    return id_;
}

const std::string& Category::name() const {
    return name_;
}

TransactionType Category::type() const {
    return type_;
}

void Category::setName(std::string name) {
    name_ = normalizedCategoryName(std::move(name));
}

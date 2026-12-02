#include "repository/CategoryRepository.hpp"

#include <pqxx/params>
#include <pqxx/result>
#include <pqxx/transaction>

#include <stdexcept>
#include <string>

namespace {

constexpr const char* categoryNotFound = "Category not found";
constexpr const char* categoryNameExists = "Category name already exists";
constexpr const char* categoryInUse = "Category is used by transactions";

const char* categoryTypeToDatabase(TransactionType type) {
    return type == TransactionType::Income ? "income" : "expense";
}

TransactionType categoryTypeFromDatabase(const std::string& type) {
    if (type == "income") {
        return TransactionType::Income;
    }
    if (type == "expense") {
        return TransactionType::Expense;
    }
    throw std::runtime_error("Unknown category type");
}

std::string fieldText(pqxx::field_ref field) {
    if (field.is_null()) {
        return {};
    }
    return std::string(field.c_str());
}

Category categoryFromRow(pqxx::row_ref row) {
    return Category(
        std::stoll(fieldText(row[0])),
        fieldText(row[1]),
        categoryTypeFromDatabase(fieldText(row[2])));
}

std::vector<Category> categoriesFromResult(const pqxx::result& result) {
    std::vector<Category> categories;
    categories.reserve(result.size());
    for (const auto& row : result) {
        categories.push_back(categoryFromRow(row));
    }
    return categories;
}

std::runtime_error postgresError(const pqxx::failure& error) {
    if (error.sqlstate() == "23505") {
        return std::runtime_error(categoryNameExists);
    }
    if (error.sqlstate() == "23503") {
        return std::runtime_error(categoryInUse);
    }
    return std::runtime_error(std::string("PostgreSQL error: ") + error.what());
}

}

CategoryRepository::CategoryRepository(DatabaseConnection& connection) : connection_(connection) {}

void CategoryRepository::add(const Category& category) {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(category.name());
        parameters.append(categoryTypeToDatabase(category.type()));
        work.exec(
            "INSERT INTO categories (name, type) VALUES ($1, $2)",
            parameters);
        work.commit();
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::vector<Category> CategoryRepository::getAll() const {
    try {
        pqxx::work work(connection_.connection());
        const pqxx::result result = work.exec(
            "SELECT id, name, type FROM categories ORDER BY id");
        work.commit();
        return categoriesFromResult(result);
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::optional<Category> CategoryRepository::getById(int id) const {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(id);
        const pqxx::result result = work.exec(
            "SELECT id, name, type FROM categories WHERE id = $1",
            parameters);
        work.commit();
        if (result.empty()) {
            return std::nullopt;
        }
        return categoryFromRow(result.front());
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

void CategoryRepository::remove(int id) {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(id);
        const pqxx::result usage = work.exec(
            "SELECT 1 FROM transactions WHERE category_id = $1 LIMIT 1",
            parameters);
        if (!usage.empty()) {
            throw std::runtime_error(categoryInUse);
        }
        const pqxx::result result = work.exec(
            "DELETE FROM categories WHERE id = $1",
            parameters);
        if (result.affected_rows() == 0) {
            throw std::runtime_error(categoryNotFound);
        }
        work.commit();
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::vector<Category> CategoryRepository::getByType(TransactionType type) const {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(categoryTypeToDatabase(type));
        const pqxx::result result = work.exec(
            "SELECT id, name, type FROM categories WHERE type = $1 ORDER BY name, id",
            parameters);
        work.commit();
        return categoriesFromResult(result);
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

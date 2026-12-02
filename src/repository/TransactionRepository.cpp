#include "repository/TransactionRepository.hpp"

#include <pqxx/params>
#include <pqxx/result>
#include <pqxx/transaction>

#include <cctype>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

constexpr const char* transactionNotFound = "Transaction not found";

std::string centsToNumeric(std::int64_t cents) {
    const std::int64_t whole = cents / 100;
    const int fraction = static_cast<int>(cents % 100);
    std::string value = std::to_string(whole);
    value.push_back('.');
    value.push_back(static_cast<char>('0' + fraction / 10));
    value.push_back(static_cast<char>('0' + fraction % 10));
    return value;
}

std::int64_t numericToCents(const std::string& value) {
    if (value.empty()) {
        throw std::runtime_error("Amount is invalid");
    }

    std::size_t index = 0;
    if (value[index] == '+') {
        ++index;
    }
    if (index >= value.size() || !std::isdigit(static_cast<unsigned char>(value[index]))) {
        throw std::runtime_error("Amount is invalid");
    }

    std::int64_t whole = 0;
    while (index < value.size() && std::isdigit(static_cast<unsigned char>(value[index]))) {
        const int digit = value[index] - '0';
        if (whole > (std::numeric_limits<std::int64_t>::max() - digit) / 10) {
            throw std::runtime_error("Amount is too large");
        }
        whole = whole * 10 + digit;
        ++index;
    }

    std::int64_t fraction = 0;
    int fractionDigits = 0;
    if (index < value.size() && value[index] == '.') {
        ++index;
        while (index < value.size() && std::isdigit(static_cast<unsigned char>(value[index]))) {
            const int digit = value[index] - '0';
            if (fractionDigits < 2) {
                fraction = fraction * 10 + digit;
                ++fractionDigits;
            } else if (digit != 0) {
                throw std::runtime_error("Amount scale is too large");
            }
            ++index;
        }
    }
    if (index != value.size()) {
        throw std::runtime_error("Amount is invalid");
    }
    if (fractionDigits == 1) {
        fraction *= 10;
    }
    if (whole > (std::numeric_limits<std::int64_t>::max() - fraction) / 100) {
        throw std::runtime_error("Amount is too large");
    }
    return whole * 100 + fraction;
}

const char* transactionTypeToDatabase(TransactionType type) {
    return type == TransactionType::Income ? "income" : "expense";
}

TransactionType transactionTypeFromDatabase(const std::string& type) {
    if (type == "income") {
        return TransactionType::Income;
    }
    if (type == "expense") {
        return TransactionType::Expense;
    }
    throw std::runtime_error("Unknown transaction type");
}

Date dateFromDatabase(const std::string& value) {
    if (value.size() < 10 || value[4] != '-' || value[7] != '-') {
        throw std::runtime_error("Invalid date");
    }
    return Date(std::stoi(value.substr(0, 4)), std::stoi(value.substr(5, 2)), std::stoi(value.substr(8, 2)));
}

std::string fieldText(pqxx::field_ref field) {
    if (field.is_null()) {
        return {};
    }
    return std::string(field.c_str());
}

Transaction transactionFromRow(pqxx::row_ref row) {
    return Transaction(
        std::stoll(fieldText(row[0])),
        numericToCents(fieldText(row[1])),
        transactionTypeFromDatabase(fieldText(row[2])),
        fieldText(row[3]),
        dateFromDatabase(fieldText(row[4])),
        std::stoll(fieldText(row[5])));
}

std::runtime_error postgresError(const pqxx::failure& error) {
    return std::runtime_error(std::string("PostgreSQL error: ") + error.what());
}

void validateMonth(int year, int month) {
    if (year < 1 || year > 9999 || month < 1 || month > 12) {
        throw std::invalid_argument("Invalid date");
    }
}

}

TransactionRepository::TransactionRepository(DatabaseConnection& connection) : connection_(connection) {}

void TransactionRepository::add(const Transaction& transaction) {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(centsToNumeric(transaction.amount()));
        parameters.append(transactionTypeToDatabase(transaction.type()));
        parameters.append(transaction.description());
        parameters.append(transaction.date().toIsoString());
        parameters.append(std::to_string(transaction.categoryId()));
        work.exec(
            "INSERT INTO transactions (amount, type, description, date, category_id) "
            "VALUES ($1, $2, $3, $4, $5)",
            parameters);
        work.commit();
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::vector<Transaction> TransactionRepository::getAll() const {
    try {
        pqxx::work work(connection_.connection());
        const pqxx::result result = work.exec(
            "SELECT id, amount, type, description, date, category_id "
            "FROM transactions "
            "ORDER BY date DESC, id DESC");
        work.commit();

        std::vector<Transaction> transactions;
        transactions.reserve(result.size());
        for (const auto& row : result) {
            transactions.push_back(transactionFromRow(row));
        }
        return transactions;
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::optional<Transaction> TransactionRepository::getById(int id) const {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(id);
        const pqxx::result result = work.exec(
            "SELECT id, amount, type, description, date, category_id "
            "FROM transactions "
            "WHERE id = $1",
            parameters);
        work.commit();
        if (result.empty()) {
            return std::nullopt;
        }
        return transactionFromRow(result.front());
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

void TransactionRepository::update(const Transaction& transaction) {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(centsToNumeric(transaction.amount()));
        parameters.append(std::to_string(transaction.categoryId()));
        parameters.append(transaction.description());
        parameters.append(transaction.date().toIsoString());
        parameters.append(std::to_string(transaction.id()));
        const pqxx::result result = work.exec(
            "UPDATE transactions "
            "SET amount = $1, category_id = $2, description = $3, date = $4 "
            "WHERE id = $5",
            parameters);
        if (result.affected_rows() == 0) {
            throw std::runtime_error(transactionNotFound);
        }
        work.commit();
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

void TransactionRepository::remove(int id) {
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(id);
        const pqxx::result result = work.exec(
            "DELETE FROM transactions WHERE id = $1",
            parameters);
        if (result.affected_rows() == 0) {
            throw std::runtime_error(transactionNotFound);
        }
        work.commit();
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

Statistics TransactionRepository::getMonthlyStatistics(int year, int month) const {
    validateMonth(year, month);
    try {
        pqxx::work work(connection_.connection());
        pqxx::params parameters(work);
        parameters.append(year);
        parameters.append(month);
        const pqxx::result totals = work.exec(
            "SELECT COALESCE(SUM(amount) FILTER (WHERE type = 'income'), 0)::text, "
            "COALESCE(SUM(amount) FILTER (WHERE type = 'expense'), 0)::text "
            "FROM transactions "
            "WHERE EXTRACT(YEAR FROM date) = $1 AND EXTRACT(MONTH FROM date) = $2",
            parameters);
        const pqxx::result expenses = work.exec(
            "SELECT transactions.category_id::text, categories.name, SUM(transactions.amount)::text "
            "FROM transactions "
            "JOIN categories ON categories.id = transactions.category_id "
            "WHERE transactions.type = 'expense' "
            "AND EXTRACT(YEAR FROM transactions.date) = $1 "
            "AND EXTRACT(MONTH FROM transactions.date) = $2 "
            "GROUP BY transactions.category_id, categories.name "
            "ORDER BY categories.name, transactions.category_id",
            parameters);
        work.commit();

        std::vector<CategoryExpense> expensesByCategory;
        expensesByCategory.reserve(expenses.size());
        for (const auto& row : expenses) {
            expensesByCategory.emplace_back(
                std::stoll(fieldText(row[0])),
                fieldText(row[1]),
                numericToCents(fieldText(row[2])));
        }
        const pqxx::row_ref totalRow = totals.one_row_ref();
        return Statistics(
            numericToCents(fieldText(totalRow[0])),
            numericToCents(fieldText(totalRow[1])),
            std::move(expensesByCategory));
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

std::int64_t TransactionRepository::getBalance() const {
    try {
        pqxx::work work(connection_.connection());
        const pqxx::result result = work.exec(
            "SELECT COALESCE(SUM(amount) FILTER (WHERE type = 'income'), 0)::text, "
            "COALESCE(SUM(amount) FILTER (WHERE type = 'expense'), 0)::text "
            "FROM transactions");
        const pqxx::row_ref totals = result.one_row_ref();
        work.commit();
        return numericToCents(fieldText(totals[0])) - numericToCents(fieldText(totals[1]));
    } catch (const pqxx::failure& error) {
        throw postgresError(error);
    }
}

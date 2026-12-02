#include "repository/DatabaseConnection.hpp"

#include <pqxx/except>

#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace {

std::string requiredEnvironment(const char* name) {
    const char* value = std::getenv(name);
    if (value == nullptr) {
        throw std::runtime_error(std::string("Environment variable ") + name + " is not set");
    }
    if (value[0] == '\0') {
        throw std::runtime_error(std::string("Environment variable ") + name + " is empty");
    }
    return value;
}

void validatePort(const std::string& port) {
    if (port.empty() || port.size() > 5) {
        throw std::runtime_error("Database port is invalid");
    }
    for (char symbol : port) {
        if (!std::isdigit(static_cast<unsigned char>(symbol))) {
            throw std::runtime_error("Database port is invalid");
        }
    }
    const int portNumber = std::stoi(port);
    if (portNumber < 1 || portNumber > 65535) {
        throw std::runtime_error("Database port is invalid");
    }
}

std::string quoteConnectionValue(const std::string& value) {
    std::string quoted;
    quoted.reserve(value.size() + 2);
    quoted.push_back('\'');
    for (char symbol : value) {
        if (symbol == '\\' || symbol == '\'') {
            quoted.push_back('\\');
        }
        quoted.push_back(symbol);
    }
    quoted.push_back('\'');
    return quoted;
}

std::string makeConnectionString(
    const std::string& host,
    const std::string& port,
    const std::string& dbName,
    const std::string& user,
    const std::string& password) {
    return "host=" + quoteConnectionValue(host)
        + " port=" + quoteConnectionValue(port)
        + " dbname=" + quoteConnectionValue(dbName)
        + " user=" + quoteConnectionValue(user)
        + " password=" + quoteConnectionValue(password);
}

pqxx::connection openConnection(
    const std::string& host,
    const std::string& port,
    const std::string& dbName,
    const std::string& user,
    const std::string& password) {
    if (host.empty()) {
        throw std::runtime_error("Database host is empty");
    }
    validatePort(port);
    if (dbName.empty()) {
        throw std::runtime_error("Database name is empty");
    }
    if (user.empty()) {
        throw std::runtime_error("Database user is empty");
    }
    if (password.empty()) {
        throw std::runtime_error("Database password is empty");
    }

    try {
        pqxx::connection connection(makeConnectionString(host, port, dbName, user, password));
        if (!connection.is_open()) {
            throw std::runtime_error("Failed to connect to PostgreSQL");
        }
        return connection;
    } catch (const pqxx::failure& error) {
        throw std::runtime_error(std::string("Failed to connect to PostgreSQL: ") + error.what());
    }
}

}

DatabaseConnection::DatabaseConnection(
    std::string host,
    std::string port,
    std::string dbName,
    std::string user,
    std::string password)
    : connection_(openConnection(host, port, dbName, user, password)) {}

DatabaseConnection DatabaseConnection::fromEnvironment() {
    return DatabaseConnection(
        requiredEnvironment("DB_HOST"),
        requiredEnvironment("DB_PORT"),
        requiredEnvironment("DB_NAME"),
        requiredEnvironment("DB_USER"),
        requiredEnvironment("DB_PASSWORD"));
}

pqxx::connection& DatabaseConnection::connection() {
    return connection_;
}

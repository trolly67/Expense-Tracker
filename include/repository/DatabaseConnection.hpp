#pragma once

#include <pqxx/connection>

#include <string>

class DatabaseConnection {
public:
    DatabaseConnection(
        std::string host,
        std::string port,
        std::string dbName,
        std::string user,
        std::string password);

    static DatabaseConnection fromEnvironment();

    DatabaseConnection(const DatabaseConnection&) = delete;
    DatabaseConnection& operator=(const DatabaseConnection&) = delete;

    DatabaseConnection(DatabaseConnection&&) = default;
    DatabaseConnection& operator=(DatabaseConnection&&) = default;

    pqxx::connection& connection();

private:
    pqxx::connection connection_;
};

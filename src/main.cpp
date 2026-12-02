#include "gui/MainWindow.hpp"
#include "repository/CategoryRepository.hpp"
#include "repository/DatabaseConnection.hpp"
#include "repository/TransactionRepository.hpp"
#include "service/FinanceService.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && (value[begin] == ' ' || value[begin] == '\t' || value[begin] == '\r')) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t' || value[end - 1] == '\r')) {
        --end;
    }
    return value.substr(begin, end - begin);
}

std::string unquote(std::string value) {
    if (value.size() >= 2 && ((value.front() == '"' && value.back() == '"') || (value.front() == '\'' && value.back() == '\''))) {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

void loadEnvFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return;
    }
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::size_t separator = line.find('=');
        if (separator == std::string::npos || separator == 0) {
            continue;
        }
        const std::string key = trim(line.substr(0, separator));
        const std::string value = unquote(trim(line.substr(separator + 1)));
        if (key.empty() || std::getenv(key.c_str()) != nullptr) {
            continue;
        }
        if (setenv(key.c_str(), value.c_str(), 0) != 0) {
            throw std::runtime_error("Failed to apply environment variable " + key);
        }
    }
}

}

int main(int argc, char** argv) {
    Fl::scheme("gtk+");
    try {
        loadEnvFile(".env");
        DatabaseConnection connection = DatabaseConnection::fromEnvironment();
        TransactionRepository transactions(connection);
        CategoryRepository categories(connection);
        FinanceService service(transactions, categories);
        MainWindow window(service);
        window.show(argc, argv);
        return Fl::run();
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
        std::cerr << error.what() << '\n';
        return 1;
    }
}

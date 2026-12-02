cmake_minimum_required(VERSION 3.16)
project(expense_tracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(FLTK REQUIRED)
find_package(PostgreSQL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBPQXX REQUIRED IMPORTED_TARGET libpqxx>=8)

add_executable(expense_tracker
    src/main.cpp
    src/domain/Transaction.cpp
    src/domain/Category.cpp
    src/domain/Statistics.cpp
    src/repository/DatabaseConnection.cpp
    src/repository/TransactionRepository.cpp
    src/repository/CategoryRepository.cpp
    src/service/FinanceService.cpp
    src/gui/MainWindow.cpp
    src/gui/TransactionDialog.cpp
    src/gui/CategoryDialog.cpp
    src/gui/StatisticsWidget.cpp
)

target_include_directories(expense_tracker PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${FLTK_INCLUDE_DIR}
)

target_link_libraries(expense_tracker PRIVATE
    ${FLTK_LIBRARIES}
    PostgreSQL::PostgreSQL
    PkgConfig::LIBPQXX
)

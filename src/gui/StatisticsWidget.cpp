#include "gui/StatisticsWidget.hpp"

#include <FL/Fl_Box.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Choice.H>
#include <FL/fl_ask.H>

#include <ctime>
#include <stdexcept>
#include <string>

namespace {

const char* monthNames[] = {
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December"
};

std::string formatMoney(std::int64_t cents) {
    const bool negative = cents < 0;
    if (negative) {
        cents = -cents;
    }
    const std::int64_t whole = cents / 100;
    const int fraction = static_cast<int>(cents % 100);
    std::string value = std::to_string(whole);
    value.push_back('.');
    value.push_back(static_cast<char>('0' + fraction / 10));
    value.push_back(static_cast<char>('0' + fraction % 10));
    if (negative) {
        value.insert(value.begin(), '-');
    }
    return value;
}

}

StatisticsWidget::StatisticsWidget(int x, int y, int w, int h, FinanceService& service)
    : Fl_Group(x, y, w, h, "Statistics"),
      service_(service),
      monthChoice_(nullptr),
      yearChoice_(nullptr),
      incomeBox_(nullptr),
      expenseBox_(nullptr),
      balanceBox_(nullptr),
      expensesBrowser_(nullptr) {
    labeltype(FL_NO_LABEL);
    box(FL_FLAT_BOX);
    begin();
    monthChoice_ = new Fl_Choice(x + 90, y + 16, 170, 30, "Month");
    for (const char* month : monthNames) {
        monthChoice_->add(month);
    }
    yearChoice_ = new Fl_Choice(x + 340, y + 16, 120, 30, "Year");
    const std::time_t now = std::time(nullptr);
    const std::tm local = *std::localtime(&now);
    const int currentYear = local.tm_year + 1900;
    const int firstYear = currentYear - 10;
    for (int year = firstYear; year <= currentYear + 5; ++year) {
        yearChoice_->add(std::to_string(year).c_str());
    }
    monthChoice_->value(local.tm_mon);
    yearChoice_->value(currentYear - firstYear);
    monthChoice_->callback(onSelectionChanged, this);
    yearChoice_->callback(onSelectionChanged, this);
    incomeBox_ = new Fl_Box(x + 16, y + 60, w - 32, 30, "Income: 0.00");
    expenseBox_ = new Fl_Box(x + 16, y + 96, w - 32, 30, "Expense: 0.00");
    balanceBox_ = new Fl_Box(x + 16, y + 132, w - 32, 30, "Balance: 0.00");
    incomeBox_->box(FL_THIN_DOWN_BOX);
    expenseBox_->box(FL_THIN_DOWN_BOX);
    balanceBox_->box(FL_THIN_DOWN_BOX);
    incomeBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    expenseBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    balanceBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    expensesBrowser_ = new Fl_Browser(x + 16, y + 176, w - 32, h - 192);
    end();
    resizable(expensesBrowser_);
    reload();
}

void StatisticsWidget::reload() {
    const int month = monthChoice_->value() + 1;
    const int year = std::stoi(yearChoice_->text());
    try {
        const Statistics statistics = service_.getMonthlyStatistics(year, month);
        const std::string income = "Income: " + formatMoney(statistics.totalIncome());
        const std::string expense = "Expense: " + formatMoney(statistics.totalExpense());
        const std::string balance = "Balance: " + formatMoney(statistics.balance());
        incomeBox_->copy_label(income.c_str());
        expenseBox_->copy_label(expense.c_str());
        balanceBox_->copy_label(balance.c_str());
        expensesBrowser_->clear();
        if (statistics.expensesByCategory().empty()) {
            expensesBrowser_->add("No expenses for this month");
        } else {
            for (const CategoryExpense& expenseItem : statistics.expensesByCategory()) {
                const std::string line = expenseItem.categoryName() + "    " + formatMoney(expenseItem.amount());
                expensesBrowser_->add(line.c_str());
            }
        }
        redraw();
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
    }
}

void StatisticsWidget::resize(int x, int y, int w, int h) {
    Fl_Group::resize(x, y, w, h);
    layout();
}

void StatisticsWidget::layout() {
    monthChoice_->resize(x() + 90, y() + 16, 170, 30);
    yearChoice_->resize(x() + 340, y() + 16, 120, 30);
    incomeBox_->resize(x() + 16, y() + 60, w() - 32, 30);
    expenseBox_->resize(x() + 16, y() + 96, w() - 32, 30);
    balanceBox_->resize(x() + 16, y() + 132, w() - 32, 30);
    expensesBrowser_->resize(x() + 16, y() + 176, w() - 32, h() - 192);
}

void StatisticsWidget::onSelectionChanged(Fl_Widget*, void* data) {
    static_cast<StatisticsWidget*>(data)->reload();
}

#include "gui/MainWindow.hpp"

#include "gui/CategoryDialog.hpp"
#include "gui/StatisticsWidget.hpp"
#include "gui/TransactionDialog.hpp"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Table.H>
#include <FL/Fl_Tabs.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>

namespace {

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

const char* typeLabel(TransactionType type) {
    return type == TransactionType::Income ? "Income" : "Expense";
}

std::string categoryName(const std::vector<Category>& categories, std::int64_t categoryId) {
    for (const Category& category : categories) {
        if (category.id() == categoryId) {
            return category.name();
        }
    }
    return "Unknown";
}

void showError(const std::exception& error) {
    fl_alert("%s", error.what());
}

}

class TransactionTable : public Fl_Table {
public:
    TransactionTable(int x, int y, int w, int h)
        : Fl_Table(x, y, w, h), transactions_(nullptr), categories_(nullptr), selectedRow_(-1) {
        cols(6);
        col_header(1);
        col_header_height(28);
        row_header(0);
        row_height_all(26);
        col_width(0, 70);
        col_width(1, 120);
        col_width(2, 100);
        col_width(3, 160);
        col_width(4, 360);
        col_width(5, 120);
        col_resize(1);
        callback(onEvent, this);
        when(FL_WHEN_RELEASE);
        end();
    }

    void setData(const std::vector<Transaction>* transactions, const std::vector<Category>* categories) {
        transactions_ = transactions;
        categories_ = categories;
        selectedRow_ = -1;
        rows(transactions_ == nullptr ? 0 : static_cast<int>(transactions_->size()));
        redraw();
    }

    std::optional<Transaction> selectedTransaction() const {
        if (transactions_ == nullptr || selectedRow_ < 0 || selectedRow_ >= static_cast<int>(transactions_->size())) {
            return std::nullopt;
        }
        return (*transactions_)[static_cast<std::size_t>(selectedRow_)];
    }

protected:
    void draw_cell(TableContext context, int row, int column, int x, int y, int w, int h) override {
        if (context != CONTEXT_COL_HEADER && context != CONTEXT_CELL) {
            return;
        }
        static const char* headers[] = {"ID", "Date", "Type", "Category", "Description", "Amount"};
        fl_push_clip(x, y, w, h);
        if (context == CONTEXT_COL_HEADER) {
            fl_draw_box(FL_THIN_UP_BOX, x, y, w, h, FL_BACKGROUND_COLOR);
            fl_color(FL_BLACK);
            fl_font(FL_HELVETICA_BOLD, 14);
            fl_draw(headers[column], x, y, w, h, FL_ALIGN_CENTER);
        } else {
            const bool selected = row == selectedRow_;
            fl_color(selected ? selection_color() : FL_WHITE);
            fl_rectf(x, y, w, h);
            fl_color(selected ? FL_WHITE : FL_BLACK);
            fl_font(FL_HELVETICA, 14);
            const std::string text = cellText(row, column);
            const Fl_Align align = column == 5 ? FL_ALIGN_RIGHT : FL_ALIGN_LEFT;
            fl_draw(text.c_str(), x + 6, y, w - 12, h, align);
            fl_color(FL_LIGHT2);
            fl_rect(x, y, w, h);
        }
        fl_pop_clip();
    }

private:
    std::string cellText(int row, int column) const {
        if (transactions_ == nullptr || categories_ == nullptr || row < 0 || row >= static_cast<int>(transactions_->size())) {
            return {};
        }
        const Transaction& transaction = (*transactions_)[static_cast<std::size_t>(row)];
        switch (column) {
        case 0:
            return std::to_string(transaction.id());
        case 1:
            return transaction.date().toIsoString();
        case 2:
            return typeLabel(transaction.type());
        case 3:
            return categoryName(*categories_, transaction.categoryId());
        case 4:
            return transaction.description();
        case 5:
            return formatMoney(transaction.amount());
        default:
            return {};
        }
    }

    void chooseRow() {
        if (callback_context() != CONTEXT_CELL || transactions_ == nullptr) {
            return;
        }
        const int row = callback_row();
        if (row < 0 || row >= static_cast<int>(transactions_->size())) {
            return;
        }
        selectedRow_ = row;
        set_selection(row, 0, row, cols() - 1);
        redraw();
    }

    static void onEvent(Fl_Widget*, void* data) {
        static_cast<TransactionTable*>(data)->chooseRow();
    }

    const std::vector<Transaction>* transactions_;
    const std::vector<Category>* categories_;
    int selectedRow_;
};

MainWindow::MainWindow(FinanceService& service)
    : Fl_Window(1000, 700, "Expense Tracker"),
      service_(service),
      tabs_(nullptr),
      dashboard_(nullptr),
      transactionsTab_(nullptr),
      categoriesTab_(nullptr),
      statistics_(nullptr),
      balanceBox_(nullptr),
      incomeBox_(nullptr),
      expenseBox_(nullptr),
      dashboardAddIncome_(nullptr),
      dashboardAddExpense_(nullptr),
      recentBrowser_(nullptr),
      addIncomeButton_(nullptr),
      addExpenseButton_(nullptr),
      editButton_(nullptr),
      deleteButton_(nullptr),
      refreshTransactionsButton_(nullptr),
      transactionTable_(nullptr),
      addCategoryButton_(nullptr),
      deleteCategoryButton_(nullptr),
      refreshCategoriesButton_(nullptr),
      categoryBrowser_(nullptr) {
    begin();
    tabs_ = new Fl_Tabs(8, 8, 984, 684);
    tabs_->begin();

    dashboard_ = new Fl_Group(8, 36, 984, 656, "Dashboard");
    dashboard_->labeltype(FL_NO_LABEL);
    dashboard_->box(FL_FLAT_BOX);
    dashboard_->begin();
    balanceBox_ = new Fl_Box(20, 48, 960, 40, "Balance: 0.00");
    incomeBox_ = new Fl_Box(20, 98, 470, 34, "Income: 0.00");
    expenseBox_ = new Fl_Box(506, 98, 474, 34, "Expense: 0.00");
    balanceBox_->box(FL_THIN_DOWN_BOX);
    incomeBox_->box(FL_THIN_DOWN_BOX);
    expenseBox_->box(FL_THIN_DOWN_BOX);
    balanceBox_->labelsize(18);
    balanceBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    incomeBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    expenseBox_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    dashboardAddIncome_ = new Fl_Button(20, 146, 150, 34, "Add Income");
    dashboardAddExpense_ = new Fl_Button(180, 146, 150, 34, "Add Expense");
    recentBrowser_ = new Fl_Browser(20, 196, 960, 480);
    dashboard_->end();

    transactionsTab_ = new Fl_Group(8, 36, 984, 656, "Transactions");
    transactionsTab_->labeltype(FL_NO_LABEL);
    transactionsTab_->box(FL_FLAT_BOX);
    transactionsTab_->begin();
    addIncomeButton_ = new Fl_Button(20, 48, 140, 34, "Add Income");
    addExpenseButton_ = new Fl_Button(170, 48, 140, 34, "Add Expense");
    editButton_ = new Fl_Button(320, 48, 110, 34, "Edit");
    deleteButton_ = new Fl_Button(440, 48, 110, 34, "Delete");
    refreshTransactionsButton_ = new Fl_Button(560, 48, 110, 34, "Refresh");
    transactionTable_ = new TransactionTable(20, 96, 960, 580);
    transactionsTab_->end();

    categoriesTab_ = new Fl_Group(8, 36, 984, 656, "Categories");
    categoriesTab_->labeltype(FL_NO_LABEL);
    categoriesTab_->box(FL_FLAT_BOX);
    categoriesTab_->begin();
    addCategoryButton_ = new Fl_Button(20, 48, 160, 34, "Add Category");
    deleteCategoryButton_ = new Fl_Button(190, 48, 160, 34, "Delete Category");
    refreshCategoriesButton_ = new Fl_Button(360, 48, 120, 34, "Refresh");
    categoryBrowser_ = new Fl_Hold_Browser(20, 96, 960, 580);
    categoriesTab_->end();

    statistics_ = new StatisticsWidget(8, 36, 984, 656, service_);
    tabs_->end();
    end();

    resizable(tabs_);
    size_range(860, 620);
    dashboardAddIncome_->callback(onAddIncome, this);
    dashboardAddExpense_->callback(onAddExpense, this);
    addIncomeButton_->callback(onAddIncome, this);
    addExpenseButton_->callback(onAddExpense, this);
    editButton_->callback(onEdit, this);
    deleteButton_->callback(onDelete, this);
    refreshTransactionsButton_->callback(onRefresh, this);
    addCategoryButton_->callback(onAddCategory, this);
    deleteCategoryButton_->callback(onDeleteCategory, this);
    refreshCategoriesButton_->callback(onRefresh, this);
    layout();
    reload();
}

void MainWindow::resize(int x, int y, int w, int h) {
    Fl_Window::resize(x, y, w, h);
    layout();
}

void MainWindow::layout() {
    tabs_->resize(8, 8, w() - 16, h() - 16);
    const int contentX = 8;
    const int contentY = 36;
    const int contentW = w() - 16;
    const int contentH = h() - 44;
    dashboard_->resize(contentX, contentY, contentW, contentH);
    transactionsTab_->resize(contentX, contentY, contentW, contentH);
    categoriesTab_->resize(contentX, contentY, contentW, contentH);
    statistics_->resize(contentX, contentY, contentW, contentH);

    balanceBox_->resize(20, contentY + 12, contentW - 24, 40);
    incomeBox_->resize(20, contentY + 62, (contentW - 36) / 2, 34);
    expenseBox_->resize(28 + (contentW - 36) / 2, contentY + 62, (contentW - 36) / 2, 34);
    dashboardAddIncome_->resize(20, contentY + 110, 150, 34);
    dashboardAddExpense_->resize(180, contentY + 110, 150, 34);
    recentBrowser_->resize(20, contentY + 158, contentW - 24, contentH - 170);

    addIncomeButton_->resize(20, contentY + 12, 140, 34);
    addExpenseButton_->resize(170, contentY + 12, 140, 34);
    editButton_->resize(320, contentY + 12, 110, 34);
    deleteButton_->resize(440, contentY + 12, 110, 34);
    refreshTransactionsButton_->resize(560, contentY + 12, 110, 34);
    transactionTable_->resize(20, contentY + 58, contentW - 24, contentH - 70);

    addCategoryButton_->resize(20, contentY + 12, 160, 34);
    deleteCategoryButton_->resize(190, contentY + 12, 160, 34);
    refreshCategoriesButton_->resize(360, contentY + 12, 120, 34);
    categoryBrowser_->resize(20, contentY + 58, contentW - 24, contentH - 70);
}

void MainWindow::reload() {
    try {
        transactions_ = service_.getTransactions();
        categories_ = service_.getCategories();
        updateDashboard();
        transactionTable_->setData(&transactions_, &categories_);
        updateCategoryList();
        statistics_->reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::addIncome() {
    try {
        TransactionDialog dialog(service_, nullptr, TransactionType::Income);
        if (!dialog.showModal()) {
            return;
        }
        service_.addIncome(dialog.amountCents(), dialog.selectedCategoryId(), dialog.descriptionText(), dialog.selectedDate());
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::addExpense() {
    try {
        TransactionDialog dialog(service_, nullptr, TransactionType::Expense);
        if (!dialog.showModal()) {
            return;
        }
        service_.addExpense(dialog.amountCents(), dialog.selectedCategoryId(), dialog.descriptionText(), dialog.selectedDate());
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::editSelectedTransaction() {
    try {
        const std::optional<Transaction> selected = transactionTable_->selectedTransaction();
        if (!selected) {
            fl_alert("Select a transaction.");
            return;
        }
        TransactionDialog dialog(service_, &(*selected), selected->type());
        if (!dialog.showModal()) {
            return;
        }
        service_.editTransaction(
            static_cast<int>(selected->id()),
            dialog.amountCents(),
            dialog.selectedCategoryId(),
            dialog.descriptionText(),
            dialog.selectedDate());
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::deleteSelectedTransaction() {
    try {
        const std::optional<Transaction> selected = transactionTable_->selectedTransaction();
        if (!selected) {
            fl_alert("Select a transaction.");
            return;
        }
        service_.deleteTransaction(static_cast<int>(selected->id()));
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::addCategory() {
    try {
        CategoryDialog dialog(service_);
        if (!dialog.showModal()) {
            return;
        }
        service_.addCategory(dialog.categoryName(), dialog.categoryType());
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::deleteSelectedCategory() {
    try {
        const int index = categoryBrowser_->value();
        if (index <= 0 || index > static_cast<int>(categories_.size())) {
            fl_alert("Select a category.");
            return;
        }
        service_.deleteCategory(static_cast<int>(categories_[static_cast<std::size_t>(index - 1)].id()));
        reload();
    } catch (const std::exception& error) {
        showError(error);
    }
}

void MainWindow::updateDashboard() {
    std::int64_t income = 0;
    std::int64_t expense = 0;
    for (const Transaction& transaction : transactions_) {
        if (transaction.type() == TransactionType::Income) {
            income += transaction.amount();
        } else {
            expense += transaction.amount();
        }
    }
    const std::string balance = "Balance: " + formatMoney(service_.getBalance());
    const std::string incomeText = "Income: " + formatMoney(income);
    const std::string expenseText = "Expense: " + formatMoney(expense);
    balanceBox_->copy_label(balance.c_str());
    incomeBox_->copy_label(incomeText.c_str());
    expenseBox_->copy_label(expenseText.c_str());
    recentBrowser_->clear();
    const std::size_t limit = std::min<std::size_t>(transactions_.size(), 10);
    for (std::size_t index = 0; index < limit; ++index) {
        const Transaction& transaction = transactions_[index];
        const std::string line = transaction.date().toIsoString()
            + "    " + typeLabel(transaction.type())
            + "    " + categoryName(categories_, transaction.categoryId())
            + "    " + formatMoney(transaction.amount())
            + "    " + transaction.description();
        recentBrowser_->add(line.c_str());
    }
}

void MainWindow::updateCategoryList() {
    categoryBrowser_->clear();
    for (const Category& category : categories_) {
        const std::string line = category.name() + " (" + typeLabel(category.type()) + ")";
        categoryBrowser_->add(line.c_str());
    }
}

void MainWindow::onAddIncome(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->addIncome();
}

void MainWindow::onAddExpense(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->addExpense();
}

void MainWindow::onEdit(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->editSelectedTransaction();
}

void MainWindow::onDelete(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->deleteSelectedTransaction();
}

void MainWindow::onRefresh(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->reload();
}

void MainWindow::onAddCategory(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->addCategory();
}

void MainWindow::onDeleteCategory(Fl_Widget*, void* data) {
    static_cast<MainWindow*>(data)->deleteSelectedCategory();
}

#pragma once

#include "service/FinanceService.hpp"

#include <FL/Fl_Window.H>

#include <vector>

class Fl_Box;
class Fl_Browser;
class Fl_Button;
class Fl_Group;
class Fl_Tabs;
class StatisticsWidget;
class TransactionTable;

class MainWindow : public Fl_Window {
public:
    explicit MainWindow(FinanceService& service);

private:
    void resize(int x, int y, int w, int h) override;
    void layout();
    void reload();
    void addIncome();
    void addExpense();
    void editSelectedTransaction();
    void deleteSelectedTransaction();
    void addCategory();
    void deleteSelectedCategory();
    void updateDashboard();
    void updateCategoryList();

    FinanceService& service_;
    Fl_Tabs* tabs_;
    Fl_Group* dashboard_;
    Fl_Group* transactionsTab_;
    Fl_Group* categoriesTab_;
    StatisticsWidget* statistics_;
    Fl_Box* balanceBox_;
    Fl_Box* incomeBox_;
    Fl_Box* expenseBox_;
    Fl_Button* dashboardAddIncome_;
    Fl_Button* dashboardAddExpense_;
    Fl_Browser* recentBrowser_;
    Fl_Button* addIncomeButton_;
    Fl_Button* addExpenseButton_;
    Fl_Button* editButton_;
    Fl_Button* deleteButton_;
    Fl_Button* refreshTransactionsButton_;
    TransactionTable* transactionTable_;
    Fl_Button* addCategoryButton_;
    Fl_Button* deleteCategoryButton_;
    Fl_Button* refreshCategoriesButton_;
    Fl_Browser* categoryBrowser_;
    std::vector<Transaction> transactions_;
    std::vector<Category> categories_;

    static void onAddIncome(Fl_Widget*, void* data);
    static void onAddExpense(Fl_Widget*, void* data);
    static void onEdit(Fl_Widget*, void* data);
    static void onDelete(Fl_Widget*, void* data);
    static void onRefresh(Fl_Widget*, void* data);
    static void onAddCategory(Fl_Widget*, void* data);
    static void onDeleteCategory(Fl_Widget*, void* data);
};

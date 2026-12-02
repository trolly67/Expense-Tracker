#pragma once

#include "service/FinanceService.hpp"

#include <FL/Fl_Group.H>

class Fl_Browser;
class Fl_Choice;
class Fl_Box;

class StatisticsWidget : public Fl_Group {
public:
    StatisticsWidget(int x, int y, int w, int h, FinanceService& service);

    void reload();
    void resize(int x, int y, int w, int h) override;

private:
    void layout();

    FinanceService& service_;
    Fl_Choice* monthChoice_;
    Fl_Choice* yearChoice_;
    Fl_Box* incomeBox_;
    Fl_Box* expenseBox_;
    Fl_Box* balanceBox_;
    Fl_Browser* expensesBrowser_;

    static void onSelectionChanged(Fl_Widget*, void* data);
};

#pragma once

#include "service/FinanceService.hpp"

#include <FL/Fl_Window.H>

#include <string>

class Fl_Choice;
class Fl_Input;

class CategoryDialog : public Fl_Window {
public:
    explicit CategoryDialog(FinanceService& service);

    bool showModal();
    const std::string& categoryName() const;
    TransactionType categoryType() const;

private:
    void save();
    void cancel();

    FinanceService& service_;
    Fl_Input* nameInput_;
    Fl_Choice* typeChoice_;
    bool saved_;
    std::string categoryName_;
    TransactionType categoryType_;

    static void onSave(Fl_Widget*, void* data);
    static void onCancel(Fl_Widget*, void* data);
};

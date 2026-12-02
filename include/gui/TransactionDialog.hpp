#pragma once

#include "service/FinanceService.hpp"

#include <FL/Fl_Window.H>

#include <cstdint>
#include <string>

class Fl_Choice;
class Fl_Input;

class TransactionDialog : public Fl_Window {
public:
    TransactionDialog(FinanceService& service, const Transaction* transaction, TransactionType preset);

    bool showModal();
    std::int64_t amountCents() const;
    TransactionType selectedType() const;
    std::int64_t selectedCategoryId() const;
    const std::string& descriptionText() const;
    const Date& selectedDate() const;

private:
    void reloadCategories(std::int64_t preferredCategoryId);
    void save();
    void cancel();

    FinanceService& service_;
    Fl_Input* amountInput_;
    Fl_Choice* typeChoice_;
    Fl_Choice* categoryChoice_;
    Fl_Input* descriptionInput_;
    Fl_Input* dateInput_;
    std::vector<std::int64_t> categoryIds_;
    bool saved_;
    std::int64_t amountCents_;
    TransactionType selectedType_;
    std::int64_t selectedCategoryId_;
    std::string descriptionText_;
    Date selectedDate_;

    static void onTypeChanged(Fl_Widget*, void* data);
    static void onSave(Fl_Widget*, void* data);
    static void onCancel(Fl_Widget*, void* data);
};

#include "gui/TransactionDialog.hpp"

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/fl_ask.H>

#include <cctype>
#include <ctime>
#include <limits>
#include <optional>
#include <stdexcept>

namespace {

std::string todayIso() {
    const std::time_t now = std::time(nullptr);
    const std::tm local = *std::localtime(&now);
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
    return buffer;
}

std::string formatMoney(std::int64_t cents) {
    const std::int64_t whole = cents / 100;
    const int fraction = static_cast<int>(cents % 100);
    std::string value = std::to_string(whole);
    value.push_back('.');
    value.push_back(static_cast<char>('0' + fraction / 10));
    value.push_back(static_cast<char>('0' + fraction % 10));
    return value;
}

std::optional<std::int64_t> parseAmount(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }
    std::size_t index = 0;
    if (text[index] == '+') {
        ++index;
    }
    if (index >= text.size() || std::isdigit(static_cast<unsigned char>(text[index])) == 0) {
        return std::nullopt;
    }
    std::int64_t whole = 0;
    while (index < text.size() && std::isdigit(static_cast<unsigned char>(text[index])) != 0) {
        const int digit = text[index] - '0';
        if (whole > (std::numeric_limits<std::int64_t>::max() - digit) / 10) {
            return std::nullopt;
        }
        whole = whole * 10 + digit;
        ++index;
    }
    std::int64_t fraction = 0;
    int fractionDigits = 0;
    if (index < text.size() && text[index] == '.') {
        ++index;
        while (index < text.size() && std::isdigit(static_cast<unsigned char>(text[index])) != 0) {
            if (fractionDigits >= 2) {
                return std::nullopt;
            }
            fraction = fraction * 10 + (text[index] - '0');
            ++fractionDigits;
            ++index;
        }
    }
    if (index != text.size() || (whole == 0 && fraction == 0)) {
        return std::nullopt;
    }
    if (fractionDigits == 1) {
        fraction *= 10;
    }
    if (whole > (std::numeric_limits<std::int64_t>::max() - fraction) / 100) {
        return std::nullopt;
    }
    return whole * 100 + fraction;
}

std::optional<Date> parseDate(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::nullopt;
    }
    try {
        return Date(std::stoi(text.substr(0, 4)), std::stoi(text.substr(5, 2)), std::stoi(text.substr(8, 2)));
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::string menuLabel(const std::string& name) {
    std::string label;
    label.reserve(name.size());
    for (char symbol : name) {
        if (symbol == '/' || symbol == '\\' || symbol == '&') {
            label.push_back('\\');
        }
        label.push_back(symbol);
    }
    return label;
}

void centerWindow(Fl_Window& window) {
    int screenX = 0;
    int screenY = 0;
    int screenW = 0;
    int screenH = 0;
    Fl::screen_xywh(screenX, screenY, screenW, screenH);
    window.position(screenX + (screenW - window.w()) / 2, screenY + (screenH - window.h()) / 2);
}

}

TransactionDialog::TransactionDialog(FinanceService& service, const Transaction* transaction, TransactionType preset)
    : Fl_Window(460, 280, transaction == nullptr ? "Add transaction" : "Edit transaction"),
      service_(service),
      amountInput_(nullptr),
      typeChoice_(nullptr),
      categoryChoice_(nullptr),
      descriptionInput_(nullptr),
      dateInput_(nullptr),
      saved_(false),
      amountCents_(0),
      selectedType_(preset),
      selectedCategoryId_(0),
      selectedDate_(2000, 1, 1) {
    begin();
    amountInput_ = new Fl_Input(150, 20, 280, 30, "Amount");
    typeChoice_ = new Fl_Choice(150, 60, 280, 30, "Type");
    typeChoice_->add("Income");
    typeChoice_->add("Expense");
    typeChoice_->callback(onTypeChanged, this);
    categoryChoice_ = new Fl_Choice(150, 100, 280, 30, "Category");
    descriptionInput_ = new Fl_Input(150, 140, 280, 30, "Description");
    dateInput_ = new Fl_Input(150, 180, 280, 30, "Date");
    Fl_Button* saveButton = new Fl_Button(150, 230, 130, 32, "Save");
    Fl_Button* cancelButton = new Fl_Button(300, 230, 130, 32, "Cancel");
    saveButton->callback(onSave, this);
    cancelButton->callback(onCancel, this);
    end();

    const TransactionType type = transaction == nullptr ? preset : transaction->type();
    typeChoice_->value(type == TransactionType::Income ? 0 : 1);
    dateInput_->value(transaction == nullptr ? todayIso().c_str() : transaction->date().toIsoString().c_str());
    if (transaction != nullptr) {
        amountInput_->value(formatMoney(transaction->amount()).c_str());
        descriptionInput_->value(transaction->description().c_str());
        typeChoice_->deactivate();
        reloadCategories(transaction->categoryId());
    } else {
        reloadCategories(0);
    }
}

bool TransactionDialog::showModal() {
    set_modal();
    centerWindow(*this);
    show();
    while (shown()) {
        Fl::wait();
    }
    return saved_;
}

std::int64_t TransactionDialog::amountCents() const {
    return amountCents_;
}

TransactionType TransactionDialog::selectedType() const {
    return selectedType_;
}

std::int64_t TransactionDialog::selectedCategoryId() const {
    return selectedCategoryId_;
}

const std::string& TransactionDialog::descriptionText() const {
    return descriptionText_;
}

const Date& TransactionDialog::selectedDate() const {
    return selectedDate_;
}

void TransactionDialog::reloadCategories(std::int64_t preferredCategoryId) {
    categoryChoice_->clear();
    categoryIds_.clear();
    const TransactionType type = typeChoice_->value() == 0 ? TransactionType::Income : TransactionType::Expense;
    try {
        const std::vector<Category> categories = service_.getCategoriesByType(type);
        int selectedIndex = 0;
        for (const Category& category : categories) {
            categoryChoice_->add(menuLabel(category.name()).c_str());
            if (category.id() == preferredCategoryId) {
                selectedIndex = static_cast<int>(categoryIds_.size());
            }
            categoryIds_.push_back(category.id());
        }
        if (!categoryIds_.empty()) {
            categoryChoice_->value(selectedIndex);
        }
        categoryChoice_->redraw();
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
    }
}

void TransactionDialog::save() {
    const std::optional<std::int64_t> amount = parseAmount(amountInput_->value());
    if (!amount) {
        fl_alert("Enter a positive amount with at most two decimal places.");
        return;
    }
    if (categoryIds_.empty() || categoryChoice_->value() < 0 || categoryChoice_->value() >= static_cast<int>(categoryIds_.size())) {
        fl_alert("Select a category.");
        return;
    }
    const std::optional<Date> date = parseDate(dateInput_->value());
    if (!date) {
        fl_alert("Enter a date in YYYY-MM-DD format.");
        return;
    }
    amountCents_ = *amount;
    selectedType_ = typeChoice_->value() == 0 ? TransactionType::Income : TransactionType::Expense;
    selectedCategoryId_ = categoryIds_[static_cast<std::size_t>(categoryChoice_->value())];
    descriptionText_ = descriptionInput_->value();
    selectedDate_ = *date;
    saved_ = true;
    hide();
}

void TransactionDialog::cancel() {
    saved_ = false;
    hide();
}

void TransactionDialog::onTypeChanged(Fl_Widget*, void* data) {
    static_cast<TransactionDialog*>(data)->reloadCategories(0);
}

void TransactionDialog::onSave(Fl_Widget*, void* data) {
    static_cast<TransactionDialog*>(data)->save();
}

void TransactionDialog::onCancel(Fl_Widget*, void* data) {
    static_cast<TransactionDialog*>(data)->cancel();
}

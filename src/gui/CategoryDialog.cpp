#include "gui/CategoryDialog.hpp"

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/fl_ask.H>

#include <stdexcept>

namespace {

void centerWindow(Fl_Window& window) {
    int screenX = 0;
    int screenY = 0;
    int screenW = 0;
    int screenH = 0;
    Fl::screen_xywh(screenX, screenY, screenW, screenH);
    window.position(screenX + (screenW - window.w()) / 2, screenY + (screenH - window.h()) / 2);
}

}

CategoryDialog::CategoryDialog(FinanceService& service)
    : Fl_Window(420, 180, "Add category"),
      service_(service),
      nameInput_(nullptr),
      typeChoice_(nullptr),
      saved_(false),
      categoryType_(TransactionType::Expense) {
    begin();
    nameInput_ = new Fl_Input(120, 20, 270, 30, "Name");
    typeChoice_ = new Fl_Choice(120, 60, 270, 30, "Type");
    typeChoice_->add("Income");
    typeChoice_->add("Expense");
    typeChoice_->value(1);
    Fl_Button* saveButton = new Fl_Button(120, 120, 120, 32, "Save");
    Fl_Button* cancelButton = new Fl_Button(260, 120, 120, 32, "Cancel");
    saveButton->callback(onSave, this);
    cancelButton->callback(onCancel, this);
    end();
}

bool CategoryDialog::showModal() {
    set_modal();
    centerWindow(*this);
    show();
    while (shown()) {
        Fl::wait();
    }
    return saved_;
}

const std::string& CategoryDialog::categoryName() const {
    return categoryName_;
}

TransactionType CategoryDialog::categoryType() const {
    return categoryType_;
}

void CategoryDialog::save() {
    try {
        categoryName_ = normalizedCategoryName(nameInput_->value());
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
        return;
    }
    categoryType_ = typeChoice_->value() == 0 ? TransactionType::Income : TransactionType::Expense;
    try {
        const std::vector<Category> existing = service_.getCategoriesByType(categoryType_);
        for (const Category& category : existing) {
            if (category.name() == categoryName_) {
                fl_alert("Category name already exists");
                return;
            }
        }
    } catch (const std::exception& error) {
        fl_alert("%s", error.what());
        return;
    }
    saved_ = true;
    hide();
}

void CategoryDialog::cancel() {
    saved_ = false;
    hide();
}

void CategoryDialog::onSave(Fl_Widget*, void* data) {
    static_cast<CategoryDialog*>(data)->save();
}

void CategoryDialog::onCancel(Fl_Widget*, void* data) {
    static_cast<CategoryDialog*>(data)->cancel();
}

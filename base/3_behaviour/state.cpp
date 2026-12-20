#include <iostream>
#include <string>

class VendingMachine;

/* Price of a single item, in currency units. */
constexpr double ITEM_PRICE = 1.50;

class MachineState {
public:
    virtual ~MachineState() = default;
    virtual void select_item(VendingMachine* context, std::string item_code) = 0;
    virtual void insert_coin(VendingMachine* context, double amount) = 0;
    virtual void dispense_item(VendingMachine* context) = 0;
};

/*
 * Each concrete state is declared here with the three operations of the
 * MachineState interface. Their definitions live after VendingMachine,
 * because the bodies need a complete VendingMachine type.
 */
class IdleState : public MachineState {
public:
    void select_item(VendingMachine* context, std::string item_code) override;
    void insert_coin(VendingMachine* context, double amount) override;
    void dispense_item(VendingMachine* context) override;
};

class ItemSelectedState : public MachineState {
public:
    void select_item(VendingMachine* context, std::string item_code) override;
    void insert_coin(VendingMachine* context, double amount) override;
    void dispense_item(VendingMachine* context) override;
};

class HasMoneyState : public MachineState {
public:
    void select_item(VendingMachine* context, std::string item_code) override;
    void insert_coin(VendingMachine* context, double amount) override;
    void dispense_item(VendingMachine* context) override;
};

class DispensingState : public MachineState {
public:
    void select_item(VendingMachine* context, std::string item_code) override;
    void insert_coin(VendingMachine* context, double amount) override;
    void dispense_item(VendingMachine* context) override;
};

class VendingMachine {
private:
    MachineState* current_state;
    std::string selected_item;
    double inserted_amount;

public:
    VendingMachine()
        : current_state(new IdleState()), selected_item(""), inserted_amount(0.0) {}

    ~VendingMachine() {
        delete current_state;
    }

    VendingMachine(const VendingMachine&) = delete;
    VendingMachine& operator=(const VendingMachine&) = delete;

    /* Setters */
    void set_state(MachineState* state) {
        if (state == current_state) {
            return;
        }
        delete current_state;
        current_state = state;
    }

    void set_selected_item(std::string item_code) {
        selected_item = item_code;
    }

    void set_inserted_item(double amount) {
        inserted_amount = amount;
    }

    void add_inserted_amount(double amount) {
        inserted_amount += amount;
    }

    /* Getters */
    std::string get_selected_item() const {
        return selected_item;
    }

    double get_inserted_amount() const {
        return inserted_amount;
    }

    /* Methods */
    void select_item(std::string item_code) {
        current_state->select_item(this, item_code);
    }

    void insert_coin(double amount) {
        current_state->insert_coin(this, amount);
    }

    void dispense_item() {
        current_state->dispense_item(this);
    }

    void reset() {
        selected_item.clear();
        inserted_amount = 0.0;
        set_state(new IdleState());
    }
};
/* ------------------------------ IdleState ------------------------------ */

void IdleState::select_item(VendingMachine* context, std::string item_code) {
    std::cout << "Item Selected: " << item_code << std::endl;
    context->set_selected_item(item_code);
    context->set_state(new ItemSelectedState());
}

void IdleState::insert_coin(VendingMachine* /*context*/, double /*amount*/) {
    std::cout << "Please select an item before inserting coins." << std::endl;
}

void IdleState::dispense_item(VendingMachine* /*context*/) {
    std::cout << "No item selected. Nothing to dispense." << std::endl;
}

/* -------------------------- ItemSelectedState -------------------------- */

void ItemSelectedState::select_item(VendingMachine* context, std::string item_code) {
    std::cout << "Item changed to: " << item_code << std::endl;
    context->set_selected_item(item_code);
}

void ItemSelectedState::insert_coin(VendingMachine* context, double amount) {
    context->add_inserted_amount(amount);
    std::cout << "Inserted " << amount
              << ". Total: " << context->get_inserted_amount() << std::endl;
    context->set_state(new HasMoneyState());
}

void ItemSelectedState::dispense_item(VendingMachine* context) {
    std::cout << "Please insert coins for " << context->get_selected_item()
              << " (price " << ITEM_PRICE << ")." << std::endl;
}

/* ---------------------------- HasMoneyState ---------------------------- */

void HasMoneyState::select_item(VendingMachine* context, std::string item_code) {
    context->set_selected_item(item_code);
    std::cout << "Selection changed to " << item_code
              << " (inserted so far: " << context->get_inserted_amount() << ")." << std::endl;
}

void HasMoneyState::insert_coin(VendingMachine* context, double amount) {
    context->add_inserted_amount(amount);
    std::cout << "Inserted " << amount
              << ". Total: " << context->get_inserted_amount() << std::endl;
}

void HasMoneyState::dispense_item(VendingMachine* context) {
    const double inserted = context->get_inserted_amount();
    if (inserted < ITEM_PRICE) {
        std::cout << "Insufficient funds. Insert " << (ITEM_PRICE - inserted)
                  << " more." << std::endl;
        return;
    }
    context->set_state(new DispensingState());
    context->dispense_item();
}

/* --------------------------- DispensingState --------------------------- */

void DispensingState::select_item(VendingMachine* /*context*/, std::string item_code) {
    std::cout << "Dispensing in progress, cannot select " << item_code << " now." << std::endl;
}

void DispensingState::insert_coin(VendingMachine* /*context*/, double /*amount*/) {
    std::cout << "Dispensing in progress. Coins are not accepted." << std::endl;
}

void DispensingState::dispense_item(VendingMachine* context) {
    std::cout << "Dispensing " << context->get_selected_item() << std::endl;

    const double change = context->get_inserted_amount() - ITEM_PRICE;
    if (change > 0.0) {
        std::cout << "Change returned: " << change << std::endl;
    }

    context->reset();
    std::cout << "Thank you! Machine is idle." << std::endl;
}

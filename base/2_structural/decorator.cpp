#include <iostream>
#include <string>

// Base
class Coffee {
public:
    virtual std::string get_description() = 0;
    virtual double get_cost() = 0;
};

// Base Variants
class PlainCoffee : public Coffee {
public:
    std::string get_description() override {
        return "Plain Coffee";
    }

    double get_cost() override {
        return 250;
    }
};

class Latte : public Coffee {
public:
    std::string get_description() override {
        return "Coffee Latte";
    }

    double get_cost() override {
        return 300;
    }
};

// Decorator
class CoffeeDecorator : public Coffee {
protected:
    Coffee* coffee;

public:
    CoffeeDecorator(Coffee* _coffee) : coffee(_coffee) {}

    std::string get_description() override {
        return coffee->get_description();
    }

    double get_cost() override {
        return coffee->get_cost();
    }
};

// Decorator Variants
class SugarDecorator : public CoffeeDecorator {
public:
    SugarDecorator(Coffee* _coffee) : CoffeeDecorator(_coffee) {}

    std::string get_description() override {
        return coffee->get_description() + ", Milk";
    }

    double get_cost() override {
        return coffee->get_cost() + 25;
    }
};

class MilkDecorator : public CoffeeDecorator {
public:
    MilkDecorator(Coffee* _coffee) : CoffeeDecorator(_coffee) {}

    std::string get_description() override {
        return coffee->get_description() + ", Sugar";
    }

    double get_cost() override {
        return coffee->get_cost() + 50;
    }
};

int main()
{
    PlainCoffee plain_coffee;
    std::cout << plain_coffee.get_description() << " : " << plain_coffee.get_cost() << std::endl;

    Coffee* milk_coffee = new MilkDecorator(new PlainCoffee());
    std::cout << milk_coffee->get_description() << " : " << milk_coffee->get_cost() << std::endl;

    Coffee* milk_sugar_coffee = new SugarDecorator(new MilkDecorator(new PlainCoffee()));
    std::cout << milk_sugar_coffee->get_description() << " : " << milk_sugar_coffee->get_cost() << std::endl;

    return 0;
}

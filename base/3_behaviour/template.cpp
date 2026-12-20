#include <iostream>

// Abstract base class defining the template
class Beverage {
public:
    virtual ~Beverage() = default;

    // Template method: defines the fixed sequence of steps
    void prepareRecipe() {
        boilWater();
        brew();
        pourInCup();
        addCondiments();
    }

protected:
    // Common steps shared by all subclasses
    void boilWater() { std::cout << "Boiling water\n"; }

    void pourInCup() { std::cout << "Pouring into cup\n"; }

    // Steps that subclasses must customize
    virtual void brew() = 0;
    virtual void addCondiments() = 0;
};

// Derivations
class Tea : public Beverage {
protected:
    void brew() override { std::cout << "Steeping the tea\n"; }

    void addCondiments() override { std::cout << "Adding lemon\n"; }
};

class Coffee : public Beverage {
protected:
    void brew() override { std::cout << "Dripping coffee through filter\n"; }

    void addCondiments() override { std::cout << "Adding sugar and milk\n"; }
};

int main()
{
    Tea tea;
    std::cout << "Making tea:\n";
    tea.prepareRecipe();

    std::cout << "\nMaking coffee:\n";
    Coffee coffee;
    coffee.prepareRecipe();

    return 0;
}

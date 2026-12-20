#include <iostream>
#include <vector>

class SortingStrategy {
public:
    virtual void sort(std::vector<int>& arr) = 0;
};

class BubbleSort : public SortingStrategy {
public:
    void sort(std::vector<int>& arr) override {
        std::cout << "Implementing Bubble sort ..." << std::endl;
    }
};

class InsertionSort : public SortingStrategy {
public:
    void sort(std::vector<int>& arr) override {
        std::cout << "Implementing Insertion sort ..." << std::endl;
    }
};

class SortingStrategyService {
private:
    SortingStrategy* strategy = nullptr;

public:
    SortingStrategyService(SortingStrategy* _strategy) : strategy(_strategy) {}

    void set_strategy(SortingStrategy* strategy) {
        this->strategy = strategy;
    }

    void use_strategy(std::vector<int>& arr) const {
        strategy->sort(arr);
    }
};

int main()
{
    std::vector<int> arr{1, 2, 3};

    SortingStrategyService* service = new SortingStrategyService(new InsertionSort());
    service->use_strategy(arr);

    return 0;
}
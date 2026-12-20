#include <iostream>
#include <string>

class Vehicle {
public:
    virtual void print_vehicle() = 0;

    virtual ~Vehicle() = default;
};

class TwoWheeler : public Vehicle {
public:
    void print_vehicle() override {
        std::cout << "Two Wheeler" << std::endl;
    }
};

class FourWheeler : public Vehicle {
public:
    void print_vehicle() override {
        std::cout << "Four Wheeler" << std::endl;
    }
};

class VehicleFactory {
private:
    std::unique_ptr<Vehicle> vehicle = nullptr;

public:
    Vehicle* get_instance(const std::string type) {
        if (type == "TwoWheeler") {
            vehicle = std::make_unique<TwoWheeler>();
        }
        else if (type == "FourWheeler") {
            vehicle = std::make_unique<FourWheeler>();
        }
        else {
            std::cout << "Cannot map the type: " << type << " with any object type" << std::endl;
        }

        return vehicle.get();
    }
};

int main()
{
    VehicleFactory factory;
    auto vehicle = factory.get_instance("TwoWheeler");
    vehicle->print_vehicle();

    return 0;
}

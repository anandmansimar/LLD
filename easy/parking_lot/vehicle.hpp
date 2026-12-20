#include <iostream>
#include <string>

#include <person.hpp>


enum class VehicleType : uint8_t {
    CAR,
    BIKE,
    TRUCK
};

class VehicleInterface {
protected:
    Person owner;
    std::string vehicle_number;
    VehicleType vehicle_type;

public:
    VehicleInterface(const Person& _owner, const std::string& _number, const VehicleType _type)
        : owner(_owner)
        , vehicle_number(_number)
        , vehicle_type(_type)
    {}

    Person get_owner() const {
        return owner;
    }

    std::string get_vehicle_number() const {
        return vehicle_number;
    }

    VehicleType get_vehicle_type() const {
        return vehicle_type;
    };
};

class Car : public VehicleInterface {
public:
    Car(const Person& _owner, const std::string& _number)
        : VehicleInterface(_owner, _number, VehicleType::CAR)
    {}
};

class Truck : public VehicleInterface {
public:
    Truck(const Person& _owner, const std::string& _number)
        : VehicleInterface(_owner, _number, VehicleType::TRUCK)
    {}
};

class Bike : public VehicleInterface {
public:
    Bike(const Person& _owner, const std::string& _number)
        : VehicleInterface(_owner, _number, VehicleType::BIKE)
    {}
};

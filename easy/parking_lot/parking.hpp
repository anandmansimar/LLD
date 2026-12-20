#include <iostream>
#include <string>
#include <vector>

#include <vehicle.hpp>


class ParkingSpot {
private:
    uint64_t parking_id;
    bool is_occupied = false;
    VehicleType vehicle_supported;
    VehicleInterface* vehicle = nullptr;

public:
    ParkingSpot(uint64_t _id, VehicleType vehicle_supported, VehicleInterface* const vehicle)
        : parking_id(_id)
        , vehicle_supported(vehicle_supported)
        , vehicle(vehicle)
    {}

    
};

class ParkingFloor {};

class Parking {};
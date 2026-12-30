
#include <iostream>
#include <cstdint>
#include <memory>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <string>
#include <optional>
#include <stdexcept>
#include <utility>


// ==================================================
// Vehicle
// ==================================================

enum class VehicleType : uint16_t {
    Unicycle,
    Bicycle,
    MotorBike,
    Car,
    LightTruck,
    HeavyTruck,
    COUNT
};

constexpr size_t VEHICLE_TYPE_COUNT = static_cast<size_t>(VehicleType::COUNT);

class Vehicle {
protected:
    std::string owner_name;
    std::string company;
    std::string model;
    std::string number_plate;

    VehicleType vehicle_type;

    explicit Vehicle(const VehicleType type)
        : vehicle_type(type)
    {}

public:
    virtual ~Vehicle() = default;

    Vehicle(const Vehicle&) = default;
    Vehicle& operator=(const Vehicle&) = default;

    void set_owner_name(const std::string& name) {
        owner_name = name;
    }

    void set_company(const std::string& company) {
        this->company = company;
    }

    void set_model(const std::string& model) {
        this->model = model;
    }

    void set_number_plate(const std::string& plate) {
        number_plate = plate;
    }

    VehicleType get_vehicle_type() const {
        return vehicle_type;
    }

    const std::string& get_number_plate() const {
        return number_plate;
    }
};


class Unicycle : public Vehicle {
public:
    Unicycle() : Vehicle(VehicleType::Unicycle) {}
};


class Bicycle : public Vehicle {
public:
    Bicycle() : Vehicle(VehicleType::Bicycle) {}
};


class MotorBike : public Vehicle {
public:
    MotorBike() : Vehicle(VehicleType::MotorBike) {}
};


class Car : public Vehicle {
public:
    Car() : Vehicle(VehicleType::Car) {}
};


class LightTruck : public Vehicle {
public:
    LightTruck() : Vehicle(VehicleType::LightTruck) {}
};


class HeavyTruck : public Vehicle {
public:
    HeavyTruck() : Vehicle(VehicleType::HeavyTruck) {}
};


// ==================================================
// Vehicle Builder
// ==================================================

template <typename T>
class VehicleBuilder {
private:
    std::unique_ptr<T> vehicle = std::make_unique<T>();

public:
    VehicleBuilder& set_owner_name(const std::string& name) {
        vehicle->set_owner_name(name);
        return *this;
    }

    VehicleBuilder& set_company(const std::string& company) {
        vehicle->set_company(company);
        return *this;
    }

    VehicleBuilder& set_model(const std::string& model) {
        vehicle->set_model(model);
        return *this;
    }

    VehicleBuilder& set_number_plate(const std::string& plate) {
        vehicle->set_number_plate(plate);
        return *this;
    }

    std::shared_ptr<Vehicle> build() {
        if (!vehicle) {
            throw std::logic_error("Vehicle already built");
        }

        return std::shared_ptr<Vehicle>(std::move(vehicle));
    }
};


// ==================================================
// Parking Spot
// ==================================================

class ParkingSpot {
private:
    uint32_t floor_no;
    uint64_t parking_no;
    VehicleType vehicle_type;
    std::shared_ptr<Vehicle> vehicle = nullptr;

public:
    ParkingSpot(
        const uint32_t floor_no,
        const uint64_t parking_no,
        const VehicleType vehicle_type
    )
        : floor_no(floor_no)
        , parking_no(parking_no)
        , vehicle_type(vehicle_type)
    {}

    uint32_t get_floor_no() const {
        return floor_no;
    }

    uint64_t get_parking_no() const {
        return parking_no;
    }

    VehicleType get_vehicle_type() const {
        return vehicle_type;
    }

    bool is_reserved() const {
        return vehicle != nullptr;
    }

    void vacate() {
        vehicle.reset();
    }

    bool reserve(const std::shared_ptr<Vehicle>& vehicle) {
        if (!vehicle || is_reserved()) {
            return false;
        }

        this->vehicle = vehicle;
        return true;
    }

    std::shared_ptr<Vehicle> get_vehicle() const {
        return vehicle;
    }
};


// ==================================================
// Parking Floor
// ==================================================

class ParkingFloor {
private:
    uint32_t floor_no;
    bool is_floor_working = true;

    uint64_t parking_no = 1;
    std::vector<std::shared_ptr<ParkingSpot>> parking_spots;

    // VehicleType -> Indices of corresponding spots in parking_spots.
    std::unordered_map<VehicleType, std::vector<size_t>>
        parking_spots_map;

public:
    explicit ParkingFloor(const uint32_t floor_no)
        : floor_no(floor_no)
    {}

    void set_floor_working(const bool working) {
        is_floor_working = working;
    }

    uint32_t get_floor_no() const {
        return floor_no;
    }

    bool is_working() const {
        return is_floor_working;
    }

    void add_spot(const VehicleType type) {
        if (static_cast<size_t>(type) >= VEHICLE_TYPE_COUNT) {
            throw std::invalid_argument("Invalid vehicle type");
        }

        auto spot = std::make_shared<ParkingSpot>(floor_no, parking_no++, type);

        // Maintain the index for this vehicle type.
        parking_spots_map[type].push_back(parking_spots.size());
        parking_spots.push_back(std::move(spot));
    }

    // Retrieve an available spot of an exact vehicle type.
    std::shared_ptr<ParkingSpot> get_available_spot(const VehicleType vehicle_type) const {
        const auto it = parking_spots_map.find(vehicle_type);

        if (it == parking_spots_map.end()) {
            return nullptr;
        }

        // Iterate only over spots belonging to this vehicle type.
        for (const size_t index : it->second) {
            const auto& spot = parking_spots[index];
            if (spot && !spot->is_reserved()) {
                return spot;
            }
        }

        return nullptr;
    }

    void clear_spots() {
        parking_spots.clear();
        parking_spots_map.clear();
        parking_no = 1;
    }
};


// ==================================================
// Parking Strategy
// ==================================================

class ParkingStrategy {
public:
    virtual ~ParkingStrategy() = default;

    virtual std::shared_ptr<ParkingSpot> get_parking_spot(
        const std::vector<ParkingFloor>& parking_floors,
        const std::shared_ptr<Vehicle>& vehicle
    ) = 0;
};


// ==================================================
// Best Fit Parking Strategy
// ==================================================

class BestFitParkingStrategy : public ParkingStrategy {
public:
    std::shared_ptr<ParkingSpot> get_parking_spot(
        const std::vector<ParkingFloor>& parking_floors,
        const std::shared_ptr<Vehicle>& vehicle
    ) override {

        if (!vehicle) {
            return nullptr;
        }

        const size_t required_type = static_cast<size_t>(vehicle->get_vehicle_type());

        // Search from the smallest compatible type upwards.
        for (size_t type = required_type; type < VEHICLE_TYPE_COUNT; ++type) {
            const auto current_type = static_cast<VehicleType>(type);
            // Search across operational floors.
            for (const auto& floor : parking_floors) {
                if (!floor.is_working()) {
                    continue;
                }

                auto spot = floor.get_available_spot(current_type);
                if (spot) {
                    return spot;
                }
            }
        }

        return nullptr;
    }
};


// ==================================================
// Strict Fit Parking Strategy
// ==================================================

class StrictFitParkingStrategy : public ParkingStrategy {
public:
    std::shared_ptr<ParkingSpot> get_parking_spot(
        const std::vector<ParkingFloor>& parking_floors,
        const std::shared_ptr<Vehicle>& vehicle
    ) override {

        if (!vehicle) {
            return nullptr;
        }

        const VehicleType required_type = vehicle->get_vehicle_type();

        // Search only for the exact vehicle type.
        for (const auto& floor : parking_floors) {
            if (!floor.is_working()) {
                continue;
            }
            
            auto spot = floor.get_available_spot(required_type);
            if (spot) {
                return spot;
            }
        }

        return nullptr;
    }
};


// ==================================================
// Ticket
// ==================================================

class Ticket {
private:
    uint64_t ticket_id;
    std::chrono::system_clock::time_point issue_timestamp;
    std::shared_ptr<Vehicle> vehicle;
    std::shared_ptr<ParkingSpot> parking_spot;

public:
    Ticket(
        const uint64_t ticket_id,
        const std::shared_ptr<Vehicle>& vehicle,
        const std::shared_ptr<ParkingSpot>& parking_spot
    )
        : ticket_id(ticket_id)
        , issue_timestamp(std::chrono::system_clock::now())
        , vehicle(vehicle)
        , parking_spot(parking_spot)
    {}

    uint64_t get_ticket_id() const {
        return ticket_id;
    }

    std::shared_ptr<Vehicle> get_vehicle() const {
        return vehicle;
    }

    std::shared_ptr<ParkingSpot> get_parking_spot() const {
        return parking_spot;
    }

    uint64_t get_issue_timestamp_seconds() const {
        std::chrono::seconds ts_seconds =
            std::chrono::duration_cast<std::chrono::seconds>(issue_timestamp.time_since_epoch());
        return static_cast<uint64_t>(ts_seconds.count());
    }

    uint64_t get_time_elapsed_seconds() const {
        std::chrono::duration time_delta = (std::chrono::system_clock::now() - issue_timestamp);
        std::chrono::seconds ts_seconds = std::chrono::duration_cast<std::chrono::seconds>(time_delta);
        return static_cast<uint64_t>(ts_seconds.count());
    }
};


// ==================================================
// Parking Lot (Facade)
// ==================================================

class ParkingLot {
private:
    std::vector<ParkingFloor> parking_floors;

    std::unique_ptr<ParkingStrategy> strategy = nullptr;

    uint64_t ticket_id = 1;

    std::unordered_map<uint64_t, std::unique_ptr<Ticket>>
        tickets_map;

public:
    ParkingLot(
        std::vector<ParkingFloor> parking_floors,
        std::unique_ptr<ParkingStrategy> parking_strategy
    )
        : parking_floors(std::move(parking_floors))
        , strategy(std::move(parking_strategy))
    {
        if (!strategy) {
            throw std::invalid_argument("Parking strategy cannot be null");
        }
    }

    void set_parking_strategy(std::unique_ptr<ParkingStrategy> strategy) {
        if (!strategy) {
            throw std::invalid_argument("Parking strategy cannot be null");
        }

        this->strategy = std::move(strategy);
    }

    void set_parking_spots(const std::vector<ParkingSpot>& parking_spots) {
        for (auto& floor : parking_floors) {
            floor.clear_spots();
        }

        for (const auto& spot : parking_spots) {
            for (auto& floor : parking_floors) {
                if (floor.get_floor_no() == spot.get_floor_no()) {
                    floor.add_spot(spot.get_vehicle_type());
                    break;
                }
            }
        }
    }

    void set_floor_working(const uint32_t floor_no, const bool is_working) {
        for (auto& floor : parking_floors) {
            if (floor.get_floor_no() == floor_no) {
                floor.set_floor_working(is_working);
                return;
            }
        }
    }

    std::optional<uint64_t> park(const std::shared_ptr<Vehicle>& vehicle) {
        if (!vehicle || !strategy) {
            return std::nullopt;
        }

        if (static_cast<size_t>(vehicle->get_vehicle_type()) >= VEHICLE_TYPE_COUNT) {
            return std::nullopt;
        }

        // Delegate spot selection to the configured strategy.
        auto parking_spot = strategy->get_parking_spot(parking_floors, vehicle);

        if (!parking_spot) {
            return std::nullopt;
        }

        // Reserve the selected spot.
        if (!parking_spot->reserve(vehicle)) {
            return std::nullopt;
        }

        const uint64_t current_ticket_id = ticket_id++;
        auto ticket = std::make_unique<Ticket>(current_ticket_id, vehicle, parking_spot);
        tickets_map.emplace(current_ticket_id, std::move(ticket));

        return current_ticket_id;
    }

    bool unpark(const uint64_t ticket_id) {
        const auto it = tickets_map.find(ticket_id);
        if (it == tickets_map.end()) {
            return false;
        }

        auto parking_spot = it->second->get_parking_spot();
        if (!parking_spot || !parking_spot->is_reserved()) {
            return false;
        }

        // Release the parking spot.
        parking_spot->vacate();
        // Remove the active ticket.
        tickets_map.erase(it);

        return true;
    }

    const Ticket* get_ticket(const uint64_t ticket_id) const {
        const auto it = tickets_map.find(ticket_id);
        if (it == tickets_map.end()) {
            return nullptr;
        }

        return it->second.get();
    }

    size_t get_active_ticket_count() const {
        return tickets_map.size();
    }
};


// ==================================================
// Main
// ==================================================

int main() {

    std::vector<ParkingFloor> floors;

    floors.emplace_back(0);
    floors.emplace_back(1);

    // Floor 0
    floors[0].add_spot(VehicleType::MotorBike);
    floors[0].add_spot(VehicleType::Car);
    floors[0].add_spot(VehicleType::LightTruck);

    // Floor 1
    floors[1].add_spot(VehicleType::Car);
    floors[1].add_spot(VehicleType::HeavyTruck);

    ParkingLot parking_lot(
        std::move(floors),
        std::make_unique<BestFitParkingStrategy>()
    );

    auto vehicle = VehicleBuilder<HeavyTruck>()
        .set_owner_name("Mansimar Anand")
        .set_company("Hyundai")
        .set_model("XLI")
        .set_number_plate("PB01AB1234")
        .build();

    auto ticket_id = parking_lot.park(vehicle);

    if (!ticket_id) {

        std::cout << "Parking unavailable\n";

        return 0;
    }

    const Ticket* ticket = parking_lot.get_ticket(*ticket_id);

    std::cout << "Ticket ID: "
              << ticket->get_ticket_id()
              << '\n';

    std::cout << "Floor: "
              << ticket->get_parking_spot()->get_floor_no()
              << '\n';

    std::cout << "Parking Spot: "
              << ticket->get_parking_spot()->get_parking_no()
              << '\n';

    std::cout << "Time elapsed: "
              << ticket->get_time_elapsed_seconds()
              << " seconds\n";

    if (parking_lot.unpark(*ticket_id)) {

        std::cout << "Vehicle successfully unparked\n";
    }

    return 0;
}

#include <cstdint>
#include <iostream>
#include <unordered_map>

#include <parking.hpp>
#include <vehicle.hpp>


class Ticket {
private:
    uint64_t ticket_no;
    uint64_t ticket_timestamp;
    VehicleInterface* vehicle = nullptr;
    ParkingSpot* parking_spot = nullptr;

public:
    Ticket(const uint64_t _ticket_no, const uint64_t _ticket_timestamp, VehicleInterface* const _vehicle, ParkingSpot* const _spot)
        : ticket_no(_ticket_no)
        , ticket_timestamp(_ticket_timestamp)
        , vehicle(_vehicle)
        , parking_spot(_spot)
    {}

    ~Ticket() {
        delete vehicle;
    }

    static Ticket* generate_ticket(VehicleInterface* const vehicle, ParkingSpot* const spot) {
        return new Ticket(static_cast<uint64_t>(rand()), static_cast<uint64_t>(rand()), vehicle, spot);
    }

    uint64_t get_ticket_no() const {
        return this->ticket_no;
    }

    uint64_t get_ticket_timestamp() const {
        return this->ticket_timestamp;
    }

    VehicleInterface* get_vehicle() const {
        return this->vehicle;
    }
};

class TicketFeeCalculationStrategy {
public:
    virtual double calculate(Ticket* const ticket) = 0;
};

class TimeBasedFeeStrategy : public TicketFeeCalculationStrategy {
public:
    double calculate(Ticket* const ticket) {
        uint64_t time_now = rand();
        return (time_now - ticket->get_ticket_timestamp()) * 0.1;
    }
};

class VehicleBasedFeeStrategy : public TicketFeeCalculationStrategy {
public:
    double calculate(Ticket* const ticket) {
        switch (ticket->get_vehicle()->get_vehicle_type()) {
            case VehicleType::CAR:
                return 10.0;
            case VehicleType::BIKE:
                return 5.00;
            case VehicleType::TRUCK:
                return 20.00;
        }

        return 0.0;
    }
};

class TicketingSystem {
private:
    TicketFeeCalculationStrategy* fee_strategy = nullptr;
    std::unordered_map<uint64_t, Ticket*> ticket_cache;

    Ticket* find_ticket(const uint64_t ticket_no) {
        if (ticket_cache.find(ticket_no) == ticket_cache.end()) {
            return nullptr;
        }
        return ticket_cache[ticket_no];
    }

public:
    TicketingSystem(TicketFeeCalculationStrategy* const fee_strategy)
        : fee_strategy(fee_strategy)
    {}

    Ticket* generate_ticket(VehicleInterface* const vehicle) {
        Ticket* ticket = Ticket::generate_ticket(vehicle);
        ticket_cache[ticket->get_ticket_no()] = ticket;
        return ticket;
    }

    double settle_ticket(const uint64_t ticket_no) {
        Ticket* ticket = find_ticket(ticket_no);
        if (ticket == nullptr) {
            return 0.0;
        }

        return fee_strategy->calculate(ticket);
    }

    bool close_ticket(const uint64_t ticket_no) {
        Ticket* ticket = find_ticket(ticket_no);
        if (ticket == nullptr) {
            return false;
        }

       ticket_cache.erase(ticket_no);
       return true; 
    }
};

#include <iostream>
#include <cstdlib>
#include <vector>
#include <set>
#include <mutex>
#include <condition_variable>
#include <thread>


class LimitSensor {
private:
    uint32_t max_weight_capacity;
    uint16_t max_people_capacity;

public:
    explicit LimitSensor(
            const uint32_t max_weight_capacity,
            const uint16_t max_people_capacity)
        : max_weight_capacity(max_weight_capacity)
        , max_people_capacity(max_people_capacity)
    {}

    const uint32_t get_max_weight_capacity() const { return max_weight_capacity; }
    const uint16_t get_max_people_capacity() const { return max_people_capacity; }

    const bool is_safe(const uint32_t curr_weight_total, const uint16_t curr_people_count) const {
        return (curr_weight_total <= max_weight_capacity && curr_people_count <= max_people_capacity);
    }
};

class Person {
private:
    std::string name;
    uint16_t weight_in_kg;

public:
    Person(std::string name, const uint16_t weight_in_kg)
        : name(std::move(name))
        , weight_in_kg(weight_in_kg)
    {}

    const std::string get_name() const { return name; }
    const uint16_t get_weight() const { return weight_in_kg; }
};

class Floor {
private:
    int16_t floor_no;

public:
    explicit Floor(const int16_t floor_no)
        : floor_no(floor_no)
    {}

    const int16_t get_floor_no() const { return floor_no; }
};

class ElevatorConfiguration {
private:
    std::function<bool(const Floor&, const Floor&)> Comparator = [] (const Floor& f_a, const Floor& f_b) {
        return (f_a.get_floor_no() < f_b.get_floor_no());
    };

    std::set<Floor, decltype(Comparator)> floors;

public:
    ElevatorConfiguration()
        : floors(Comparator)
    {}

    bool add_floor(Floor& floor) {
        floors.insert(floor);
        return true;
    }

    const bool floor_exists(const Floor& floor) const {
        return floors.find(floor) != floors.end();
    }
};

class Elevator {
private:
    LimitSensor limit_sensor;
    ElevatorConfiguration elevator_config;

    // state variables
    uint16_t curr_people_count = 0;
    uint32_t curr_weight_total = 0;

    // action variables
    std::function<bool(const Floor&, const Floor&)> Comparator = [] (const Floor& f_a, const Floor& f_b) {
        return (f_a.get_floor_no() < f_b.get_floor_no());
    };

    enum class Motion : uint8_t { UP, DOWN };

    int16_t curr_floor_no = 0;
    Motion curr_motion = Motion::UP;

    std::unordered_map<Motion, std::set<Floor, decltype(Comparator)>> selected_floors;
    std::unordered_map<int16_t, std::vector<Person>> elevator_state;

    // concurrency
    bool stopping = false;
    std::mutex mtx;
    std::condition_variable cv;
    std::thread worker;

public:
    explicit Elevator (LimitSensor& limit_sensor, ElevatorConfiguration& elevator_config)
        : limit_sensor(std::move(limit_sensor))
        , elevator_config(std::move(elevator_config))
    {
        selected_floors[Motion::UP] = std::set<Floor, decltype(Comparator)>(Comparator);
        selected_floors[Motion::DOWN] = std::set<Floor, decltype(Comparator)>(Comparator);
        worker = std::thread(&Elevator::lift_motion, this);
    }

    ~Elevator() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stopping = true;
        }
        cv.notify_one();
        if (worker.joinable()) {
            worker.join();
        }
    }

    const bool has_pending_requests() {
        return (!selected_floors[Motion::UP].empty() || !selected_floors[Motion::DOWN].empty());
    }

    bool press_button(const Floor floor, const std::vector<Person>& persons) {
        std::lock_guard<std::mutex> lock(mtx);

        if (!elevator_config.floor_exists(floor)) [[unlikely]] {
            std::cout << "The mentioned floor: " << floor.get_floor_no() << " doesn't exist\n";
            return false;
        }

        // Assuming every user press the button when they enter the lift
        auto temp_people_count = curr_people_count + persons.size();
        auto temp_weight_total = curr_weight_total;
        for (const auto person : persons) {
            temp_weight_total += person.get_weight();
        }

        if (!limit_sensor.is_safe(temp_weight_total, temp_people_count)) {
            std::cout << "List capacity full, try next round\n";
            return false;
        }

        // update state variables
        curr_people_count = temp_people_count;
        curr_weight_total = temp_weight_total;

        // update action variables
        if (curr_floor_no >= floor.get_floor_no()) {
            selected_floors[Motion::DOWN].insert(floor);
        }
        else {
            selected_floors[Motion::UP].insert(floor);
        }

        for (const auto& person : persons) {
            elevator_state[floor.get_floor_no()].push_back(person);
        }

        // update direction
        if (curr_motion == Motion::UP && selected_floors[Motion::UP].empty()) {
            curr_motion = Motion::DOWN;
        }
        else if (curr_motion == Motion::DOWN && selected_floors[Motion::DOWN].empty()) {
            curr_motion = Motion::UP;
        }

        cv.notify_one();
        return true;
    }

    void lift_motion() {
        while (true) {
            std::unique_lock<std::mutex> lock(mtx);

            cv.wait(lock, [this] {
                return stopping || has_pending_requests();
            });

            if (stopping && !has_pending_requests()) {
                return;
            }

            if (selected_floors[curr_motion].empty()) {
                curr_motion = (curr_motion == Motion::UP) ? Motion::DOWN : Motion::UP;
            }

            auto& curr_floors = selected_floors[curr_motion];

            switch (curr_motion) {
                case Motion::UP: {
                    while (!curr_floors.empty()) {
                        curr_floor_no = curr_floors.begin()->get_floor_no();
                        curr_people_count -= elevator_state[curr_floor_no].size();
                        for (const auto& people : elevator_state[curr_floor_no]) {
                            curr_weight_total -= people.get_weight();
                        }
                        
                        // erase gracefully
                        curr_floors.erase(curr_floors.begin());
                        elevator_state.erase(curr_floor_no);
                    }
                    break;
                }
                case Motion::DOWN: {
                    while (!curr_floors.empty()) {
                        curr_floor_no = curr_floors.rbegin()->get_floor_no();
                        curr_people_count -= elevator_state[curr_floor_no].size();
                        for (const auto& people : elevator_state[curr_floor_no]) {
                            curr_weight_total -= people.get_weight();
                        }
                        
                        // erase gracefully
                        curr_floors.erase(std::prev(curr_floors.end()));
                        elevator_state.erase(curr_floor_no);
                    }
                    break;
                }
                default: {
                    std::cout << "Unknown motion value, halting the elevator\n";
                    return;
                }
            }

            lock.unlock();
        }

        return;
    }
};

void submit_request(
    Elevator& elevator,
    const Floor& floor,
    const std::vector<Person>& persons)
{
    std::cout << "\n----------------------------------------\n";
    std::cout << "Elevator request: Floor " << floor.get_floor_no() << '\n';

    std::cout << "Passengers:\n";

    uint32_t total_weight = 0;

    for (const auto& person : persons) {
        std::cout << "  - " << person.get_name()
                  << " (" << person.get_weight() << " kg)\n";

        total_weight += person.get_weight();
    }

    std::cout << "Total passengers: " << persons.size() << '\n';
    std::cout << "Total weight: " << total_weight << " kg\n";

    if (elevator.press_button(floor, persons)) {
        std::cout << "[ACCEPTED] Request registered successfully.\n";
    }
    else {
        std::cout << "[REJECTED] Elevator request could not be registered.\n";
    }
}

int main()
{
    std::cout << "========================================\n";
    std::cout << "          ELEVATOR SIMULATION           \n";
    std::cout << "========================================\n";

    // 1. Configure elevator capacity
    constexpr uint32_t MAX_WEIGHT = 1000;
    constexpr uint16_t MAX_PEOPLE = 10;

    LimitSensor limit_sensor(MAX_WEIGHT, MAX_PEOPLE);

    std::cout << "\n[CONFIGURATION]\n";
    std::cout << "Maximum weight capacity : " << MAX_WEIGHT << " kg\n";
    std::cout << "Maximum people capacity : " << MAX_PEOPLE << '\n';

    // 2. Configure available floors
    ElevatorConfiguration elevator_config;

    std::cout << "\n[BUILDING CONFIGURATION]\n";

    for (int16_t i = 0; i <= 10; ++i) {
        Floor floor(i);
        elevator_config.add_floor(floor);

        std::cout << "Registered floor: " << i << '\n';
    }

    // 3. Initialise elevator
    std::cout << "\n[INITIALISING ELEVATOR]\n";

    Elevator elevator(limit_sensor, elevator_config);

    std::cout << "Elevator initialised successfully.\n";
    std::cout << "Initial floor: 0\n";
    std::cout << "Initial direction: UP\n";

    // 4. Create passengers
    Person p1("Alice", 65);
    Person p2("Bob", 80);
    Person p3("Charlie", 75);
    Person p4("David", 90);
    Person p5("Emma", 55);

    // 5. Submit initial requests
    std::cout << "\n========================================\n";
    std::cout << "           INITIAL REQUESTS             \n";
    std::cout << "========================================\n";

    submit_request(elevator, Floor(3), {p1, p2});
    submit_request(elevator, Floor(5), {p3});
    submit_request(elevator, Floor(7), {p4, p5});

    // Allow elevator to process requests
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 6. Submit additional requests
    std::cout << "\n========================================\n";
    std::cout << "          ADDITIONAL REQUESTS           \n";
    std::cout << "========================================\n";

    submit_request(elevator, Floor(2), {p1});
    submit_request(elevator, Floor(8), {p2});

    // Allow elevator to process requests
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // 7. Test invalid floor
    std::cout << "\n========================================\n";
    std::cout << "             INVALID REQUEST            \n";
    std::cout << "========================================\n";

    submit_request(elevator, Floor(15), {p3});

    std::cout << "\n========================================\n";
    std::cout << "          SIMULATION COMPLETED          \n";
    std::cout << "========================================\n";

    return 0;
}

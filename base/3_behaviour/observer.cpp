#include <iostream>
#include <vector>
#include <string>

class Observer {
public:
    virtual void update(const std::string& weather) = 0;
};

class TVDisplay : public Observer {
public:
    void update(const std::string& weather) override {
        std::cout << "TV Display : " << weather << std::endl;
    };
};

class MobileDisplay : public Observer {
public:
    void update(const std::string& weather) override {
        std::cout << "Mobile Display : " << weather << std::endl;
    };
};

class WeatherStation {
private:
    std::string weather;
    std::vector<Observer*> observers;

    void notify_all() {
        for (const auto observer : observers) {
            observer->update(weather);
        }
    }

public:
    void add_observer(Observer* observer) {
        observers.push_back(observer);
    }

    void set_weather(const std::string& weather) {
        this->weather = weather;
        notify_all();
    }
};

int main()
{
    WeatherStation* weather_station = new WeatherStation();
    weather_station->add_observer(new MobileDisplay());
    weather_station->add_observer(new TVDisplay());

    // Simulating weather change
    weather_station->set_weather("Sunny");

    return 0;
}

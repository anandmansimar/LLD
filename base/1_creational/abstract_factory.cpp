#include <iostream>

// Base Abstract
class Engine {
public:
    virtual void start() = 0;

    virtual ~Engine() = default;
};

class GearBox {
public:
    virtual void shift() = 0;

    virtual ~GearBox() = default;
};

// Derivations
class BmwEngine : public Engine {
public:
    void start() override { std::cout << "BMW Engine" << std::endl; }
};

class AudiEngine : public Engine {
public:
    void start() override { std::cout << "Audi Engine" << std::endl; }
};

class BmwGearBox : public GearBox {
public:
    void shift() override { std::cout << "BMW Gearbox" << std::endl; }
};

class AudiGearBox : public GearBox {
public:
    void shift() override { std::cout << "Audi Gearbox" << std::endl; }
};

class CarFactory {
public:
    virtual std::unique_ptr<Engine> create_engine() = 0;
    virtual std::unique_ptr<GearBox> create_gearbox() = 0;

    virtual ~CarFactory() = default;
};

class BmwCarFactory : public CarFactory {
public:
    std::unique_ptr<Engine> create_engine() { return std::make_unique<BmwEngine>(); }
    std::unique_ptr<GearBox> create_gearbox() { return std::make_unique<BmwGearBox>(); }
};

class AudiCarFactory : public CarFactory {
public:
    std::unique_ptr<Engine> create_engine() { return std::make_unique<AudiEngine>(); }
    std::unique_ptr<GearBox> create_gearbox() { return std::make_unique<AudiGearBox>(); }
};

int main()
{
    std::unique_ptr<CarFactory> factory = std::make_unique<BmwCarFactory>();
    auto engine = factory->create_engine();
    auto gearbox = factory->create_gearbox();

    engine->start();
    gearbox->shift();

    return 0;
}

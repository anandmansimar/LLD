#include <iostream>
#include <memory>


class Light {
public:
    void turn_on() { std::cout << "Turn On Light" << std::endl; }

    void turn_off() { std::cout << "Turn Off Light" << std::endl; }
};

class Command {
public:
    virtual void execute() = 0;

    virtual ~Command() = default;
};

class TurnOnCommand : public Command {
private:
    Light light;

public:
    TurnOnCommand(Light& _light)
        : light(std::move(_light))
    {}

    void execute() override { light.turn_on(); }
};

class TurnOffCommand : public Command {
private:
    Light light;

public:
    TurnOffCommand(Light& _light)
        : light(std::move(_light))
    {}

    void execute() override { light.turn_off(); }
};

class CommandControl {
private:
    std::unique_ptr<Command> slot;

public:
    void set_command(std::unique_ptr<Command> command) { slot = std::move(command); }

    void execute() {
        if (slot) slot->execute();
    }
};

int main()
{
    Light light;
    CommandControl control;
    
    control.set_command(std::make_unique<TurnOnCommand>(light));
    control.execute();

    control.set_command(std::make_unique<TurnOffCommand>(light));
    control.execute();

    return 0;
}

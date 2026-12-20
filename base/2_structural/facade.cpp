#include <iostream>

class CPU {
public:
    void start() { std::cout << "CPU started" << std::endl; }
};

class Memory {
public:
    void load() { std::cout << "Memory loaded" << std::endl; }
};

class HardDrive {
public:
    void read() { std::cout << "Hard drive reading" << std::endl; }
};

// Facade pattern is structural design pattern providing a simple
// interface to a complex sub-system
class Computer {
protected:
    CPU cpu;
    Memory memory;
    HardDrive hard_drive;

public:
    void start() {
        cpu.start();
        memory.load();
        hard_drive.read();
    }
};

int main()
{
    Computer computer;
    computer.start();

    return 0;
}

#include <iostream>

enum class Gender : uint8_t {
    MALE,
    FEMALE,
    OTHERS
};

class Person {
private:
    std::string name;
    uint32_t age;
    Gender gender;

public:
    Person(const std::string& _name, const uint32_t _age, const Gender _gender)
        : name(_name)
        , age(_age)
        , gender(_gender)
    {}
};

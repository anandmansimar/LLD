#include <iostream>
#include <string>
#include <cstdint>

class Person {
private:
    std::string name;
    std::string email;
    uint16_t age = 0;
    std::string address;
    std::string spouse_name;
    std::string parent_name;

public:
    Person() = default;

    // setters
    void set_name(const std::string& name) { this->name = name; }
    void set_email(const std::string& email) { this->email = email; }
    void set_age(const uint16_t age) { this->age = age; }
    void set_address(const std::string& address) { this->address = address; }
    void set_spouse_name(const std::string& spouse_name) { this->spouse_name = spouse_name; }
    void set_parent_name(const std::string& parent_name) { this->parent_name = parent_name; }

    void print() { std::cout << "Name: [" << name << "] Email: [" << email << "] Age: [" << age << "] Address: [" << address << "]" << std::endl; }
};

class PersonBuilder {
private:
    Person person;

public:
    PersonBuilder& name(const std::string& name) { person.set_name(name); return *this; }
    PersonBuilder& email(const std::string& email) { person.set_email(email); return *this; }
    PersonBuilder& age(const uint16_t age) { person.set_age(age); return *this; }
    PersonBuilder& address(const std::string& address) { person.set_address(address); return *this; }
    PersonBuilder& spouse_name(const std::string& spouse_name) { person.set_spouse_name(spouse_name); return *this; }
    PersonBuilder& parent_name(const std::string& parent_name) { person.set_parent_name(parent_name); return *this; }

    Person build() {
        Person result = std::move(person);
        person = Person{};

        return result;
    }
};

int main()
{
    PersonBuilder person_builder;
    person_builder.name("Mansimar");

    Person person = person_builder.build();
    person.print();

    return 0;
}

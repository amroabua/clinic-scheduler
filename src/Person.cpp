#include "Person.h"

Person::Person(const std::string& name, const std::string& address)
    : name(name), address(address) {}

std::ostream& operator<<(std::ostream& out, const Person& person) {
    return out << person.display();   // virtual call: Patient or Doctor version
}

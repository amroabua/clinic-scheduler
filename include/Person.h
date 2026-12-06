#ifndef PERSON_H
#define PERSON_H

#include <ostream>
#include <string>

// Abstract base class for everyone the clinic keeps track of.
// Patient and Doctor inherit from it (inheritance) and each overrides
// display() and role() (polymorphism).
class Person {
public:
    Person() = default;
    Person(const std::string& name, const std::string& address);
    virtual ~Person() = default;

    const std::string& getName() const { return name; }
    const std::string& getAddress() const { return address; }
    void setName(const std::string& n) { name = n; }
    void setAddress(const std::string& a) { address = a; }

    // One-line description for the GUI print area.
    virtual std::string display() const = 0;
    // "Patient" or "Doctor".
    virtual std::string role() const = 0;

protected:
    std::string name;
    std::string address;
};

// Lets you write: std::cout << somePerson;
std::ostream& operator<<(std::ostream& out, const Person& person);

#endif

#include "Patient.h"
#include "Doctor.h"

#include <sstream>

Patient::Patient(int id, const std::string& name, const std::string& address,
                 const std::string& condition, int age, double heightIn, double weightLb)
    : Person(name, address), id(id), condition(condition), age(age),
      height(heightIn), weight(weightLb) {}

std::string Patient::display() const {
    std::ostringstream out;
    out << "#" << id << " " << name << " | age " << age << " | " << condition
        << " | last: " << lastAppointment.toString()
        << " | next: " << nextAppointment.toString()
        << " | doctor: " << (doctor ? doctor->getName() : "(unassigned)");
    return out.str();
}

#include "Patient.h"
#include "Doctor.h"
#include "Exceptions.h"

#include <iomanip>
#include <sstream>

namespace {
std::string money(double amount) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << amount;
    return out.str();
}
}  // namespace

Patient::Patient(int id, const std::string& name, const std::string& address,
                 const std::string& condition, const std::string& insurance,
                 int age, double heightIn, double weightLb)
    : Person(name, address), id(id), condition(condition), insurance(insurance),
      age(age), height(heightIn), weight(weightLb) {}

void Patient::addCharge(double amount) {
    if (amount < 0) throw InvalidInputError("A charge can't be negative");
    amountDue += amount;
}

void Patient::makePayment(double amount) {
    if (amount <= 0) throw InvalidInputError("A payment must be more than $0");
    if (amount > amountDue + 0.005)
        throw InvalidInputError(name + " only owes $" + money(amountDue));
    amountDue -= amount;
    if (amountDue < 0.005) amountDue = 0;   // avoid tiny rounding leftovers
}

std::string Patient::display() const {
    std::ostringstream out;
    out << "#" << id << " " << name << " | age " << age << " | " << condition
        << " | insurance: " << (insurance.empty() ? "(none)" : insurance)
        << " | due: $" << money(amountDue)
        << " | last: " << lastAppointment.toString()
        << " | next: " << nextAppointment.toString()
        << " | doctor: " << (doctor ? doctor->getName() : "(unassigned)");
    return out.str();
}

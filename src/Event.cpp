#include "Event.h"
#include "Doctor.h"
#include "Patient.h"

#include <iomanip>
#include <sstream>

Event::Event(Patient* patient, Doctor* doctor, const Date& date, const Time& time, Procedure procedure)
    : patient(patient), doctor(doctor), date(date), time(time), procedure(procedure) {}

bool Event::isBefore(const Event& other) const {
    if (date != other.date) return date < other.date;
    return time < other.time;
}

std::string Event::toString() const {
    std::ostringstream out;
    out << date.toString() << ' ' << time.toString() << " | " << procedureName(procedure)
        << " | " << (patient ? patient->getName() : "(no patient)")
        << " with Dr. " << (doctor ? doctor->getName() : "(no doctor)")
        << " | $" << std::fixed << std::setprecision(2) << getCost();
    return out.str();
}

#include "Event.h"
#include "Doctor.h"
#include "Exceptions.h"
#include "Patient.h"

#include <iomanip>
#include <sstream>

std::string procedureName(Procedure procedure) {
    switch (procedure) {
        case Procedure::Checkup:      return "Checkup";
        case Procedure::Consultation: return "Consultation";
        case Procedure::BloodTest:    return "Blood test";
        case Procedure::XRay:         return "X-ray";
        case Procedure::Vaccination:  return "Vaccination";
        case Procedure::Surgery:      return "Surgery";
    }
    return "Unknown";
}

double procedureCost(Procedure procedure) {
    switch (procedure) {
        case Procedure::Checkup:      return 120.0;
        case Procedure::Consultation: return 200.0;
        case Procedure::BloodTest:    return 85.0;
        case Procedure::XRay:         return 250.0;
        case Procedure::Vaccination:  return 60.0;
        case Procedure::Surgery:      return 1500.0;
    }
    return 0.0;
}

Procedure procedureFromInt(int code) {
    if (code < 0 || code >= PROCEDURE_COUNT)
        throw InvalidInputError("Unknown procedure number " + std::to_string(code));
    return static_cast<Procedure>(code);
}

Event::Event(Patient* patient, Doctor* doctor, const Date& date, Procedure procedure)
    : patient(patient), doctor(doctor), date(date), procedure(procedure) {}

std::string Event::toString() const {
    std::ostringstream out;
    out << date.toString() << " | " << procedureName(procedure)
        << " | " << (patient ? patient->getName() : "(no patient)")
        << " with Dr. " << (doctor ? doctor->getName() : "(no doctor)")
        << " | $" << std::fixed << std::setprecision(2) << getCost();
    return out.str();
}

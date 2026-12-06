#include "Procedure.h"
#include "Exceptions.h"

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

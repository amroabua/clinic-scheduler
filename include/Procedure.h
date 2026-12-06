#ifndef PROCEDURE_H
#define PROCEDURE_H

#include <string>

// Kinds of appointment the clinic offers. The numbers are what gets saved to file.
enum class Procedure {
    Checkup = 0,
    Consultation = 1,
    BloodTest = 2,
    XRay = 3,
    Vaccination = 4,
    Surgery = 5
};

constexpr int PROCEDURE_COUNT = 6;

// Name and price of each procedure (both use a switch statement).
std::string procedureName(Procedure procedure);
double procedureCost(Procedure procedure);
// Converts a menu number or saved number to a Procedure. Throws InvalidInputError.
Procedure procedureFromInt(int code);

#endif

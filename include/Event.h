#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Date.h"

class Patient;
class Doctor;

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

// One appointment on the calendar.
class Event {
public:
    Event() = default;   // needed so Events can live in a fixed-size array
    Event(Patient* patient, Doctor* doctor, const Date& date, Procedure procedure);

    Patient* getPatient() const { return patient; }
    Doctor* getDoctor() const { return doctor; }
    const Date& getDate() const { return date; }
    Procedure getProcedure() const { return procedure; }
    double getCost() const { return procedureCost(procedure); }

    std::string toString() const;

private:
    Patient* patient = nullptr;   // not owned
    Doctor* doctor = nullptr;     // not owned
    Date date;
    Procedure procedure = Procedure::Checkup;
};

#endif

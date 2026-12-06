#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Date.h"
#include "Procedure.h"
#include "ClockTime.h"

class Patient;
class Doctor;

// One appointment on the calendar.
class Event {
public:
    Event() = default;   // needed so Events can live in a fixed-size array
    Event(Patient* patient, Doctor* doctor, const Date& date, const Time& time, Procedure procedure);

    Patient* getPatient() const { return patient; }
    Doctor* getDoctor() const { return doctor; }
    const Date& getDate() const { return date; }
    const Time& getTime() const { return time; }
    Procedure getProcedure() const { return procedure; }
    double getCost() const { return procedureCost(procedure); }

    // True if this event is earlier than other (date first, then time).
    bool isBefore(const Event& other) const;

    std::string toString() const;

private:
    Patient* patient = nullptr;   // not owned
    Doctor* doctor = nullptr;     // not owned
    Date date;
    Time time;
    Procedure procedure = Procedure::Checkup;
};

#endif

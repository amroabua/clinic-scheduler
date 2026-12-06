#ifndef DOCTOR_H
#define DOCTOR_H

#include <string>
#include <vector>
#include "Person.h"
#include "Procedure.h"

class Patient;

class Doctor : public Person {
public:
    Doctor() = default;   // needed so Doctors can live in a fixed-size array
    Doctor(const std::string& name, const std::string& address,
           const std::string& license, const std::string& specialty,
           const std::vector<Procedure>& procedures = {});

    const std::string& getLicense() const { return license; }
    const std::string& getSpecialty() const { return specialty; }
    void setSpecialty(const std::string& s) { specialty = s; }

    // Procedures this doctor is allowed to perform.
    void addProcedure(Procedure procedure);      // ignores duplicates
    void removeProcedure(Procedure procedure);
    bool canDo(Procedure procedure) const;
    const std::vector<Procedure>& getProcedures() const { return procedures; }
    std::string proceduresText() const;          // "Checkup, X-ray" or "(none)"

    void addPatient(Patient* patient);
    void removePatient(Patient* patient);
    const std::vector<Patient*>& getPatients() const { return patients; }

    // Printable list of this doctor's patients.
    std::string listPatients() const;

    std::string display() const override;
    std::string role() const override { return "Doctor"; }

private:
    std::string license;     // unique key for a doctor
    std::string specialty;
    std::vector<Procedure> procedures;
    std::vector<Patient*> patients;   // not owned; the Clinic owns all patients
};

#endif

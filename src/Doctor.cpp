#include "Doctor.h"
#include "Patient.h"

#include <algorithm>
#include <sstream>

Doctor::Doctor(const std::string& name, const std::string& address,
               const std::string& license, const std::string& specialty,
               const std::vector<Procedure>& procedureList)
    : Person(name, address), license(license), specialty(specialty) {
    for (Procedure p : procedureList) addProcedure(p);
}

void Doctor::addProcedure(Procedure procedure) {
    if (!canDo(procedure)) procedures.push_back(procedure);
}

void Doctor::removeProcedure(Procedure procedure) {
    procedures.erase(std::remove(procedures.begin(), procedures.end(), procedure), procedures.end());
}

bool Doctor::canDo(Procedure procedure) const {
    return std::find(procedures.begin(), procedures.end(), procedure) != procedures.end();
}

std::string Doctor::proceduresText() const {
    if (procedures.empty()) return "(none)";
    std::string text;
    for (std::size_t i = 0; i < procedures.size(); ++i) {
        if (i > 0) text += ", ";
        text += procedureName(procedures[i]);
    }
    return text;
}

void Doctor::addPatient(Patient* patient) {
    if (std::find(patients.begin(), patients.end(), patient) == patients.end())
        patients.push_back(patient);
}

void Doctor::removePatient(Patient* patient) {
    patients.erase(std::remove(patients.begin(), patients.end(), patient), patients.end());
}

std::string Doctor::listPatients() const {
    std::ostringstream out;
    out << display() << '\n';
    if (patients.empty()) out << "  No patients assigned.\n";
    for (const Patient* p : patients) out << "  " << p->display() << '\n';
    return out.str();
}

std::string Doctor::display() const {
    std::ostringstream out;
    out << "Dr. " << name << " | " << specialty << " | license " << license
        << " | does: " << proceduresText()
        << " | " << patients.size() << " patient(s)";
    return out.str();
}

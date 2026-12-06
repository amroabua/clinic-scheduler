#ifndef PATIENT_H
#define PATIENT_H

#include <string>
#include "Date.h"
#include "Person.h"

class Doctor;

class Patient : public Person {
public:
    Patient() = default;   // needed so Patients can live in a fixed-size array
    Patient(int id, const std::string& name, const std::string& address,
            const std::string& condition, const std::string& insurance,
            int age, double heightIn, double weightLb);

    int getId() const { return id; }   // patient number
    const std::string& getCondition() const { return condition; }
    const std::string& getInsurance() const { return insurance; }
    double getAmountDue() const { return amountDue; }
    int getAge() const { return age; }
    double getHeight() const { return height; }
    double getWeight() const { return weight; }
    const Date& getLastAppointment() const { return lastAppointment; }
    const Date& getNextAppointment() const { return nextAppointment; }
    Doctor* getDoctor() const { return doctor; }

    void setCondition(const std::string& c) { condition = c; }
    void setInsurance(const std::string& i) { insurance = i; }
    void setAge(int a) { age = a; }
    void setHeight(double h) { height = h; }
    void setWeight(double w) { weight = w; }
    void setLastAppointment(const Date& d) { lastAppointment = d; }
    void setNextAppointment(const Date& d) { nextAppointment = d; }
    void setDoctor(Doctor* d) { doctor = d; }

    // Adds a charge to the bill. Throws InvalidInputError if amount is negative.
    void addCharge(double amount);
    // Records a payment. Throws InvalidInputError if amount is not positive
    // or is more than the patient owes.
    void makePayment(double amount);

    std::string display() const override;
    std::string role() const override { return "Patient"; }

private:
    int id = 0;
    std::string condition;
    std::string insurance;   // e.g. "Aetna", or empty for none
    double amountDue = 0;    // dollars
    int age = 0;
    double height = 0;       // inches
    double weight = 0;       // pounds
    Date lastAppointment;
    Date nextAppointment;
    Doctor* doctor = nullptr;   // not owned
};

#endif

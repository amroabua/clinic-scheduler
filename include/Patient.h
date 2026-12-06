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
            const std::string& condition, int age, double heightIn, double weightLb);

    int getId() const { return id; }
    const std::string& getCondition() const { return condition; }
    int getAge() const { return age; }
    double getHeight() const { return height; }
    double getWeight() const { return weight; }
    const Date& getLastAppointment() const { return lastAppointment; }
    const Date& getNextAppointment() const { return nextAppointment; }
    Doctor* getDoctor() const { return doctor; }

    void setCondition(const std::string& c) { condition = c; }
    void setAge(int a) { age = a; }
    void setHeight(double h) { height = h; }
    void setWeight(double w) { weight = w; }
    void setLastAppointment(const Date& d) { lastAppointment = d; }
    void setNextAppointment(const Date& d) { nextAppointment = d; }
    void setDoctor(Doctor* d) { doctor = d; }

    std::string display() const override;
    std::string role() const override { return "Patient"; }

private:
    int id = 0;
    std::string condition;
    int age = 0;
    double height = 0;   // inches
    double weight = 0;   // pounds
    Date lastAppointment;
    Date nextAppointment;
    Doctor* doctor = nullptr;   // not owned
};

#endif

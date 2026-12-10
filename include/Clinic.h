#ifndef CLINIC_H
#define CLINIC_H

#include <cstddef>
#include <string>
#include <vector>
#include "Date.h"
#include "Doctor.h"
#include "Event.h"
#include "Exceptions.h"
#include "Patient.h"
#include "Person.h"
#include "Roster.h"
#include "ClockTime.h"

// Manager class: owns every patient, doctor and appointment.
// The GUI only needs to talk to this class. Every method that can fail
// throws a ClinicError subclass with a message ready to show the user.
class Clinic {
public:
    static constexpr std::size_t MAX_PATIENTS = 100;
    static constexpr std::size_t MAX_DOCTORS = 20;
    static constexpr std::size_t MAX_EVENTS = 500;
    static constexpr int MAX_APPOINTMENTS_PER_DAY = 8;   // per doctor

    Clinic() = default;
    // Patients, doctors and events point at each other, so a Clinic can't be copied.
    Clinic(const Clinic&) = delete;
    Clinic& operator=(const Clinic&) = delete;

    // ---- Adding data (GUI: "New Patient" etc.) ----
    // Throws InvalidInputError for bad data, RosterFullError when the office is full.
    Doctor& addDoctor(const std::string& name, const std::string& address,
                      const std::string& license, const std::string& specialty,
                      const std::vector<Procedure>& procedures);
    Patient& addPatient(const std::string& name, const std::string& address,
                        const std::string& condition, const std::string& insurance,
                        int age, double heightIn, double weightLb);

    void assignDoctor(Patient& patient, Doctor& doctor);

    // Books an appointment, adds its cost to the patient's amount due and
    // updates the patient's next appointment.
    // Throws InvalidInputError for a bad date/time or a procedure the doctor
    // can't do, ScheduleFullError if the doctor is already booked at that
    // time or has a full day, RosterFullError if the calendar is full.
    Event& scheduleAppointment(Patient& patient, Doctor& doctor, const Date& date,
                               const Time& time, Procedure procedure);

    // ---- Lists and searches (GUI buttons) ----
    std::vector<Patient*> listPatients();              // "List Patients", A-Z
    std::vector<Doctor*> listDoctors();                // "List Doctors", A-Z
    std::vector<Event*> listCalendar();                // "List Calendar", by date and time
    std::vector<Patient*> searchByName(const std::string& query);   // partial, any case
    std::vector<Event*> searchByDate(const Date& date);             // appointments that day
    std::vector<Event*> appointmentsFor(const Patient& patient);

    // Everyone, patients then doctors, through the base class (polymorphism).
    std::vector<const Person*> allPeople() const;
    // Text for the print area: calls display() on each person.
    std::string directory() const;

    Patient* findPatient(int id);
    Doctor* findDoctor(const std::string& license);
    Doctor* findDoctorByName(const std::string& name);

    int appointmentCount(const Doctor& doctor, const Date& date) const;
    bool isBooked(const Doctor& doctor, const Date& date, const Time& time) const;

    // Total of all appointment costs in a month (computed recursively).
    double monthlyRevenue(int year, int month) const;

    // ---- Files ----
    // Writes doctors.txt, patients.txt and events.txt into folder. Throws FileError.
    void save(const std::string& folder) const;
    // Replaces everything with the contents of folder. Throws FileError.
    // If a file is missing, nothing changes. If a file is damaged, the
    // clinic is left empty rather than half-loaded.
    void load(const std::string& folder);

    void clear();

    std::size_t patientCount() const { return patients.size(); }
    std::size_t doctorCount() const { return doctors.size(); }
    std::size_t eventCount() const { return events.size(); }

private:
    void loadFiles(const std::string& folder);

    Roster<Patient, MAX_PATIENTS> patients;
    Roster<Doctor, MAX_DOCTORS> doctors;
    Roster<Event, MAX_EVENTS> events;
    int nextPatientId = 1;
};

#endif

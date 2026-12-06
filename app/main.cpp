// Console front end for the Clinic Scheduler.
// Every step shows the choices on screen, so the user picks by number
// instead of having to remember names. The GUI will call the same Clinic methods.

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "Clinic.h"
#include "InputUtils.h"

namespace {

const std::string SAVE_FOLDER = ".";

// ---------- small display helpers ----------

std::string money(double amount) {
    std::ostringstream out;
    out << '$' << std::fixed << std::setprecision(2) << amount;
    return out.str();
}

// Pads or cuts text to exactly width characters so table columns line up.
std::string cell(const std::string& text, std::size_t width) {
    if (text.size() > width) return text.substr(0, width - 2) + ".. ";
    return text + std::string(width - text.size() + 1, ' ');
}

// Clears the terminal and moves the cursor to the top-left.
// Uses ANSI escape codes, which Mac, Linux and Windows 10+ terminals understand.
void clearScreen() {
    std::cout << "\033[2J\033[H" << std::flush;
}

void heading(const std::string& title) {
    std::cout << "\n--- " << title << " ---\n";
}

void pause() {
    std::cout << "\nPress Enter to go back to the menu...";
    std::string ignored;
    std::getline(std::cin, ignored);
}

// ---------- tables ----------

void printPatients(const std::vector<Patient*>& list) {
    if (list.empty()) { std::cout << "  (no patients)\n"; return; }
    std::cout << "  " << cell("#", 4) << cell("Name", 18) << cell("Age", 4) << cell("Condition", 16)
              << cell("Insurance", 12) << cell("Owes", 10) << cell("Doctor", 10) << "Next appt\n";
    for (const Patient* p : list)
        std::cout << "  " << cell(std::to_string(p->getId()), 4) << cell(p->getName(), 18)
                  << cell(std::to_string(p->getAge()), 4) << cell(p->getCondition(), 16)
                  << cell(p->getInsurance().empty() ? "(none)" : p->getInsurance(), 12)
                  << cell(money(p->getAmountDue()), 10)
                  << cell(p->getDoctor() ? p->getDoctor()->getName() : "(none)", 10)
                  << p->getNextAppointment().toString() << '\n';
}

void printDoctors(const std::vector<Doctor*>& list) {
    if (list.empty()) { std::cout << "  (no doctors)\n"; return; }
    std::cout << "  " << cell("No.", 4) << cell("Name", 12) << cell("Specialty", 18)
              << cell("Patients", 9) << "Can do\n";
    for (std::size_t i = 0; i < list.size(); ++i)
        std::cout << "  " << cell(std::to_string(i + 1), 4) << cell("Dr. " + list[i]->getName(), 12)
                  << cell(list[i]->getSpecialty(), 18)
                  << cell(std::to_string(list[i]->getPatients().size()), 9)
                  << list[i]->proceduresText() << '\n';
}

void printEvents(const std::vector<Event*>& list) {
    if (list.empty()) { std::cout << "  (no appointments)\n"; return; }
    std::cout << "  " << cell("Date", 11) << cell("Time", 6) << cell("Procedure", 13)
              << cell("Patient", 18) << cell("Doctor", 12) << "Price\n";
    for (const Event* e : list)
        std::cout << "  " << cell(e->getDate().toString(), 11) << cell(e->getTime().toString(), 6)
                  << cell(procedureName(e->getProcedure()), 13) << cell(e->getPatient()->getName(), 18)
                  << cell("Dr. " + e->getDoctor()->getName(), 12) << money(e->getCost()) << '\n';
}

// ---------- pickers: show the choices, then ask for a number ----------

// Returns nullptr if the user cancels with 0.
Patient* pickPatient(Clinic& clinic) {
    std::vector<Patient*> patients = clinic.listPatients();
    printPatients(patients);
    if (patients.empty()) return nullptr;
    Patient* chosen = nullptr;
    do {
        int id = readInt(std::cin, std::cout, "Patient # (0 to cancel): ", 0, 1000000);
        if (id == 0) return nullptr;
        chosen = clinic.findPatient(id);
        if (!chosen) std::cout << "There's no patient #" << id << ". Pick a number from the # column.\n";
    } while (!chosen);
    return chosen;
}

// Returns nullptr if the user cancels with 0.
Doctor* pickDoctor(Clinic& clinic, const std::string& prompt) {
    std::vector<Doctor*> doctors = clinic.listDoctors();
    printDoctors(doctors);
    if (doctors.empty()) return nullptr;
    int choice = readInt(std::cin, std::cout, prompt, 0, static_cast<int>(doctors.size()));
    return choice == 0 ? nullptr : doctors[choice - 1];
}

// Only offers the procedures this doctor can do.
Procedure pickProcedure(const Doctor& doctor) {
    const std::vector<Procedure>& procedures = doctor.getProcedures();
    std::cout << "Procedures Dr. " << doctor.getName() << " can do:\n";
    for (std::size_t i = 0; i < procedures.size(); ++i)
        std::cout << "  " << (i + 1) << ") " << cell(procedureName(procedures[i]), 13)
                  << money(procedureCost(procedures[i])) << '\n';
    int choice = readInt(std::cin, std::cout, "Procedure No.: ", 1, static_cast<int>(procedures.size()));
    return procedures[choice - 1];
}

// ---------- menu actions ----------

void addPatient(Clinic& clinic) {
    heading("Add a new patient");
    std::string name = readLine(std::cin, std::cout, "Full name: ", false);
    std::string address = readLine(std::cin, std::cout, "Address (Enter to skip): ", true);
    std::string condition = readLine(std::cin, std::cout, "Medical condition (Enter to skip): ", true);
    std::string insurance = readLine(std::cin, std::cout, "Insurance provider (Enter for none): ", true);
    int age = readInt(std::cin, std::cout, "Age: ", 0, 130);
    double height = readDouble(std::cin, std::cout, "Height in inches (e.g. 66): ", 1, 120);
    double weight = readDouble(std::cin, std::cout, "Weight in pounds (e.g. 150): ", 1, 1500);
    Patient& p = clinic.addPatient(name, address, condition, insurance, age, height, weight);

    std::cout << "\nChoose a doctor for " << name << ":\n";
    if (Doctor* d = pickDoctor(clinic, "Doctor No. (0 for none yet): ")) clinic.assignDoctor(p, *d);
    std::cout << "\nAdded patient #" << p.getId() << ": " << p.getName() << '\n';
}

void bookAppointment(Clinic& clinic) {
    heading("Book an appointment");
    std::cout << "Step 1: choose the patient\n";
    Patient* p = pickPatient(clinic);
    if (!p) { std::cout << "Cancelled.\n"; return; }

    std::cout << "\nStep 2: choose the doctor\n";
    Doctor* d = pickDoctor(clinic, "Doctor No. (0 to cancel): ");
    if (!d) { std::cout << "Cancelled.\n"; return; }
    if (d->getProcedures().empty()) {
        std::cout << "Dr. " << d->getName() << " has no procedures set up, so they can't be booked.\n";
        return;
    }

    std::cout << "\nStep 3: choose the date and time\n";
    Date date = readDate(std::cin, std::cout, "Date (YYYY-MM-DD, e.g. 2026-12-15): ");
    std::vector<std::string> taken;
    for (const Event* e : clinic.searchByDate(date))
        if (e->getDoctor() == d) taken.push_back(e->getTime().toString());
    if (taken.empty()) {
        std::cout << "Dr. " << d->getName() << " has nothing booked that day.\n";
    } else {
        std::cout << "Dr. " << d->getName() << " is already booked at:";
        for (const std::string& t : taken) std::cout << ' ' << t;
        std::cout << '\n';
    }
    if (clinic.appointmentCount(*d, date) >= Clinic::MAX_APPOINTMENTS_PER_DAY) {
        std::cout << "That day is full for Dr. " << d->getName() << ". Try another date.\n";
        return;
    }
    Time time;
    bool timeTaken = false;
    do {
        time = readTime(std::cin, std::cout, "Time (24-hour HH:MM, e.g. 14:30): ");
        timeTaken = clinic.isBooked(*d, date, time);
        if (timeTaken) std::cout << "That time is taken. Pick another time.\n";
    } while (timeTaken);

    std::cout << "\nStep 4: choose the procedure\n";
    Procedure procedure = pickProcedure(*d);

    Event& event = clinic.scheduleAppointment(*p, *d, date, time, procedure);
    std::cout << "\nBooked: " << event.toString() << '\n'
              << p->getName() << " now owes " << money(p->getAmountDue()) << '\n';
}

void recordPayment(Clinic& clinic) {
    heading("Record a payment");
    Patient* p = pickPatient(clinic);
    if (!p) { std::cout << "Cancelled.\n"; return; }
    if (p->getAmountDue() <= 0) { std::cout << p->getName() << " doesn't owe anything.\n"; return; }
    std::cout << p->getName() << " owes " << money(p->getAmountDue()) << '\n';
    p->makePayment(readDouble(std::cin, std::cout, "Amount paid: $", 0.01, p->getAmountDue()));
    std::cout << "Payment recorded. " << p->getName() << " now owes " << money(p->getAmountDue()) << '\n';
}

void monthlyRevenue(Clinic& clinic) {
    heading("Monthly revenue");
    int year = readInt(std::cin, std::cout, "Year (e.g. 2026): ", 1900, 2200);
    int month = readInt(std::cin, std::cout, "Month (1-12): ", 1, 12);
    std::vector<Event*> inMonth;
    for (Event* e : clinic.listCalendar())
        if (e->getDate().year == year && e->getDate().month == month) inMonth.push_back(e);
    printEvents(inMonth);
    std::cout << "\nTotal revenue: " << money(clinic.monthlyRevenue(year, month))
              << " from " << inMonth.size() << " appointment(s)\n";
}

void showMenu() {
    std::cout << "================ Clinic Scheduler ================\n"
              << "  1  List patients             7  Book an appointment\n"
              << "  2  List doctors              8  Record a payment\n"
              << "  3  Appointment calendar      9  Monthly revenue\n"
              << "  4  Find a patient by name   10  Everyone (directory)\n"
              << "  5  Appointments on a date   11  Save to files\n"
              << "  6  Add a new patient        12  Load from files\n"
              << "  0  Quit\n";
}

void seed(Clinic& clinic) {
    Doctor& smith = clinic.addDoctor("Smith", "12 Peachtree St", "GA-10234", "Family Medicine",
                                     {Procedure::Checkup, Procedure::BloodTest, Procedure::Vaccination});
    Doctor& lee = clinic.addDoctor("Lee", "40 Spring St", "GA-20987", "Cardiology",
                                   {Procedure::Consultation, Procedure::XRay, Procedure::Surgery});

    Patient& a = clinic.addPatient("Jane Doe", "5 Oak Ave", "Hypertension", "Aetna", 54, 65, 160);
    Patient& b = clinic.addPatient("John Roe", "9 Elm St", "Annual checkup", "", 31, 70, 180);
    clinic.assignDoctor(a, lee);
    clinic.assignDoctor(b, smith);
    a.setLastAppointment({2026, 10, 2});
    clinic.scheduleAppointment(a, lee, {2026, 12, 1}, {9, 30}, Procedure::Consultation);
    clinic.scheduleAppointment(b, smith, {2026, 11, 20}, {14, 0}, Procedure::Checkup);
    clinic.scheduleAppointment(b, smith, {2026, 12, 3}, {10, 15}, Procedure::BloodTest);
}

}  // namespace

int main() {
    Clinic clinic;
    seed(clinic);
    int choice = -1;
    bool firstTime = true;
    do {
        clearScreen();
        showMenu();
        if (firstTime) {
            std::cout << "\nThe clinic starts with 2 sample doctors and 2 sample patients.\n";
            firstTime = false;
        }
        try {
            choice = readInt(std::cin, std::cout, "\nChoose an option: ", 0, 12);
            switch (choice) {
                case 1: heading("Patients"); printPatients(clinic.listPatients()); break;
                case 2: heading("Doctors"); printDoctors(clinic.listDoctors()); break;
                case 3: heading("Appointment calendar"); printEvents(clinic.listCalendar()); break;
                case 4:
                    heading("Find a patient by name");
                    printPatients(clinic.searchByName(
                        readLine(std::cin, std::cout, "Type part of the name (e.g. jan): ", true)));
                    break;
                case 5:
                    heading("Appointments on a date");
                    printEvents(clinic.searchByDate(
                        readDate(std::cin, std::cout, "Date (YYYY-MM-DD, e.g. 2026-12-01): ")));
                    break;
                case 6: addPatient(clinic); break;
                case 7: bookAppointment(clinic); break;
                case 8: recordPayment(clinic); break;
                case 9: monthlyRevenue(clinic); break;
                case 10: heading("Everyone"); std::cout << clinic.directory(); break;
                case 11:
                    clinic.save(SAVE_FOLDER);
                    std::cout << "\nSaved to doctors.txt, patients.txt and events.txt.\n";
                    break;
                case 12:
                    clinic.load(SAVE_FOLDER);
                    std::cout << "\nLoaded " << clinic.patientCount() << " patients, "
                              << clinic.doctorCount() << " doctors and "
                              << clinic.eventCount() << " appointments.\n";
                    break;
                default: break;   // 0 = quit
            }
        } catch (const ClinicError& e) {
            std::cout << "\nCouldn't do that: " << e.what() << '\n';
            if (std::cin.eof()) break;
        }
        if (choice != 0 && !std::cin.eof()) pause();
    } while (choice != 0);

    std::cout << "Goodbye.\n";
    return 0;
}

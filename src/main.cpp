// Console front end so the classes can be used and demoed before the GUI exists.
// Each menu option matches a button from the GUI sketch; the GUI will call the
// same Clinic methods.

#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>
#include "Clinic.h"
#include "InputUtils.h"

namespace {

const std::string SAVE_FOLDER = ".";

template <typename T>
void printList(const std::vector<T*>& list) {
    if (list.empty()) { std::cout << "  (no results)\n"; return; }
    for (const T* item : list) {
        if constexpr (std::is_same_v<T, Event>) std::cout << "  " << item->toString() << '\n';
        else std::cout << "  " << item->display() << '\n';
    }
}

void seed(Clinic& clinic) {
    Doctor& smith = clinic.addDoctor("Smith", "12 Peachtree St", "GA-10234", "Family Medicine");
    Doctor& lee = clinic.addDoctor("Lee", "40 Spring St", "GA-20987", "Cardiology");

    Patient& a = clinic.addPatient("Jane Doe", "5 Oak Ave", "Hypertension", 54, 65, 160);
    Patient& b = clinic.addPatient("John Roe", "9 Elm St", "Annual checkup", 31, 70, 180);
    clinic.assignDoctor(a, lee);
    clinic.assignDoctor(b, smith);
    a.setLastAppointment({2026, 10, 2});
    clinic.scheduleAppointment(a, lee, {2026, 12, 1}, Procedure::Consultation);
    clinic.scheduleAppointment(b, smith, {2026, 11, 20}, Procedure::Checkup);
    clinic.scheduleAppointment(b, smith, {2026, 12, 3}, Procedure::BloodTest);
}

Procedure readProcedure() {
    for (int i = 0; i < PROCEDURE_COUNT; ++i) {
        Procedure p = procedureFromInt(i);
        std::cout << "  " << i << ") " << procedureName(p) << " ($" << procedureCost(p) << ")\n";
    }
    return procedureFromInt(readInt(std::cin, std::cout, "Procedure: ", 0, PROCEDURE_COUNT - 1));
}

void newPatient(Clinic& clinic) {
    std::string name = readLine(std::cin, std::cout, "Name: ", false);
    std::string address = readLine(std::cin, std::cout, "Address: ", true);
    std::string condition = readLine(std::cin, std::cout, "Condition: ", true);
    int age = readInt(std::cin, std::cout, "Age: ", 0, 130);
    double height = readDouble(std::cin, std::cout, "Height (inches): ", 1, 120);
    double weight = readDouble(std::cin, std::cout, "Weight (pounds): ", 1, 1500);
    Patient& p = clinic.addPatient(name, address, condition, age, height, weight);

    std::string doctorName = readLine(std::cin, std::cout, "Doctor name (blank to skip): ", true);
    if (!doctorName.empty()) {
        if (Doctor* d = clinic.findDoctorByName(doctorName)) clinic.assignDoctor(p, *d);
        else std::cout << "No doctor named " << doctorName << "; left unassigned.\n";
    }
    std::cout << "Added: " << p.display() << '\n';
}

void bookAppointment(Clinic& clinic) {
    int id = readInt(std::cin, std::cout, "Patient number (#): ", 1, 1000000);
    Patient* p = clinic.findPatient(id);
    if (!p) { std::cout << "No patient #" << id << ".\n"; return; }
    std::string doctorName = readLine(std::cin, std::cout, "Doctor name: ", false);
    Doctor* d = clinic.findDoctorByName(doctorName);
    if (!d) { std::cout << "No doctor named " << doctorName << ".\n"; return; }
    Date date = readDate(std::cin, std::cout, "Date (YYYY-MM-DD): ");
    Procedure procedure = readProcedure();
    std::cout << "Booked: " << clinic.scheduleAppointment(*p, *d, date, procedure).toString() << '\n';
}

}  // namespace

int main() {
    Clinic clinic;
    seed(clinic);

    int choice = -1;
    do {
        std::cout << "\n=== Clinic Scheduler ===\n"
                  << "1) List Patients      2) List Calendar\n"
                  << "3) Search by Name     4) Search by Date\n"
                  << "5) New Patient        6) Book Appointment\n"
                  << "7) List Doctors       8) Directory (everyone)\n"
                  << "9) Monthly Revenue   10) Save   11) Load\n"
                  << "0) Quit\n";
        try {
            choice = readInt(std::cin, std::cout, "> ", 0, 11);
            switch (choice) {
                case 1: printList(clinic.listPatients()); break;
                case 2: printList(clinic.listCalendar()); break;
                case 3: printList(clinic.searchByName(readLine(std::cin, std::cout, "Name: ", true))); break;
                case 4: printList(clinic.searchByDate(readDate(std::cin, std::cout, "Date (YYYY-MM-DD): "))); break;
                case 5: newPatient(clinic); break;
                case 6: bookAppointment(clinic); break;
                case 7:
                    for (const Person* person : clinic.allPeople())
                        if (const Doctor* d = dynamic_cast<const Doctor*>(person)) std::cout << d->listPatients();
                    break;
                case 8: std::cout << clinic.directory(); break;
                case 9: {
                    int year = readInt(std::cin, std::cout, "Year: ", 1900, 2200);
                    int month = readInt(std::cin, std::cout, "Month: ", 1, 12);
                    std::cout << "Revenue: $" << std::fixed << std::setprecision(2)
                              << clinic.monthlyRevenue(year, month) << '\n';
                    break;
                }
                case 10: clinic.save(SAVE_FOLDER); std::cout << "Saved.\n"; break;
                case 11: clinic.load(SAVE_FOLDER); std::cout << "Loaded.\n"; break;
                default: break;   // 0 = quit
            }
        } catch (const ClinicError& e) {
            std::cout << "Error: " << e.what() << '\n';
            if (std::cin.eof()) break;
        }
    } while (choice != 0);

    return 0;
}

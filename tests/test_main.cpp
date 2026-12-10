// Unit tests for the clinic classes.
// No outside library needed: a few small macros below record pass/fail.
// Run: ./build/clinic_tests   (prints each failure, returns 1 if any failed)

#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Clinic.h"
#include "InputUtils.h"
#include "Sort.h"

namespace fs = std::filesystem;

// ---------------- tiny test framework ----------------
static int checks = 0, failures = 0;
static std::string currentTest;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        ++checks;                                                                     \
        if (!(cond)) {                                                                \
            ++failures;                                                               \
            std::cout << "FAIL [" << currentTest << "] line " << __LINE__ << ": "     \
                      << #cond << '\n';                                               \
        }                                                                             \
    } while (0)

#define CHECK_THROWS(ExceptionType, expr)                                             \
    do {                                                                              \
        ++checks;                                                                     \
        bool caught = false;                                                          \
        try { expr; } catch (const ExceptionType&) { caught = true; } catch (...) {}  \
        if (!caught) {                                                                \
            ++failures;                                                               \
            std::cout << "FAIL [" << currentTest << "] line " << __LINE__             \
                      << ": expected " #ExceptionType " from " #expr << '\n';         \
        }                                                                             \
    } while (0)

static const std::vector<Procedure> ALL = {Procedure::Checkup, Procedure::Consultation,
    Procedure::BloodTest, Procedure::XRay, Procedure::Vaccination, Procedure::Surgery};
static const Time NINE{9, 0};

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

static std::vector<std::pair<std::string, std::function<void()>>>& registry() {
    static std::vector<std::pair<std::string, std::function<void()>>> tests;
    return tests;
}
struct Register {
    Register(const std::string& name, std::function<void()> fn) { registry().push_back({name, fn}); }
};
#define TEST(name)                                     \
    static void name();                                \
    static Register reg_##name(#name, name);           \
    static void name()

// A fresh empty folder for file tests, deleted at the end of the test.
struct TempFolder {
    fs::path path;
    explicit TempFolder(const std::string& name) {
        path = fs::temp_directory_path() / ("clinic_test_" + name);
        fs::remove_all(path);
        fs::create_directories(path);
    }
    ~TempFolder() { fs::remove_all(path); }
    std::string str() const { return path.string(); }
    void write(const std::string& file, const std::string& text) const {
        std::ofstream(path / file) << text;
    }
};

// A small clinic used by many tests.
struct Sample {
    Clinic clinic;
    Doctor* smith;
    Doctor* lee;
    Patient* jane;
    Patient* john;
    Sample() {
        smith = &clinic.addDoctor("Smith", "12 Peachtree St", "GA-1", "Family Medicine", ALL);
        lee = &clinic.addDoctor("Lee", "40 Spring St", "GA-2", "Cardiology", ALL);
        jane = &clinic.addPatient("Jane Doe", "5 Oak Ave", "Hypertension", "", 54, 65, 160);
        john = &clinic.addPatient("john roe", "9 Elm St", "Checkup", "", 31, 70, 180);
    }
};

// ---------------- Date ----------------
TEST(date_basics) {
    Date unset;
    CHECK(!unset.isSet());
    CHECK(unset.toString() == "(none)");
    Date d{2026, 3, 7};
    CHECK(d.isSet());
    CHECK(d.isValid());
    CHECK(d.toString() == "2026-03-07");
    CHECK((Date{2026, 1, 1} < Date{2026, 1, 2}));
    CHECK(!(Date{2026, 1, 2} < Date{2026, 1, 1}));
    CHECK((Date{2026, 1, 1} == Date{2026, 1, 1}));
    CHECK((Date{2026, 1, 1} != Date{2027, 1, 1}));
}

TEST(date_validation) {
    CHECK(Date::daysInMonth(2024, 2) == 29);   // leap year
    CHECK(Date::daysInMonth(2026, 2) == 28);
    CHECK(Date::daysInMonth(2000, 2) == 29);   // divisible by 400
    CHECK(Date::daysInMonth(1900, 2) == 28);   // divisible by 100 only
    CHECK(Date::daysInMonth(2026, 4) == 30);
    CHECK(Date::daysInMonth(2026, 12) == 31);
    CHECK(!(Date{2026, 2, 29}.isValid()));
    CHECK(!(Date{2026, 13, 1}.isValid()));
    CHECK(!(Date{2026, 0, 1}.isValid()));
    CHECK(!(Date{2026, 1, 0}.isValid()));
    CHECK(!(Date{1800, 1, 1}.isValid()));
}

TEST(date_from_string) {
    CHECK((Date::fromString("2026-12-06") == Date{2026, 12, 6}));
    CHECK(!Date::fromString("").isSet());
    CHECK(!Date::fromString("(none)").isSet());
    CHECK_THROWS(InvalidInputError, Date::fromString("2026/12/06"));
    CHECK_THROWS(InvalidInputError, Date::fromString("hello"));
    CHECK_THROWS(InvalidInputError, Date::fromString("2026-02-30"));
    CHECK_THROWS(InvalidInputError, Date::fromString("2026-12-06 extra"));
}

// ---------------- Person / Patient / Doctor ----------------
TEST(patient_fields) {
    Patient p(7, "Ann", "1 Main St", "Flu", "", 40, 64.5, 150);
    CHECK(p.getId() == 7);
    CHECK(p.getName() == "Ann");
    CHECK(p.getAddress() == "1 Main St");
    CHECK(p.getCondition() == "Flu");
    CHECK(p.getAge() == 40);
    CHECK(near(p.getHeight(), 64.5));
    CHECK(near(p.getWeight(), 150));
    CHECK(p.getDoctor() == nullptr);
    CHECK(p.role() == "Patient");

    p.setName("Anne");
    p.setAddress("2 Main St");
    p.setCondition("Cold");
    p.setAge(41);
    p.setHeight(65);
    p.setWeight(149);
    p.setLastAppointment({2026, 1, 5});
    p.setNextAppointment({2026, 2, 5});
    CHECK(p.getName() == "Anne");
    CHECK(p.getAddress() == "2 Main St");
    CHECK(p.getCondition() == "Cold");
    CHECK(p.getAge() == 41);
    CHECK(near(p.getHeight(), 65));
    CHECK(near(p.getWeight(), 149));
    CHECK((p.getLastAppointment() == Date{2026, 1, 5}));
    CHECK((p.getNextAppointment() == Date{2026, 2, 5}));
    CHECK(p.display().find("(unassigned)") != std::string::npos);
    CHECK(p.display().find("#7 Anne") != std::string::npos);
}

TEST(doctor_patients) {
    Doctor d("Smith", "12 Peachtree St", "GA-1", "Family Medicine");
    CHECK(d.getLicense() == "GA-1");
    CHECK(d.getSpecialty() == "Family Medicine");
    CHECK(d.role() == "Doctor");
    d.setSpecialty("Pediatrics");
    CHECK(d.getSpecialty() == "Pediatrics");
    CHECK(d.listPatients().find("No patients assigned") != std::string::npos);

    Patient p(1, "Ann", "", "Flu", "", 40, 64, 150);
    d.addPatient(&p);
    d.addPatient(&p);   // adding twice keeps one copy
    CHECK(d.getPatients().size() == 1);
    CHECK(d.listPatients().find("Ann") != std::string::npos);
    CHECK(d.display().find("1 patient(s)") != std::string::npos);
    d.removePatient(&p);
    CHECK(d.getPatients().empty());
}

TEST(polymorphism_through_base_class) {
    Patient p(1, "Ann", "", "Flu", "", 40, 64, 150);
    Doctor d("Smith", "", "GA-1", "Family Medicine");
    std::vector<const Person*> people = {&p, &d};
    CHECK(people[0]->role() == "Patient");
    CHECK(people[1]->role() == "Doctor");
    CHECK(people[1]->display().rfind("Dr. Smith", 0) == 0);

    std::ostringstream out;
    out << *people[0];   // operator<< calls the Patient version of display()
    CHECK(out.str() == p.display());
}

// ---------------- Event / Procedure ----------------
TEST(procedures_switch) {
    const char* names[] = {"Checkup", "Consultation", "Blood test", "X-ray", "Vaccination", "Surgery"};
    const double costs[] = {120, 200, 85, 250, 60, 1500};
    for (int i = 0; i < PROCEDURE_COUNT; ++i) {
        Procedure p = procedureFromInt(i);
        CHECK(static_cast<int>(p) == i);
        CHECK(procedureName(p) == names[i]);
        CHECK(near(procedureCost(p), costs[i]));
    }
    CHECK_THROWS(InvalidInputError, procedureFromInt(-1));
    CHECK_THROWS(InvalidInputError, procedureFromInt(PROCEDURE_COUNT));
    // Values outside the enum fall through to the defaults.
    CHECK(procedureName(static_cast<Procedure>(99)) == "Unknown");
    CHECK(near(procedureCost(static_cast<Procedure>(99)), 0));
}

TEST(event_text) {
    Patient p(1, "Ann", "", "Flu", "", 40, 64, 150);
    Doctor d("Smith", "", "GA-1", "Family Medicine");
    Event e(&p, &d, {2026, 5, 4}, {14, 5}, Procedure::XRay);
    CHECK(e.getPatient() == &p);
    CHECK(e.getDoctor() == &d);
    CHECK((e.getDate() == Date{2026, 5, 4}));
    CHECK(e.getProcedure() == Procedure::XRay);
    CHECK(near(e.getCost(), 250));
    CHECK((e.getTime() == Time{14, 5}));
    CHECK(e.toString() == "2026-05-04 14:05 | X-ray | Ann with Dr. Smith | $250.00");

    // isBefore: date first, then time.
    Event sameDayEarlier(&p, &d, {2026, 5, 4}, {9, 0}, Procedure::XRay);
    Event nextDayEarly(&p, &d, {2026, 5, 5}, {8, 0}, Procedure::XRay);
    CHECK(sameDayEarlier.isBefore(e));
    CHECK(!e.isBefore(sameDayEarlier));
    CHECK(e.isBefore(nextDayEarly));
    CHECK(!nextDayEarly.isBefore(e));

    Event empty;
    CHECK(empty.toString().find("(no patient)") != std::string::npos);
    CHECK(empty.toString().find("(no doctor)") != std::string::npos);
}

// ---------------- Time ----------------
TEST(time_basics) {
    Time t{9, 5};
    CHECK(t.isValid());
    CHECK(t.toString() == "09:05");
    CHECK((Time::fromString("14:30") == Time{14, 30}));
    CHECK((Time::fromString("0:00") == Time{0, 0}));
    CHECK((Time{8, 59} < Time{9, 0}));
    CHECK((Time{9, 0} < Time{9, 1}));
    CHECK(!(Time{10, 0} < Time{9, 59}));
    CHECK((Time{9, 0} != Time{9, 1}));
    CHECK(!(Time{24, 0}.isValid()));
    CHECK(!(Time{-1, 0}.isValid()));
    CHECK(!(Time{9, 60}.isValid()));
    CHECK(!(Time{9, -1}.isValid()));
    CHECK_THROWS(InvalidInputError, Time::fromString("9am"));
    CHECK_THROWS(InvalidInputError, Time::fromString("09-30"));
    CHECK_THROWS(InvalidInputError, Time::fromString("25:00"));
    CHECK_THROWS(InvalidInputError, Time::fromString("09:30 pm"));
}

// ---------------- Billing and insurance ----------------
TEST(patient_billing) {
    Patient p(1, "Ann", "", "Flu", "Aetna", 40, 64, 150);
    CHECK(p.getInsurance() == "Aetna");
    CHECK(near(p.getAmountDue(), 0));
    CHECK(p.display().find("insurance: Aetna") != std::string::npos);
    CHECK(p.display().find("due: $0.00") != std::string::npos);

    p.addCharge(120);
    p.addCharge(85.5);
    CHECK(near(p.getAmountDue(), 205.5));
    p.makePayment(100);
    CHECK(near(p.getAmountDue(), 105.5));
    CHECK(p.display().find("due: $105.50") != std::string::npos);
    p.makePayment(105.5);
    CHECK(near(p.getAmountDue(), 0));

    CHECK_THROWS(InvalidInputError, p.addCharge(-1));
    CHECK_THROWS(InvalidInputError, p.makePayment(0));
    CHECK_THROWS(InvalidInputError, p.makePayment(-5));
    CHECK_THROWS(InvalidInputError, p.makePayment(1));   // owes nothing

    p.setInsurance("");
    CHECK(p.display().find("insurance: (none)") != std::string::npos);
}

TEST(doctor_procedures) {
    Doctor d("Smith", "", "GA-1", "Family Medicine", {Procedure::Checkup, Procedure::Checkup});
    CHECK(d.getProcedures().size() == 1);   // duplicate ignored
    CHECK(d.canDo(Procedure::Checkup));
    CHECK(!d.canDo(Procedure::Surgery));
    d.addProcedure(Procedure::XRay);
    CHECK(d.proceduresText() == "Checkup, X-ray");
    CHECK(d.display().find("does: Checkup, X-ray") != std::string::npos);
    d.removeProcedure(Procedure::Checkup);
    d.removeProcedure(Procedure::XRay);
    CHECK(d.getProcedures().empty());
    CHECK(d.proceduresText() == "(none)");
}

TEST(clinic_booking_rules) {
    Clinic clinic;
    Doctor& smith = clinic.addDoctor("Smith", "", "GA-1", "Family", {Procedure::Checkup});
    Doctor& lee = clinic.addDoctor("Lee", "", "GA-2", "Cardiology", {Procedure::Checkup, Procedure::Surgery});
    Patient& ann = clinic.addPatient("Ann", "", "Flu", "Aetna", 40, 64, 150);
    Patient& bo = clinic.addPatient("Bo", "", "", "", 20, 70, 170);

    // Booking adds the procedure's price to the amount due.
    clinic.scheduleAppointment(ann, smith, {2026, 12, 1}, {9, 0}, Procedure::Checkup);
    CHECK(near(ann.getAmountDue(), 120));
    clinic.scheduleAppointment(ann, lee, {2026, 12, 2}, {9, 0}, Procedure::Surgery);
    CHECK(near(ann.getAmountDue(), 1620));

    // A doctor can only do their own procedures.
    CHECK_THROWS(InvalidInputError,
                 clinic.scheduleAppointment(bo, smith, {2026, 12, 3}, {9, 0}, Procedure::Surgery));

    // No double booking: same doctor, same date and time.
    CHECK(clinic.isBooked(smith, {2026, 12, 1}, {9, 0}));
    CHECK(!clinic.isBooked(smith, {2026, 12, 1}, {9, 30}));
    CHECK_THROWS(ScheduleFullError,
                 clinic.scheduleAppointment(bo, smith, {2026, 12, 1}, {9, 0}, Procedure::Checkup));
    clinic.scheduleAppointment(bo, smith, {2026, 12, 1}, {9, 30}, Procedure::Checkup);   // other time ok
    clinic.scheduleAppointment(bo, lee, {2026, 12, 1}, {9, 0}, Procedure::Checkup);      // other doctor ok

    CHECK_THROWS(InvalidInputError,
                 clinic.scheduleAppointment(bo, lee, {2026, 12, 5}, {25, 0}, Procedure::Checkup));
    CHECK(near(bo.getAmountDue(), 240));   // failed bookings didn't charge

    // Calendar sorts by date, then time.
    std::vector<Event*> cal = clinic.listCalendar();
    CHECK((cal[0]->getTime() == Time{9, 0}));
    CHECK((cal[2]->getTime() == Time{9, 30}));
    CHECK((cal[3]->getDate() == Date{2026, 12, 2}));

    CHECK_THROWS(InvalidInputError, clinic.addPatient("Cy", "", "", "Blue|Cross", 20, 70, 170));
}

// ---------------- Roster template ----------------
TEST(roster_add_and_full) {
    Roster<int, 3> r;
    CHECK(r.empty());
    CHECK(r.capacity() == 3);
    r.add(10);
    r.add(20);
    int& last = r.add(30);
    CHECK(last == 30);
    CHECK(r.size() == 3);
    CHECK(r.isFull());
    CHECK_THROWS(RosterFullError, r.add(40));
    CHECK_THROWS(ClinicError, r.add(40));   // also catchable as the base class
}

TEST(roster_access_and_find) {
    Roster<std::string, 4> r;
    r.add("a");
    r.add("b");
    CHECK(r.at(1) == "b");
    const Roster<std::string, 4>& cr = r;
    CHECK(cr.at(0) == "a");
    CHECK_THROWS(std::out_of_range, r.at(2));
    CHECK_THROWS(std::out_of_range, cr.at(5));

    CHECK(r.findIf([](const std::string& s) { return s == "b"; }) == &r.at(1));
    CHECK(r.findIf([](const std::string& s) { return s == "z"; }) == nullptr);
    CHECK(cr.findIf([](const std::string& s) { return s == "a"; }) == &cr.at(0));
    CHECK(cr.findIf([](const std::string& s) { return s == "z"; }) == nullptr);

    std::string joined;
    for (const std::string& s : cr) joined += s;
    CHECK(joined == "ab");

    r.clear();
    CHECK(r.size() == 0);
    CHECK(r.begin() == r.end());
}

// ---------------- Recursive merge sort ----------------
TEST(merge_sort) {
    std::vector<int> empty;
    mergeSort(empty, [](int a, int b) { return a < b; });
    CHECK(empty.empty());

    std::vector<int> v = {5, 3, 9, 1, 3, 8, 2};
    mergeSort(v, [](int a, int b) { return a < b; });
    CHECK((v == std::vector<int>{1, 2, 3, 3, 5, 8, 9}));

    mergeSort(v, [](int a, int b) { return a > b; });
    CHECK((v == std::vector<int>{9, 8, 5, 3, 3, 2, 1}));

    // Stable: equal keys keep their order.
    std::vector<std::pair<int, char>> pairs = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}};
    mergeSort(pairs, [](const auto& a, const auto& b) { return a.first < b.first; });
    CHECK(pairs[0].second == 'b');
    CHECK(pairs[1].second == 'd');
    CHECK(pairs[2].second == 'a');
    CHECK(pairs[3].second == 'c');
}

// ---------------- Clinic: adding ----------------
TEST(clinic_add_validation) {
    Sample s;
    CHECK(s.clinic.doctorCount() == 2);
    CHECK(s.clinic.patientCount() == 2);
    CHECK(s.jane->getId() == 1);
    CHECK(s.john->getId() == 2);

    CHECK_THROWS(InvalidInputError, s.clinic.addDoctor("", "", "GA-9", "", ALL));
    CHECK_THROWS(InvalidInputError, s.clinic.addDoctor("X", "", "", "", ALL));
    CHECK_THROWS(InvalidInputError, s.clinic.addDoctor("X", "", "GA-1", "", ALL));   // duplicate license
    CHECK_THROWS(InvalidInputError, s.clinic.addDoctor("X|Y", "", "GA-9", "", ALL));
    CHECK_THROWS(InvalidInputError, s.clinic.addDoctor("X", "a\nb", "GA-9", "", ALL));

    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("", "", "", "", 30, 60, 150));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", -1, 60, 150));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", 131, 60, 150));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", 30, 0, 150));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", 30, 121, 150));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", 30, 60, 0));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "", "", 30, 60, 1501));
    CHECK_THROWS(InvalidInputError, s.clinic.addPatient("A", "", "bad|text", "", 30, 60, 150));
    CHECK(s.clinic.patientCount() == 2);   // nothing was added by the failed calls
}

TEST(clinic_capacity_limits) {
    Clinic clinic;
    for (std::size_t i = 0; i < Clinic::MAX_DOCTORS; ++i)
        clinic.addDoctor("Doc", "", "L" + std::to_string(i), "", ALL);
    CHECK_THROWS(RosterFullError, clinic.addDoctor("Doc", "", "extra", "", ALL));

    for (std::size_t i = 0; i < Clinic::MAX_PATIENTS; ++i)
        clinic.addPatient("P" + std::to_string(i), "", "", "", 30, 60, 150);
    CHECK_THROWS(RosterFullError, clinic.addPatient("extra", "", "", "", 30, 60, 150));

    // Fill the calendar: 20 doctors x 8 per day, spread over several days.
    Patient& p = *clinic.findPatient(1);
    std::size_t booked = 0;
    for (int day = 1; booked < Clinic::MAX_EVENTS; ++day)
        for (std::size_t d = 0; d < Clinic::MAX_DOCTORS && booked < Clinic::MAX_EVENTS; ++d)
            for (int slot = 0; slot < Clinic::MAX_APPOINTMENTS_PER_DAY && booked < Clinic::MAX_EVENTS; ++slot) {
                clinic.scheduleAppointment(p, *clinic.findDoctor("L" + std::to_string(d)),
                                           {2027, 1, day}, {8 + slot, 0}, Procedure::Checkup);
                ++booked;
            }
    CHECK(clinic.eventCount() == Clinic::MAX_EVENTS);
    CHECK_THROWS(RosterFullError,
                 clinic.scheduleAppointment(p, *clinic.findDoctor("L0"), {2027, 6, 1}, NINE, Procedure::Checkup));
}

// ---------------- Clinic: doctors and appointments ----------------
TEST(clinic_assign_doctor) {
    Sample s;
    s.clinic.assignDoctor(*s.jane, *s.smith);
    CHECK(s.jane->getDoctor() == s.smith);
    CHECK(s.smith->getPatients().size() == 1);
    CHECK(s.jane->display().find("doctor: Smith") != std::string::npos);

    s.clinic.assignDoctor(*s.jane, *s.lee);   // moving to a new doctor
    CHECK(s.jane->getDoctor() == s.lee);
    CHECK(s.smith->getPatients().empty());
    CHECK(s.lee->getPatients().size() == 1);
}

TEST(clinic_schedule) {
    Sample s;
    Event& e = s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 10}, NINE, Procedure::Consultation);
    CHECK(e.getPatient() == s.jane);
    CHECK((s.jane->getNextAppointment() == Date{2026, 12, 10}));
    CHECK(s.jane->getDoctor() == s.lee);   // assigned automatically

    s.clinic.scheduleAppointment(*s.jane, *s.smith, {2026, 12, 5}, NINE, Procedure::Checkup);
    CHECK((s.jane->getNextAppointment() == Date{2026, 12, 5}));   // earlier date wins
    CHECK(s.jane->getDoctor() == s.lee);                         // existing doctor kept

    s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 20}, NINE, Procedure::Checkup);
    CHECK((s.jane->getNextAppointment() == Date{2026, 12, 5}));   // later date doesn't replace it

    CHECK_THROWS(InvalidInputError,
                 s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 2, 30}, NINE, Procedure::Checkup));
    CHECK_THROWS(InvalidInputError,
                 s.clinic.scheduleAppointment(*s.jane, *s.lee, Date{}, NINE, Procedure::Checkup));
}

TEST(clinic_schedule_full_day) {
    Sample s;
    Date day{2026, 12, 15};
    for (int i = 0; i < Clinic::MAX_APPOINTMENTS_PER_DAY; ++i)
        s.clinic.scheduleAppointment(*s.john, *s.smith, day, {8 + i, 0}, Procedure::Checkup);
    CHECK(s.clinic.appointmentCount(*s.smith, day) == Clinic::MAX_APPOINTMENTS_PER_DAY);
    CHECK_THROWS(ScheduleFullError, s.clinic.scheduleAppointment(*s.jane, *s.smith, day, {17, 30}, Procedure::Checkup));
    // Another doctor, or another day, is still fine.
    s.clinic.scheduleAppointment(*s.jane, *s.lee, day, NINE, Procedure::Checkup);
    s.clinic.scheduleAppointment(*s.jane, *s.smith, {2026, 12, 16}, NINE, Procedure::Checkup);
    CHECK(s.clinic.appointmentCount(*s.lee, day) == 1);
}

// ---------------- Clinic: lists and searches ----------------
TEST(clinic_lists_and_searches) {
    Sample s;
    s.clinic.addPatient("adam smith", "", "", "", 20, 60, 150);
    std::vector<Patient*> all = s.clinic.listPatients();
    CHECK(all.size() == 3);
    CHECK(all[0]->getName() == "adam smith");   // A-Z ignoring case
    CHECK(all[1]->getName() == "Jane Doe");
    CHECK(all[2]->getName() == "john roe");

    CHECK(s.clinic.searchByName("JO").size() == 1);
    CHECK(s.clinic.searchByName("o").size() == 2);
    CHECK(s.clinic.searchByName("zzz").empty());
    CHECK(s.clinic.searchByName("").size() == 3);

    s.clinic.scheduleAppointment(*s.john, *s.smith, {2026, 12, 20}, NINE, Procedure::Checkup);
    s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 1}, NINE, Procedure::Surgery);
    s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 20}, NINE, Procedure::BloodTest);

    std::vector<Event*> cal = s.clinic.listCalendar();
    CHECK(cal.size() == 3);
    CHECK((cal[0]->getDate() == Date{2026, 12, 1}));
    CHECK(cal[1]->getPatient() == s.john);   // same day: booking order kept
    CHECK(cal[2]->getPatient() == s.jane);

    CHECK(s.clinic.searchByDate({2026, 12, 20}).size() == 2);
    CHECK(s.clinic.searchByDate({2026, 12, 2}).empty());

    std::vector<Event*> janes = s.clinic.appointmentsFor(*s.jane);
    CHECK(janes.size() == 2);
    CHECK(janes[0]->getProcedure() == Procedure::Surgery);
}

TEST(clinic_list_doctors) {
    Sample s;
    s.clinic.addDoctor("adams", "", "GA-3", "Pediatrics", ALL);
    std::vector<Doctor*> docs = s.clinic.listDoctors();
    CHECK(docs.size() == 3);
    CHECK(docs[0]->getName() == "adams");   // A-Z ignoring case
    CHECK(docs[1] == s.lee);
    CHECK(docs[2] == s.smith);
    CHECK(Clinic().listDoctors().empty());
}

TEST(clinic_find) {
    Sample s;
    CHECK(s.clinic.findPatient(2) == s.john);
    CHECK(s.clinic.findPatient(99) == nullptr);
    CHECK(s.clinic.findDoctor("GA-2") == s.lee);
    CHECK(s.clinic.findDoctor("nope") == nullptr);
    CHECK(s.clinic.findDoctorByName("sMiTh") == s.smith);
    CHECK(s.clinic.findDoctorByName("Who") == nullptr);
}

TEST(clinic_directory_polymorphism) {
    Sample s;
    std::vector<const Person*> people = s.clinic.allPeople();
    CHECK(people.size() == 4);
    CHECK(people[0]->role() == "Patient");
    CHECK(people[3]->role() == "Doctor");
    std::string text = s.clinic.directory();
    CHECK(text.find("Patient: #1 Jane Doe") != std::string::npos);
    CHECK(text.find("Doctor: Dr. Lee") != std::string::npos);
}

TEST(clinic_monthly_revenue) {
    Sample s;
    CHECK(near(s.clinic.monthlyRevenue(2026, 12), 0));
    s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 1}, NINE, Procedure::Surgery);      // 1500
    s.clinic.scheduleAppointment(*s.john, *s.smith, {2026, 12, 9}, NINE, Procedure::Checkup);    // 120
    s.clinic.scheduleAppointment(*s.john, *s.smith, {2027, 12, 9}, NINE, Procedure::Checkup);    // other year
    s.clinic.scheduleAppointment(*s.john, *s.smith, {2026, 11, 9}, NINE, Procedure::Vaccination);// other month
    CHECK(near(s.clinic.monthlyRevenue(2026, 12), 1620));
    CHECK(near(s.clinic.monthlyRevenue(2026, 11), 60));
    CHECK(near(s.clinic.monthlyRevenue(2025, 1), 0));
}

// ---------------- Clinic: files ----------------
TEST(clinic_save_and_load) {
    TempFolder folder("save_load");
    {
        Sample s;
        s.clinic.assignDoctor(*s.jane, *s.lee);
        s.jane->setLastAppointment({2026, 10, 2});
        s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 20}, NINE, Procedure::XRay);
        s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 1}, NINE, Procedure::Checkup);
        s.clinic.addPatient("No Doctor", "", "", "", 10, 50, 80);
        s.jane->setInsurance("Aetna");
        s.jane->makePayment(20);
        s.clinic.findDoctor("GA-1")->removeProcedure(Procedure::Surgery);
        s.clinic.save(folder.str() + "/");   // trailing slash is fine
    }

    Clinic loaded;
    loaded.addDoctor("Old", "", "OLD-1", "", ALL);   // should be wiped by load
    loaded.load(folder.str());
    CHECK(loaded.doctorCount() == 2);
    CHECK(loaded.patientCount() == 3);
    CHECK(loaded.eventCount() == 2);
    CHECK(loaded.findDoctor("OLD-1") == nullptr);

    Patient* jane = loaded.findPatient(1);
    CHECK(jane != nullptr);
    CHECK(jane->getName() == "Jane Doe");
    CHECK(jane->getAddress() == "5 Oak Ave");
    CHECK(jane->getAge() == 54);
    CHECK((jane->getLastAppointment() == Date{2026, 10, 2}));
    CHECK((jane->getNextAppointment() == Date{2026, 12, 1}));
    CHECK(jane->getDoctor() == loaded.findDoctor("GA-2"));
    CHECK(jane->getInsurance() == "Aetna");
    CHECK(near(jane->getAmountDue(), 350));   // 250 + 120 - 20 payment
    CHECK(!loaded.findDoctor("GA-1")->canDo(Procedure::Surgery));
    CHECK(loaded.findDoctor("GA-1")->canDo(Procedure::XRay));
    CHECK((loaded.listCalendar()[0]->getTime() == Time{9, 0}));
    CHECK(loaded.findPatient(3)->getDoctor() == nullptr);
    CHECK(loaded.findPatient(2)->getDoctor() == nullptr);
    CHECK(near(loaded.monthlyRevenue(2026, 12), 370));
    CHECK(loaded.listCalendar()[0]->getProcedure() == Procedure::Checkup);

    // New patients continue numbering after the loaded ones.
    CHECK(loaded.addPatient("New", "", "", "", 1, 20, 10).getId() == 4);
}

TEST(clinic_save_errors) {
    Sample s;
    CHECK_THROWS(FileError, s.clinic.save("/this/folder/does/not/exist"));
    CHECK_THROWS(FileError, Clinic().load("/this/folder/does/not/exist"));
}

// Loads one damaged set of files and checks that it fails cleanly.
static void expectBadLoad(const std::string& name, const std::string& doctors,
                          const std::string& patients, const std::string& events) {
    TempFolder folder(name);
    folder.write("doctors.txt", doctors);
    folder.write("patients.txt", patients);
    folder.write("events.txt", events);
    Clinic clinic;
    clinic.addDoctor("Keep", "", "K-1", "", ALL);
    CHECK_THROWS(FileError, clinic.load(folder.str()));
    CHECK(clinic.doctorCount() == 0);   // left empty, not half-loaded
    CHECK(clinic.patientCount() == 0);
}

TEST(clinic_load_errors) {
    const std::string doc = "Smith|addr|GA-1|Family|0,2\n";
    const std::string pat = "1|Ann|addr|Flu|Aetna|120|40|64|150|(none)|(none)|GA-1\n";
    auto patWith = [](const std::string& line) { return line + "\n"; };

    // Good files with blank lines, a doctor with no procedures and empty last fields load fine.
    {
        TempFolder folder("good");
        folder.write("doctors.txt", "\n" + doc + "Lee|a|GA-2|Cardio|\n\n");
        folder.write("patients.txt", "\n3|Bo|a|b||0|5|40|50|(none)|(none)|\n" + pat);
        folder.write("events.txt", "\n1|GA-1|2026-12-01|09:30|0\n");
        Clinic clinic;
        clinic.load(folder.str());
        CHECK(clinic.patientCount() == 2);
        CHECK(clinic.eventCount() == 1);
        CHECK(clinic.findDoctor("GA-2")->getProcedures().empty());
        CHECK(clinic.findDoctor("GA-1")->canDo(Procedure::BloodTest));
        CHECK(near(clinic.findPatient(1)->getAmountDue(), 120));   // not charged twice
        CHECK((clinic.listCalendar()[0]->getTime() == Time{9, 30}));
        CHECK(clinic.addPatient("New", "", "", "", 1, 20, 10).getId() == 4);
    }

    expectBadLoad("doc_fields", "Smith|GA-1\n", pat, "");
    expectBadLoad("doc_invalid", "|addr|GA-1|Family|0\n", pat, "");
    expectBadLoad("doc_procedure", "Smith|addr|GA-1|Family|0,9\n", pat, "");
    expectBadLoad("doc_proc_number", "Smith|addr|GA-1|Family|zero\n", pat, "");
    expectBadLoad("pat_fields", doc, "1|Ann\n", "");
    expectBadLoad("pat_number", doc, patWith("1|Ann|addr|Flu|Aetna|0|forty|64|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_trailing", doc, patWith("1|Ann|addr|Flu|Aetna|0|40x|64|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_height", doc, patWith("1|Ann|addr|Flu|Aetna|0|40|6.4.1|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_due", doc, patWith("1|Ann|addr|Flu|Aetna|-5|40|64|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_id", doc, patWith("0|Ann|addr|Flu|Aetna|0|40|64|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_dup_id", doc, pat + pat, "");
    expectBadLoad("pat_age", doc, patWith("1|Ann|addr|Flu|Aetna|0|400|64|150|(none)|(none)|GA-1"), "");
    expectBadLoad("pat_date", doc, patWith("1|Ann|addr|Flu|Aetna|0|40|64|150|2026-99-01|(none)|GA-1"), "");
    expectBadLoad("pat_doctor", doc, patWith("1|Ann|addr|Flu|Aetna|0|40|64|150|(none)|(none)|NOPE"), "");
    expectBadLoad("ev_fields", doc, pat, "1|GA-1\n");
    expectBadLoad("ev_patient", doc, pat, "9|GA-1|2026-12-01|09:00|0\n");
    expectBadLoad("ev_doctor", doc, pat, "1|NOPE|2026-12-01|09:00|0\n");
    expectBadLoad("ev_date", doc, pat, "1|GA-1|2026-13-01|09:00|0\n");
    expectBadLoad("ev_no_date", doc, pat, "1|GA-1|(none)|09:00|0\n");
    expectBadLoad("ev_time", doc, pat, "1|GA-1|2026-12-01|25:00|0\n");
    expectBadLoad("ev_procedure", doc, pat, "1|GA-1|2026-12-01|09:00|42\n");
    expectBadLoad("ev_number", doc, pat, "x|GA-1|2026-12-01|09:00|0\n");

    // Missing files: an error, and the data already loaded is kept.
    {
        TempFolder folder("missing_patients");
        folder.write("doctors.txt", doc);
        Clinic clinic;
        clinic.addDoctor("Keep", "", "K-1", "", {});
        CHECK_THROWS(FileError, clinic.load(folder.str()));
        CHECK(clinic.findDoctor("K-1") != nullptr);
    }
    {
        TempFolder folder("missing_events");
        folder.write("doctors.txt", doc);
        folder.write("patients.txt", pat);
        CHECK_THROWS(FileError, Clinic().load(folder.str()));
    }
}

TEST(clinic_load_too_many_events) {
    TempFolder folder("too_many_events");
    folder.write("doctors.txt", "Smith|addr|GA-1|Family|0\n");
    folder.write("patients.txt", "1|Ann|addr|Flu||0|40|64|150|(none)|(none)|GA-1\n");
    std::string events;
    for (std::size_t i = 0; i <= Clinic::MAX_EVENTS; ++i) events += "1|GA-1|2026-12-01|09:00|0\n";
    folder.write("events.txt", events);
    CHECK_THROWS(FileError, Clinic().load(folder.str()));
}

TEST(clinic_save_to_current_folder_name) {
    // An empty folder name means "the current folder".
    fs::path old = fs::current_path();
    TempFolder folder("cwd");
    fs::current_path(folder.path);
    Sample s;
    s.clinic.save("");
    Clinic loaded;
    loaded.load("");
    fs::current_path(old);
    CHECK(loaded.patientCount() == 2);
}

TEST(clinic_clear) {
    Sample s;
    s.clinic.scheduleAppointment(*s.jane, *s.lee, {2026, 12, 1}, NINE, Procedure::Checkup);
    s.clinic.clear();
    CHECK(s.clinic.patientCount() == 0);
    CHECK(s.clinic.doctorCount() == 0);
    CHECK(s.clinic.eventCount() == 0);
    CHECK(s.clinic.addPatient("A", "", "", "", 1, 20, 10).getId() == 1);
}

// ---------------- Input helpers (do/while loops) ----------------
TEST(input_read_int) {
    std::istringstream in("abc\n99\n7\n");
    std::ostringstream out;
    CHECK(readInt(in, out, "> ", 1, 10) == 7);
    CHECK(out.str().find("from 1 to 10") != std::string::npos);

    std::istringstream empty("");
    CHECK_THROWS(InvalidInputError, readInt(empty, out, "> ", 1, 10));
}

TEST(input_read_double) {
    std::istringstream in("x\n-5\n62.5\n");
    std::ostringstream out;
    CHECK(near(readDouble(in, out, "> ", 1, 120), 62.5));
    CHECK(out.str().find("Please enter a number") != std::string::npos);

    std::istringstream empty("");
    CHECK_THROWS(InvalidInputError, readDouble(empty, out, "> ", 1, 10));
}

TEST(input_read_line) {
    std::istringstream in("\nJane\n");
    std::ostringstream out;
    CHECK(readLine(in, out, "Name: ", false) == "Jane");
    CHECK(out.str().find("can't be empty") != std::string::npos);

    std::istringstream blank("\n");
    CHECK(readLine(blank, out, "Optional: ", true).empty());

    std::istringstream empty("");
    CHECK_THROWS(InvalidInputError, readLine(empty, out, "Name: ", false));
}

TEST(input_read_date) {
    std::istringstream in("tomorrow\n(none)\n2026-12-25\n");
    std::ostringstream out;
    CHECK((readDate(in, out, "Date: ") == Date{2026, 12, 25}));
    CHECK(out.str().find("Invalid date") != std::string::npos);
    CHECK(out.str().find("Please enter a date") != std::string::npos);
}

TEST(input_read_time) {
    std::istringstream in("noon\n14:45\n");
    std::ostringstream out;
    CHECK((readTime(in, out, "Time: ") == Time{14, 45}));
    CHECK(out.str().find("Invalid time") != std::string::npos);
}

// ---------------- runner ----------------
int main() {
    for (auto& [name, fn] : registry()) {
        currentTest = name;
        int checksBefore = checks, failuresBefore = failures;
        try {
            fn();
        } catch (const std::exception& e) {
            ++failures;
            std::cout << "FAIL [" << name << "] unexpected exception: " << e.what() << '\n';
        }
        std::cout << (failures == failuresBefore ? "PASS  " : "FAIL  ") << name
                  << " (" << (checks - checksBefore) << " checks)\n";
    }
    std::cout << registry().size() << " tests, " << checks << " checks, "
              << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}

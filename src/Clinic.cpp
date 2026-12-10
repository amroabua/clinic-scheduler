#include "Clinic.h"
#include "Sort.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace {

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Text fields are saved with '|' between them, one record per line,
// so those characters can't appear inside a field.
void checkText(const std::string& value, const std::string& field, bool required) {
    if (required && value.empty())
        throw InvalidInputError(field + " can't be empty");
    if (value.find('|') != std::string::npos || value.find('\n') != std::string::npos)
        throw InvalidInputError(field + " can't contain '|' or a line break");
}

bool byName(const Patient* a, const Patient* b) {
    return toLower(a->getName()) < toLower(b->getName());
}

bool byDate(const Event* a, const Event* b) {
    return a->isBefore(*b);   // date first, then time
}

// Recursion: total cost of the events in [first, first + count) that fall in year/month.
double revenueFrom(const Event* first, std::size_t count, int year, int month) {
    if (count == 0) return 0.0;   // base case
    const Date& d = first->getDate();
    double here = (d.year == year && d.month == month) ? first->getCost() : 0.0;
    return here + revenueFrom(first + 1, count - 1, year, month);
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream in(line);
    while (std::getline(in, field, '|')) fields.push_back(field);
    if (!line.empty() && line.back() == '|') fields.push_back("");
    return fields;
}

std::string joinPath(const std::string& folder, const std::string& file) {
    if (folder.empty()) return file;
    char last = folder.back();
    return (last == '/' || last == '\\') ? folder + file : folder + "/" + file;
}

std::ofstream openForWrite(const std::string& path) {
    std::ofstream out(path);
    if (!out) throw FileError("Can't write " + path);
    return out;
}

std::ifstream openForRead(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw FileError("Can't open " + path);
    return in;
}

int toInt(const std::string& text) {
    std::size_t used = 0;
    int value = std::stoi(text, &used);
    if (used != text.size()) throw std::invalid_argument(text);
    return value;
}

double toDouble(const std::string& text) {
    std::size_t used = 0;
    double value = std::stod(text, &used);
    if (used != text.size()) throw std::invalid_argument(text);
    return value;
}

}  // namespace

// ---------------- Adding data ----------------

Doctor& Clinic::addDoctor(const std::string& name, const std::string& address,
                          const std::string& license, const std::string& specialty,
                          const std::vector<Procedure>& procedures) {
    checkText(name, "Doctor name", true);
    checkText(address, "Address", false);
    checkText(license, "License", true);
    checkText(specialty, "Specialty", false);
    if (findDoctor(license))
        throw InvalidInputError("A doctor with license " + license + " already exists");
    if (doctors.isFull())
        throw RosterFullError("The office already has the maximum of " +
                              std::to_string(MAX_DOCTORS) + " doctors");
    return doctors.add(Doctor(name, address, license, specialty, procedures));
}

Patient& Clinic::addPatient(const std::string& name, const std::string& address,
                            const std::string& condition, const std::string& insurance,
                            int age, double heightIn, double weightLb) {
    checkText(name, "Patient name", true);
    checkText(address, "Address", false);
    checkText(condition, "Condition", false);
    checkText(insurance, "Insurance", false);
    if (age < 0 || age > 130) throw InvalidInputError("Age must be between 0 and 130");
    if (heightIn <= 0 || heightIn > 120) throw InvalidInputError("Height must be between 0 and 120 inches");
    if (weightLb <= 0 || weightLb > 1500) throw InvalidInputError("Weight must be between 0 and 1500 pounds");
    if (patients.isFull())
        throw RosterFullError("The office already has the maximum of " +
                              std::to_string(MAX_PATIENTS) + " patients");
    return patients.add(Patient(nextPatientId++, name, address, condition, insurance,
                                age, heightIn, weightLb));
}

void Clinic::assignDoctor(Patient& patient, Doctor& doctor) {
    if (patient.getDoctor()) patient.getDoctor()->removePatient(&patient);
    patient.setDoctor(&doctor);
    doctor.addPatient(&patient);
}

Event& Clinic::scheduleAppointment(Patient& patient, Doctor& doctor, const Date& date,
                                   const Time& time, Procedure procedure) {
    if (!date.isValid())
        throw InvalidInputError("Invalid appointment date " + date.toString());
    if (!time.isValid())
        throw InvalidInputError("Invalid appointment time " + time.toString());
    if (!doctor.canDo(procedure))
        throw InvalidInputError("Dr. " + doctor.getName() + " doesn't do " + procedureName(procedure) +
                                " (does: " + doctor.proceduresText() + ")");
    if (isBooked(doctor, date, time))
        throw ScheduleFullError("Dr. " + doctor.getName() + " already has an appointment on " +
                                date.toString() + " at " + time.toString());
    if (appointmentCount(doctor, date) >= MAX_APPOINTMENTS_PER_DAY)
        throw ScheduleFullError("Dr. " + doctor.getName() + " is fully booked on " + date.toString());
    if (events.isFull())
        throw RosterFullError("The calendar is full (" + std::to_string(MAX_EVENTS) + " appointments)");

    Event& event = events.add(Event(&patient, &doctor, date, time, procedure));
    patient.addCharge(event.getCost());
    if (!patient.getNextAppointment().isSet() || date < patient.getNextAppointment())
        patient.setNextAppointment(date);
    if (!patient.getDoctor()) assignDoctor(patient, doctor);
    return event;
}

// ---------------- Lists and searches ----------------

std::vector<Patient*> Clinic::listPatients() {
    std::vector<Patient*> result;
    for (Patient& p : patients) result.push_back(&p);
    mergeSort(result, byName);
    return result;
}

std::vector<Doctor*> Clinic::listDoctors() {
    std::vector<Doctor*> result;
    for (Doctor& d : doctors) result.push_back(&d);
    mergeSort(result, [](const Doctor* a, const Doctor* b) {
        return toLower(a->getName()) < toLower(b->getName());
    });
    return result;
}

std::vector<Event*> Clinic::listCalendar() {
    std::vector<Event*> result;
    for (Event& e : events) result.push_back(&e);
    mergeSort(result, byDate);
    return result;
}

std::vector<Patient*> Clinic::searchByName(const std::string& query) {
    std::vector<Patient*> result;
    const std::string q = toLower(query);
    for (Patient& p : patients)
        if (toLower(p.getName()).find(q) != std::string::npos) result.push_back(&p);
    mergeSort(result, byName);
    return result;
}

std::vector<Event*> Clinic::searchByDate(const Date& date) {
    std::vector<Event*> result;
    for (Event& e : events)
        if (e.getDate() == date) result.push_back(&e);
    return result;
}

std::vector<Event*> Clinic::appointmentsFor(const Patient& patient) {
    std::vector<Event*> result;
    for (Event& e : events)
        if (e.getPatient() == &patient) result.push_back(&e);
    mergeSort(result, byDate);
    return result;
}

std::vector<const Person*> Clinic::allPeople() const {
    std::vector<const Person*> people;
    for (const Patient& p : patients) people.push_back(&p);
    for (const Doctor& d : doctors) people.push_back(&d);
    return people;
}

std::string Clinic::directory() const {
    std::ostringstream out;
    for (const Person* person : allPeople())
        out << person->role() << ": " << *person << '\n';   // display() picked at run time
    return out.str();
}

Patient* Clinic::findPatient(int id) {
    return patients.findIf([id](const Patient& p) { return p.getId() == id; });
}

Doctor* Clinic::findDoctor(const std::string& license) {
    return doctors.findIf([&license](const Doctor& d) { return d.getLicense() == license; });
}

Doctor* Clinic::findDoctorByName(const std::string& name) {
    const std::string n = toLower(name);
    return doctors.findIf([&n](const Doctor& d) { return toLower(d.getName()) == n; });
}

int Clinic::appointmentCount(const Doctor& doctor, const Date& date) const {
    int count = 0;
    for (const Event& e : events)
        if (e.getDoctor() == &doctor && e.getDate() == date) ++count;
    return count;
}

bool Clinic::isBooked(const Doctor& doctor, const Date& date, const Time& time) const {
    for (const Event& e : events)
        if (e.getDoctor() == &doctor && e.getDate() == date && e.getTime() == time) return true;
    return false;
}

double Clinic::monthlyRevenue(int year, int month) const {
    return revenueFrom(events.begin(), events.size(), year, month);
}

// ---------------- Files ----------------
// doctors.txt : name|address|license|specialty|procedureNumbers (e.g. 0,1,3)
// patients.txt: id|name|address|condition|insurance|amountDue|age|height|weight|last|next|doctorLicense
// events.txt  : patientId|doctorLicense|date|time|procedureNumber

void Clinic::save(const std::string& folder) const {
    std::ofstream doctorFile = openForWrite(joinPath(folder, "doctors.txt"));
    for (const Doctor& d : doctors)
    {
        doctorFile << d.getName() << '|' << d.getAddress() << '|'
                   << d.getLicense() << '|' << d.getSpecialty() << '|';
        for (std::size_t i = 0; i < d.getProcedures().size(); ++i)
            doctorFile << (i > 0 ? "," : "") << static_cast<int>(d.getProcedures()[i]);
        doctorFile << '\n';
    }

    std::ofstream patientFile = openForWrite(joinPath(folder, "patients.txt"));
    for (const Patient& p : patients)
        patientFile << p.getId() << '|' << p.getName() << '|' << p.getAddress() << '|'
                    << p.getCondition() << '|' << p.getInsurance() << '|'
                    << p.getAmountDue() << '|' << p.getAge() << '|' << p.getHeight() << '|'
                    << p.getWeight() << '|' << p.getLastAppointment().toString() << '|'
                    << p.getNextAppointment().toString() << '|'
                    << (p.getDoctor() ? p.getDoctor()->getLicense() : "") << '\n';

    std::ofstream eventFile = openForWrite(joinPath(folder, "events.txt"));
    for (const Event& e : events)
        eventFile << e.getPatient()->getId() << '|' << e.getDoctor()->getLicense() << '|'
                  << e.getDate().toString() << '|' << e.getTime().toString() << '|'
                  << static_cast<int>(e.getProcedure()) << '\n';
}

void Clinic::load(const std::string& folder) {
    // Make sure all three files are there before throwing anything away,
    // so pressing Load by mistake doesn't wipe the clinic.
    for (const char* name : {"doctors.txt", "patients.txt", "events.txt"})
        openForRead(joinPath(folder, name));
    clear();
    try {
        loadFiles(folder);
    } catch (...) {
        clear();   // don't leave half-loaded data behind
        throw;
    }
}

void Clinic::loadFiles(const std::string& folder) {
    std::string line;
    int lineNumber = 0;
    std::string fileName;

    // Turns any parsing problem into a FileError that says where it happened.
    auto fail = [&](const std::string& why) {
        throw FileError(fileName + " line " + std::to_string(lineNumber) + ": " + why);
    };

    fileName = "doctors.txt";
    std::ifstream doctorFile = openForRead(joinPath(folder, fileName));
    while (std::getline(doctorFile, line)) {
        ++lineNumber;
        if (line.empty()) continue;
        std::vector<std::string> f = split(line);
        if (f.size() != 5) fail("expected 5 fields");
        try {
            std::vector<Procedure> procedures;
            std::istringstream list(f[4]);
            std::string code;
            while (std::getline(list, code, ',')) procedures.push_back(procedureFromInt(toInt(code)));
            addDoctor(f[0], f[1], f[2], f[3], procedures);
        } catch (const ClinicError& e) {
            fail(e.what());
        } catch (const std::logic_error&) {
            fail("bad number");
        }
    }

    fileName = "patients.txt";
    lineNumber = 0;
    std::ifstream patientFile = openForRead(joinPath(folder, fileName));
    while (std::getline(patientFile, line)) {
        ++lineNumber;
        if (line.empty()) continue;
        std::vector<std::string> f = split(line);
        if (f.size() != 12) fail("expected 12 fields");
        try {
            int id = toInt(f[0]);
            if (id <= 0 || findPatient(id)) fail("bad or duplicate patient id");
            nextPatientId = id;
            Patient& p = addPatient(f[1], f[2], f[3], f[4], toInt(f[6]), toDouble(f[7]), toDouble(f[8]));
            p.addCharge(toDouble(f[5]));
            p.setLastAppointment(Date::fromString(f[9]));
            p.setNextAppointment(Date::fromString(f[10]));
            if (!f[11].empty()) {
                Doctor* d = findDoctor(f[11]);
                if (!d) fail("unknown doctor license " + f[11]);
                assignDoctor(p, *d);
            }
        } catch (const FileError&) {
            throw;
        } catch (const ClinicError& e) {
            fail(e.what());
        } catch (const std::logic_error&) {   // stoi / stod failures
            fail("bad number");
        }
    }
    // Patient ids may have been loaded out of order; continue after the largest.
    for (const Patient& p : patients)
        if (p.getId() >= nextPatientId) nextPatientId = p.getId() + 1;

    fileName = "events.txt";
    lineNumber = 0;
    std::ifstream eventFile = openForRead(joinPath(folder, fileName));
    while (std::getline(eventFile, line)) {
        ++lineNumber;
        if (line.empty()) continue;
        std::vector<std::string> f = split(line);
        if (f.size() != 5) fail("expected 5 fields");
        try {
            Patient* p = findPatient(toInt(f[0]));
            Doctor* d = findDoctor(f[1]);
            if (!p) fail("unknown patient id " + f[0]);
            if (!d) fail("unknown doctor license " + f[1]);
            Date date = Date::fromString(f[2]);
            if (!date.isSet()) fail("missing date");
            Time time = Time::fromString(f[3]);
            Procedure procedure = procedureFromInt(toInt(f[4]));
            if (events.isFull()) fail("too many appointments");
            // Added directly: the saved amount due already includes this charge.
            events.add(Event(p, d, date, time, procedure));
        } catch (const FileError&) {
            throw;
        } catch (const ClinicError& e) {
            fail(e.what());
        } catch (const std::logic_error&) {
            fail("bad number");
        }
    }
}

void Clinic::clear() {
    events.clear();
    patients.clear();
    doctors.clear();
    nextPatientId = 1;
}

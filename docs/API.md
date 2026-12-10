# Clinic Scheduler: Class and Method Reference

This is the programming interface (API) for the Clinic Scheduler. The GUI and the console menu both use it. Every class is listed with its public methods, parameters, return values and the exceptions it can throw.

**Contents**
1. [Overview](#1-overview)
2. [Clinic](#2-clinic) (the class the GUI talks to)
3. [Person](#3-person)
4. [Patient](#4-patient)
5. [Doctor](#5-doctor)
6. [Event](#6-event)
7. [Procedure](#7-procedure)
8. [Date](#8-date)
9. [Time](#9-time)
10. [Roster&lt;T, Capacity&gt;](#10-rostert-capacity)
11. [mergeSort](#11-mergesort)
12. [Exceptions](#12-exceptions)
13. [Input helpers](#13-input-helpers)
14. [Save file format](#14-save-file-format)

---

## 1. Overview

```
              Person (abstract)
              /             \
         Patient           Doctor
             \               /
              \             /
               Event (one appointment: patient + doctor + date + time + procedure)

Clinic owns:  Roster<Patient, 100>   Roster<Doctor, 20>   Roster<Event, 500>
```

- **Clinic** owns every patient, doctor and appointment. Other code gets pointers or references to them from Clinic.
- **Patient** and **Doctor** inherit from **Person** and override `display()` and `role()`.
- **Event** links one patient and one doctor to a date, time and procedure.
- **Roster** is a template fixed-size array. Items never move once added, so pointers stay valid until `Clinic::load()` or `Clinic::clear()`.
- Every error is a subclass of **ClinicError**, and its `what()` message is written so it can be shown to the user as it is.

Header files are in `include/`, and the code is in `src/`.

---

## 2. Clinic
`include/Clinic.h`, `src/Clinic.cpp`

The manager class. The GUI only needs this class (plus reading fields from the objects it returns).

### Limits

| Constant | Value | Meaning |
|---|---|---|
| `MAX_PATIENTS` | 100 | Patients the office can hold |
| `MAX_DOCTORS` | 20 | Doctors the office can hold |
| `MAX_EVENTS` | 500 | Appointments on the calendar |
| `MAX_APPOINTMENTS_PER_DAY` | 8 | Appointments one doctor can have in one day |

A `Clinic` cannot be copied, because its patients, doctors and events point at each other.

### Adding data

#### `Doctor& addDoctor(name, address, license, specialty, procedures)`
Adds a doctor and returns a reference to the stored doctor.

| Parameter | Type | Notes |
|---|---|---|
| `name` | `const std::string&` | Required |
| `address` | `const std::string&` | Optional (may be empty) |
| `license` | `const std::string&` | Required, must be unique |
| `specialty` | `const std::string&` | Optional |
| `procedures` | `const std::vector<Procedure>&` | Procedures this doctor can do. May be empty. |

Throws `InvalidInputError` if the name or license is empty, the license already exists, or any text contains `|` or a line break. Throws `RosterFullError` if there are already 20 doctors.

#### `Patient& addPatient(name, address, condition, insurance, age, heightIn, weightLb)`
Adds a patient, gives them the next patient number, and returns a reference to the stored patient.

| Parameter | Type | Notes |
|---|---|---|
| `name` | `const std::string&` | Required |
| `address`, `condition`, `insurance` | `const std::string&` | Optional |
| `age` | `int` | 0 to 130 |
| `heightIn` | `double` | Inches, more than 0 and at most 120 |
| `weightLb` | `double` | Pounds, more than 0 and at most 1500 |

Throws `InvalidInputError` for an empty name, a number out of range, or text containing `|` or a line break. Throws `RosterFullError` if there are already 100 patients.

#### `void assignDoctor(Patient& patient, Doctor& doctor)`
Makes `doctor` the patient's doctor. If the patient already had a doctor, they are removed from that doctor's list first.

#### `Event& scheduleAppointment(patient, doctor, date, time, procedure)`
Books an appointment and returns the new event. It also:
- adds the procedure's price to the patient's amount due,
- sets the patient's next appointment if this one is sooner (or none was set),
- assigns the doctor to the patient if the patient had no doctor.

| Parameter | Type |
|---|---|
| `patient` | `Patient&` |
| `doctor` | `Doctor&` |
| `date` | `const Date&` |
| `time` | `const Time&` |
| `procedure` | `Procedure` |

Throws:
- `InvalidInputError`: invalid date or time, or the doctor can't do this procedure.
- `ScheduleFullError`: the doctor already has an appointment at that date and time, or already has 8 that day.
- `RosterFullError`: the calendar already has 500 appointments.

If it throws, nothing is booked and nothing is charged.

### Lists and searches

| Method | Returns | GUI button |
|---|---|---|
| `std::vector<Patient*> listPatients()` | All patients, A to Z by name (ignoring case) | List Patients |
| `std::vector<Doctor*> listDoctors()` | All doctors, A to Z by name (ignoring case) | List Doctors |
| `std::vector<Event*> listCalendar()` | All appointments, by date then time | List Calendar |
| `std::vector<Patient*> searchByName(const std::string& query)` | Patients whose name contains `query` (any case), A to Z | Search by Name |
| `std::vector<Event*> searchByDate(const Date& date)` | Appointments on that date | Search by Date |
| `std::vector<Event*> appointmentsFor(const Patient& patient)` | One patient's appointments, by date then time | (patient details) |
| `std::vector<const Person*> allPeople() const` | Every patient, then every doctor, as `Person*` | |
| `std::string directory() const` | One line per person, e.g. `Doctor: Dr. Lee \| ...`, made by calling `display()` on each | Directory |

Sorting uses the recursive `mergeSort` (section 11), which keeps items with equal keys in their original order.

### Finding one item

| Method | Returns |
|---|---|
| `Patient* findPatient(int id)` | The patient with that number, or `nullptr` |
| `Doctor* findDoctor(const std::string& license)` | The doctor with that license, or `nullptr` |
| `Doctor* findDoctorByName(const std::string& name)` | The first doctor with that name (any case), or `nullptr` |

### Schedule and money

| Method | Returns |
|---|---|
| `int appointmentCount(const Doctor&, const Date&) const` | How many appointments the doctor has that day |
| `bool isBooked(const Doctor&, const Date&, const Time&) const` | Whether the doctor already has an appointment at that exact time |
| `double monthlyRevenue(int year, int month) const` | Total price of all appointments in that month. Computed recursively. |

### Files

#### `void save(const std::string& folder) const`
Writes `doctors.txt`, `patients.txt` and `events.txt` into `folder`. An empty string means the current folder. Throws `FileError` if a file can't be written.

#### `void load(const std::string& folder)`
Replaces everything in the clinic with the three files in `folder`. Throws `FileError` if a file is missing or a line is damaged. The message names the file and line number, e.g. `patients.txt line 3: bad number`. If a file is missing, nothing is changed. If a file is damaged, the clinic is left empty rather than half-loaded.

### Other

| Method | Description |
|---|---|
| `void clear()` | Removes everything and restarts patient numbers at 1 |
| `std::size_t patientCount() const` | Number of patients |
| `std::size_t doctorCount() const` | Number of doctors |
| `std::size_t eventCount() const` | Number of appointments |

---

## 3. Person
`include/Person.h`, `src/Person.cpp`

Abstract base class for `Patient` and `Doctor`. It can't be created on its own.

| Method | Description |
|---|---|
| `const std::string& getName() const` / `void setName(const std::string&)` | Name |
| `const std::string& getAddress() const` / `void setAddress(const std::string&)` | Address |
| `virtual std::string display() const = 0` | One-line description for the print area. Each subclass writes its own. |
| `virtual std::string role() const = 0` | `"Patient"` or `"Doctor"` |
| `virtual ~Person()` | Virtual destructor, so subclasses are cleaned up correctly through a `Person*` |

Free function: `std::ostream& operator<<(std::ostream&, const Person&)` prints `display()`, so `std::cout << person;` works for any patient or doctor.

---

## 4. Patient
`include/Patient.h`, `src/Patient.cpp`. Inherits `Person`.

Created through `Clinic::addPatient`, which assigns the patient number.

| Method | Description |
|---|---|
| `int getId() const` | Patient number |
| `getCondition()` / `setCondition(...)` | Medical condition |
| `getInsurance()` / `setInsurance(...)` | Insurance provider, or empty for none |
| `double getAmountDue() const` | What the patient owes, in dollars |
| `getAge()` / `setAge(int)` | Age |
| `getHeight()` / `setHeight(double)` | Height in inches |
| `getWeight()` / `setWeight(double)` | Weight in pounds |
| `getLastAppointment()` / `setLastAppointment(const Date&)` | Last visit |
| `getNextAppointment()` / `setNextAppointment(const Date&)` | Next visit |
| `Doctor* getDoctor() const` / `setDoctor(Doctor*)` | Assigned doctor, or `nullptr`. To change it, use `Clinic::assignDoctor` so the doctor's list stays in step. |
| `void addCharge(double amount)` | Adds to the amount due. Throws `InvalidInputError` if `amount` is negative. |
| `void makePayment(double amount)` | Subtracts from the amount due. Throws `InvalidInputError` if `amount` is 0 or less, or more than the patient owes. |
| `std::string display() const` | e.g. `#1 Jane Doe \| age 54 \| Hypertension \| insurance: Aetna \| due: $200.00 \| last: 2026-10-02 \| next: 2026-12-01 \| doctor: Lee` |
| `std::string role() const` | `"Patient"` |

---

## 5. Doctor
`include/Doctor.h`, `src/Doctor.cpp`. Inherits `Person`.

Created through `Clinic::addDoctor`.

| Method | Description |
|---|---|
| `const std::string& getLicense() const` | License number (unique) |
| `getSpecialty()` / `setSpecialty(...)` | Specialty |
| `void addProcedure(Procedure)` | Allows this doctor to do a procedure (duplicates are ignored) |
| `void removeProcedure(Procedure)` | Stops this doctor doing a procedure |
| `bool canDo(Procedure) const` | Whether the doctor can do it |
| `const std::vector<Procedure>& getProcedures() const` | All procedures the doctor can do |
| `std::string proceduresText() const` | e.g. `Checkup, X-ray`, or `(none)` |
| `const std::vector<Patient*>& getPatients() const` | Patients assigned to this doctor |
| `void addPatient(Patient*)` / `void removePatient(Patient*)` | Used by `Clinic::assignDoctor`. Use that instead. |
| `std::string listPatients() const` | The doctor's `display()` line followed by one line per patient |
| `std::string display() const` | e.g. `Dr. Lee \| Cardiology \| license GA-20987 \| does: Consultation, X-ray, Surgery \| 1 patient(s)` |
| `std::string role() const` | `"Doctor"` |

---

## 6. Event
`include/Event.h`, `src/Event.cpp`

One appointment. Created through `Clinic::scheduleAppointment`.

| Method | Description |
|---|---|
| `Patient* getPatient() const` | The patient |
| `Doctor* getDoctor() const` | The doctor |
| `const Date& getDate() const` | Date |
| `const Time& getTime() const` | Time |
| `Procedure getProcedure() const` | Procedure |
| `double getCost() const` | Price of the procedure |
| `bool isBefore(const Event& other) const` | Earlier date, or same date and earlier time |
| `std::string toString() const` | e.g. `2026-12-01 09:30 \| Consultation \| Jane Doe with Dr. Lee \| $200.00` |

---

## 7. Procedure
`include/Procedure.h`, `src/Procedure.cpp`

```cpp
enum class Procedure { Checkup, Consultation, BloodTest, XRay, Vaccination, Surgery };
```

| Number | Procedure | `procedureName()` | `procedureCost()` |
|---|---|---|---|
| 0 | `Checkup` | Checkup | $120.00 |
| 1 | `Consultation` | Consultation | $200.00 |
| 2 | `BloodTest` | Blood test | $85.00 |
| 3 | `XRay` | X-ray | $250.00 |
| 4 | `Vaccination` | Vaccination | $60.00 |
| 5 | `Surgery` | Surgery | $1,500.00 |

| Function | Description |
|---|---|
| `std::string procedureName(Procedure)` | Display name (uses a `switch`) |
| `double procedureCost(Procedure)` | Price in dollars (uses a `switch`) |
| `Procedure procedureFromInt(int code)` | Number to procedure, for menus and loading. Throws `InvalidInputError` if `code` is not 0 to 5. |
| `PROCEDURE_COUNT` | Constant: 6 |

---

## 8. Date
`include/Date.h`, `src/Date.cpp`

A struct with public `year`, `month` and `day`. A date with `year == 0` means "not set". Create one with braces: `Date d{2026, 12, 1};`

| Member | Description |
|---|---|
| `bool isSet() const` | `true` unless year is 0 |
| `bool isValid() const` | A real calendar date from 1900 to 2200, including leap years |
| `std::string toString() const` | `YYYY-MM-DD`, or `(none)` if not set |
| `static Date fromString(const std::string&)` | Parses `YYYY-MM-DD`. `""` or `(none)` gives an unset date. Throws `InvalidInputError` otherwise. |
| `static int daysInMonth(int year, int month)` | 28 to 31, with leap years (uses a `switch`) |
| `<`, `==`, `!=` | Compare dates |

---

## 9. Time
`include/ClockTime.h`, `src/ClockTime.cpp`

A struct with public `hour` (0 to 23) and `minute` (0 to 59). Create one with braces: `Time t{9, 30};`

(The file is named `ClockTime.h` rather than `Time.h` because Mac file names ignore case, and `Time.h` would clash with the system's `time.h`.)

| Member | Description |
|---|---|
| `bool isValid() const` | Hour 0 to 23 and minute 0 to 59 |
| `std::string toString() const` | `HH:MM` |
| `static Time fromString(const std::string&)` | Parses `HH:MM` (24-hour). Throws `InvalidInputError` otherwise. |
| `<`, `==`, `!=` | Compare times |

---

## 10. Roster&lt;T, Capacity&gt;
`include/Roster.h` (template, header only)

A fixed-size container backed by a plain C++ array `T items[Capacity]`. `T` must have a default constructor.

| Member | Description |
|---|---|
| `T& add(const T& item)` | Copies `item` into the next slot and returns the stored copy. Throws `RosterFullError` when full. |
| `T& at(std::size_t index)` (and `const` version) | Bounds-checked access. Throws `std::out_of_range`. |
| `T* findIf(Predicate match)` (and `const` version) | First item where `match(item)` is true, or `nullptr` |
| `void clear()` | Empties the roster |
| `std::size_t size() const` | Number of items |
| `static constexpr std::size_t capacity()` | `Capacity` |
| `bool empty() const` / `bool isFull() const` | Size checks |
| `begin()` / `end()` | Allow `for (Patient& p : roster)` |

Items are never moved after they're added, so pointers to them stay valid until `clear()`.

---

## 11. mergeSort
`include/Sort.h` (template, header only)

```cpp
template <typename T, typename Less>
void mergeSort(std::vector<T>& items, Less less);
```

Sorts `items` using `less(a, b)` to decide order. It's a recursive merge sort: it splits the range in half, sorts each half by calling itself, then merges the two halves. Equal items keep their original order (it's stable). Takes O(n log n) time.

```cpp
mergeSort(patients, [](const Patient* a, const Patient* b) { return a->getName() < b->getName(); });
```

---

## 12. Exceptions
`include/Exceptions.h`

```
std::runtime_error
  └── ClinicError              base for everything this program throws
        ├── RosterFullError    office or calendar is at capacity
        ├── ScheduleFullError  doctor already booked at that time, or full day
        ├── InvalidInputError  bad data (empty name, bad date, unknown procedure...)
        └── FileError          save file missing, unwritable or damaged
```

The GUI can catch them all at once:

```cpp
try {
    clinic.scheduleAppointment(patient, doctor, date, time, procedure);
} catch (const ClinicError& e) {
    showMessageBox(e.what());   // e.g. "Dr. Smith doesn't do Surgery (does: Checkup, Blood test)"
}
```

`Roster::at` also throws the standard `std::out_of_range`.

---

## 13. Input helpers
`include/InputUtils.h`, `src/InputUtils.cpp`

Used by the console menu. Each one prints `prompt`, reads a value, and keeps asking (a `do/while` loop) until the input is valid. The streams are parameters so the tests can feed in fake input. Each throws `InvalidInputError` if the input ends.

| Function | Returns |
|---|---|
| `int readInt(in, out, prompt, min, max)` | A whole number from `min` to `max` |
| `double readDouble(in, out, prompt, min, max)` | A number from `min` to `max` |
| `std::string readLine(in, out, prompt, allowEmpty)` | A line of text, non-empty unless `allowEmpty` |
| `Date readDate(in, out, prompt)` | A valid `YYYY-MM-DD` date |
| `Time readTime(in, out, prompt)` | A valid `HH:MM` time |

---

## 14. Save file format

Plain text, one record per line, fields separated by `|`. Blank lines are skipped.

**doctors.txt**: `name|address|license|specialty|procedures`
```
Lee|40 Spring St|GA-20987|Cardiology|1,3,5
```

**patients.txt**: `id|name|address|condition|insurance|amountDue|age|height|weight|last|next|doctorLicense`
```
1|Jane Doe|5 Oak Ave|Hypertension|Aetna|200|54|65|160|2026-10-02|2026-12-01|GA-20987
```

**events.txt**: `patientId|doctorLicense|date|time|procedure`
```
1|GA-20987|2026-12-01|09:30|1
```

Procedure numbers are listed in section 7. An unset date is written as `(none)`, and a patient with no doctor has an empty last field.

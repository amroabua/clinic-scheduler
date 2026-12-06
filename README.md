# Clinic Scheduler

C++ class project for Object Oriented Programming: a tool for an office admin to manage patients, doctors and appointments.

## The problem
A small medical office needs one place to keep track of its patients, its doctors and the appointment calendar. The admin needs to add patients, assign them to doctors, book appointments without overbooking a doctor, look people up by name or date, see the month's revenue, and save everything between sessions.

## Classes

| Class | File | What it does |
|---|---|---|
| `Person` | `Person.h/.cpp` | Abstract base class: name and address, plus pure virtual `display()` and `role()`. |
| `Patient` | `Patient.h/.cpp` | Inherits `Person`. Patient number, condition, insurance, amount due, age, height, weight, last/next appointment, assigned doctor. `addCharge()` and `makePayment()` handle the bill. |
| `Doctor` | `Doctor.h/.cpp` | Inherits `Person`. License (unique), specialty, the procedures this doctor can do, list of patients, `listPatients()`. |
| `Event` | `Event.h/.cpp` | One appointment: patient, doctor, date, time and procedure. |
| `Procedure` | `Procedure.h/.cpp` | The procedures the office offers. Names and prices use a `switch`. |
| `Roster<T, Capacity>` | `Roster.h` | Template fixed-size array used for patients (100), doctors (20) and events (500). Throws `RosterFullError` when full. |
| `Clinic` | `Clinic.h/.cpp` | Manager class that owns everything. All GUI buttons call `Clinic` methods. |
| `Date` | `Date.h/.cpp` | Year/month/day with validation (leap years) and `YYYY-MM-DD` parsing. |
| `Time` | `ClockTime.h/.cpp` | Hour and minute (24-hour) with `HH:MM` parsing. |
| `mergeSort` | `Sort.h` | Recursive merge sort used for sorting patients by name and events by date. |
| Exceptions | `Exceptions.h` | `ClinicError` and its subclasses `RosterFullError`, `ScheduleFullError`, `InvalidInputError`, `FileError`. |
| Input helpers | `InputUtils.h/.cpp` | `readInt`, `readDouble`, `readLine`, `readDate`, `readTime`: keep asking until the input is valid. |

## Where each course topic is used

| Topic | Where |
|---|---|
| Data types | primitives (`int`, `double`, `bool`, `char`), literals, composite types (`std::string`, the `Date` and `Time` structs, the `Procedure` enum, vectors) |
| Decisions | `if` throughout; `switch` (below) |
| Loops | `for` throughout; `while` in `mergeSort` and file loading; `do/while` (below) |
| Functions | free functions such as `procedureCost`, `mergeSort` and the input helpers, plus every class method |
| Classes and objects | every class above |
| Inheritance | `Patient` and `Doctor` inherit from `Person` |
| Polymorphism | virtual `display()`/`role()`; `Clinic::directory()` and `operator<<` call them through `Person*` |
| Templates | `Roster<T, Capacity>`, `mergeSort<T, Less>` |
| Arrays | `Roster` stores items in a plain C++ array |
| Exceptions | `Exceptions.h`; thrown by `Clinic`, `Roster`, `Patient`, `Date::fromString`, `Time::fromString`, `procedureFromInt` |
| Recursion | `mergeSort` in `Sort.h`; monthly revenue (`revenueFrom` in `Clinic.cpp`) |
| `switch` | `procedureName`, `procedureCost` in `Procedure.cpp`; `Date::daysInMonth`; the menu in `main.cpp` |
| `do/while` | input helpers in `InputUtils.cpp`; the main menu loop |
| File operations | `Clinic::save` / `Clinic::load` |
| User interface | console menu in `main.cpp` now; GUI to follow |

## Using the Clinic class (for the GUI)

```cpp
Clinic clinic;
Doctor& lee = clinic.addDoctor("Lee", "40 Spring St", "GA-20987", "Cardiology",
                               {Procedure::Consultation, Procedure::XRay});
Patient& jane = clinic.addPatient("Jane Doe", "5 Oak Ave", "Hypertension", "Aetna", 54, 65, 160);
clinic.assignDoctor(jane, lee);
clinic.scheduleAppointment(jane, lee, {2026, 12, 1}, {9, 30}, Procedure::Consultation);
jane.getAmountDue();   // 200.00, added automatically when booked
jane.makePayment(50);

for (Patient* p : clinic.listPatients()) printArea << p->display();   // "List Patients"
for (Event* e : clinic.listCalendar())   printArea << e->toString();  // "List Calendar"
clinic.searchByName("jan");               // "Search by Name"
clinic.searchByDate({2026, 12, 1});       // "Search by Date"
clinic.monthlyRevenue(2026, 12);
clinic.save("data");  clinic.load("data");
```

Wrap calls in `try { ... } catch (const ClinicError& e) { showMessage(e.what()); }`. Every error message is written to be shown to the user.

Pointers returned by `Clinic` stay valid until `load()` or `clear()` is called.

## Save files
`save(folder)` writes three text files, one record per line, fields separated by `|`:

- `doctors.txt`: `name|address|license|specialty|procedureNumbers` (e.g. `0,2,4`)
- `patients.txt`: `id|name|address|condition|insurance|amountDue|age|height|weight|last|next|doctorLicense`
- `events.txt`: `patientId|doctorLicense|date|time|procedureNumber`

Procedure numbers: 0 Checkup ($120), 1 Consultation ($200), 2 Blood test ($85), 3 X-ray ($250), 4 Vaccination ($60), 5 Surgery ($1500).

## Rules the program enforces
- Up to 100 patients, 20 doctors and 500 appointments.
- A doctor can have at most 8 appointments per day, and only one at any given time.
- A doctor can only be booked for procedures on their list.
- Booking an appointment adds its price to the patient's amount due. A payment can't be more than the patient owes.
- Doctor licenses must be unique.
- Age 0 to 130, height 0 to 120 inches, weight 0 to 1500 pounds.
- Text fields can't contain `|` or line breaks.

## Build and run
```
cmake -S . -B build
cmake --build build
./build/clinic          # console app
./build/clinic_tests    # unit tests
```

## Tests and coverage
`tests/test_main.cpp` has 35 tests (356 checks) and needs no outside library. To measure coverage (needs `gcovr`, `pip install gcovr`):
```
cmake -S . -B build -DCLINIC_COVERAGE=ON
cmake --build build
./build/clinic_tests
gcovr -r . --filter src/ --filter include/ --exclude src/main.cpp build
```
Current line coverage of the classes: **97%**. See [`docs/TEST_REPORT.md`](docs/TEST_REPORT.md) for the full report. (`main.cpp` is excluded because it's only the console front end.)

## Documentation
- [`docs/API.md`](docs/API.md): every class and public method, with parameters, return values and exceptions
- [`docs/TEST_REPORT.md`](docs/TEST_REPORT.md): what each test checks, the results, and code coverage

## Git workflow
1. `git clone <repo url>` (first time only)
2. `git pull` before you start working
3. Make your changes
4. `git add .`
5. `git commit -m "what you changed"`
6. `git push`

Tip: work on different files at the same time to avoid merge conflicts. GitHub Desktop is an easy alternative to the command line.

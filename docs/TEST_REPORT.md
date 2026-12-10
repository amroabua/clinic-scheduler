# Clinic Scheduler: Test Report

## Summary

| | |
|---|---|
| Test cases | **36** |
| Individual checks | **362** |
| Passed | **36 of 36** (0 failures) |
| Line coverage of the classes | **97%** (758 of 781 lines) |
| Compiler warnings (`-Wall -Wextra`) | **0** |
| Compilers tested | g++ 13.3 (Linux), Apple clang (macOS) |

## How to run the tests

From the project folder:
```
g++ -std=c++17 -Iinclude src/*.cpp tests/test_main.cpp -o clinic_tests
./clinic_tests
```

The test program prints `PASS` or `FAIL` for each test case, with the number of checks it made, and then a summary line. It exits with code 0 if everything passed and 1 if anything failed. A failed check prints the test name, the line number and the condition that failed.

## How the tests are written

The tests are in `tests/test_main.cpp` and need no outside library. A few small macros do the work:

- `TEST(name)` registers a test case.
- `CHECK(condition)` records one check and reports it if it is false.
- `CHECK_THROWS(ExceptionType, expression)` checks that the expression throws that exception type.

Each test builds its own objects, so the tests don't depend on each other or on the order they run in. Tests that use files create a fresh temporary folder and delete it when they finish.

The tests cover three kinds of cases for every class:
1. **Normal use:** the expected results for valid input.
2. **Edge cases:** empty lists, leap years, full rosters, appointments on the same day at different times.
3. **Errors:** every exception the code can throw is triggered at least once, and the tests check that a failed operation leaves the data unchanged (no charge for a refused booking, no half-loaded files).

## Test results

Output of `./clinic_tests`:

```
PASS  date_basics (9 checks)
PASS  date_validation (11 checks)
PASS  date_from_string (7 checks)
PASS  patient_fields (19 checks)
PASS  doctor_patients (9 checks)
PASS  polymorphism_through_base_class (4 checks)
PASS  procedures_switch (22 checks)
PASS  event_text (13 checks)
PASS  time_basics (16 checks)
PASS  patient_billing (13 checks)
PASS  doctor_procedures (7 checks)
PASS  clinic_booking_rules (12 checks)
PASS  roster_add_and_full (7 checks)
PASS  roster_access_and_find (11 checks)
PASS  merge_sort (7 checks)
PASS  clinic_add_validation (18 checks)
PASS  clinic_capacity_limits (4 checks)
PASS  clinic_assign_doctor (6 checks)
PASS  clinic_schedule (8 checks)
PASS  clinic_schedule_full_day (3 checks)
PASS  clinic_lists_and_searches (16 checks)
PASS  clinic_list_doctors (5 checks)
PASS  clinic_find (6 checks)
PASS  clinic_directory_polymorphism (5 checks)
PASS  clinic_monthly_revenue (4 checks)
PASS  clinic_save_and_load (21 checks)
PASS  clinic_save_errors (2 checks)
PASS  clinic_load_errors (76 checks)
PASS  clinic_load_too_many_events (1 checks)
PASS  clinic_save_to_current_folder_name (1 checks)
PASS  clinic_clear (4 checks)
PASS  input_read_int (3 checks)
PASS  input_read_double (3 checks)
PASS  input_read_line (4 checks)
PASS  input_read_date (3 checks)
PASS  input_read_time (2 checks)
36 tests, 362 checks, 0 failure(s)
```

## What each test checks

### Date and Time

| Test | Checks | What it verifies |
|---|---|---|
| `date_basics` | 9 | Unset dates print `(none)`; dates print as `YYYY-MM-DD` with leading zeros; `<`, `==` and `!=` compare correctly. |
| `date_validation` | 11 | Days in each month, including leap-year rules (2024 and 2000 are leap years, 1900 and 2026 are not); invalid months, days and years are rejected. |
| `date_from_string` | 7 | Parsing valid dates, empty text and `(none)`; wrong separators, words, impossible dates (Feb 30) and extra text all throw `InvalidInputError`. |
| `time_basics` | 16 | `HH:MM` formatting and parsing; hour and minute limits (24:00, 9:60, negatives); ordering; bad formats like `9am` and `09:30 pm` throw `InvalidInputError`. |

### Person, Patient and Doctor

| Test | Checks | What it verifies |
|---|---|---|
| `patient_fields` | 19 | Every getter and setter, including the inherited name and address; `display()` with no doctor. |
| `patient_billing` | 13 | Charges add up; partial and full payments; amount shown with two decimals; negative charges, zero or negative payments, and paying more than owed all throw `InvalidInputError`; insurance shown, or `(none)` if empty. |
| `doctor_patients` | 9 | Adding a patient twice keeps one copy; removing works; `listPatients()` shows patients or "No patients assigned"; specialty setter. |
| `doctor_procedures` | 7 | Duplicate procedures are ignored; `canDo()`; adding and removing procedures; `proceduresText()` and `(none)`. |
| `polymorphism_through_base_class` | 4 | Calling `role()` and `display()` through `Person*` runs the Patient or Doctor version; `operator<<` uses `display()`. |

### Procedures and Events

| Test | Checks | What it verifies |
|---|---|---|
| `procedures_switch` | 22 | Every case of the `switch` statements: all six names and prices; number-to-procedure conversion; out-of-range numbers throw; values outside the enum reach the default branch. |
| `event_text` | 13 | Getters; price; `toString()` output; `isBefore()` compares the date first and then the time; an empty event prints placeholders instead of crashing. |

### Templates and recursion

| Test | Checks | What it verifies |
|---|---|---|
| `roster_add_and_full` | 7 | Adding up to capacity; the next add throws `RosterFullError`, which can also be caught as `ClinicError`. |
| `roster_access_and_find` | 11 | Bounds-checked `at()` (both versions) throws `std::out_of_range`; `findIf()` found and not found (both versions); range-based `for`; `clear()`. |
| `merge_sort` | 7 | Empty list; ascending and descending order with duplicates; stability (equal items keep their order). |

### Clinic: adding, booking and searching

| Test | Checks | What it verifies |
|---|---|---|
| `clinic_add_validation` | 18 | Patient numbers start at 1; each invalid doctor or patient field throws `InvalidInputError` (empty name, duplicate license, out-of-range age, height or weight, `\|` or line breaks in text); failed adds don't change the count. |
| `clinic_capacity_limits` | 4 | The 21st doctor, 101st patient and 501st appointment each throw `RosterFullError`. |
| `clinic_assign_doctor` | 6 | Assigning a doctor; moving a patient to another doctor removes them from the first doctor's list. |
| `clinic_schedule` | 8 | Booking sets the next appointment and assigns the doctor; an earlier booking replaces the next appointment and a later one doesn't; invalid or unset dates throw. |
| `clinic_booking_rules` | 12 | Booking adds the price to the amount due; a doctor can't be booked for a procedure they don't do; no double-booking at the same date and time; a different time or doctor is fine; invalid times throw; failed bookings don't charge; the calendar sorts by date and then time; insurance text is validated. |
| `clinic_schedule_full_day` | 3 | The 9th appointment for one doctor on one day throws `ScheduleFullError`; another doctor or day still works. |
| `clinic_lists_and_searches` | 16 | Patients listed A to Z ignoring case; partial name search in any case; calendar order; search by date; one patient's appointments. |
| `clinic_list_doctors` | 5 | Doctors are listed A to Z ignoring case; an empty clinic gives an empty list. |
| `clinic_find` | 6 | Finding patients by number and doctors by license or name (any case); `nullptr` when not found. |
| `clinic_directory_polymorphism` | 5 | `allPeople()` returns patients and doctors as `Person*`; `directory()` uses each one's own `display()`. |
| `clinic_monthly_revenue` | 4 | The recursive revenue total counts only the requested month and year; an empty month gives $0. |
| `clinic_clear` | 4 | `clear()` empties everything and restarts patient numbers. |

### Clinic: files

| Test | Checks | What it verifies |
|---|---|---|
| `clinic_save_and_load` | 21 | Everything survives a save and load: names, addresses, insurance, amount due after a payment, dates, doctor assignments, doctors' procedure lists, appointment times and revenue. Old data is replaced. New patients continue numbering after the loaded ones. |
| `clinic_save_errors` | 2 | Saving to, or loading from, a folder that doesn't exist throws `FileError`. |
| `clinic_load_errors` | 76 | 24 damaged-file cases, one per kind of problem (wrong field count, bad numbers, bad dates and times, unknown doctor, patient or procedure, duplicate patient numbers, negative amount due, missing files). Each must throw `FileError`. A damaged file leaves the clinic empty rather than half-loaded, and a missing file leaves the existing data untouched. Also checks that a good file with blank lines loads, and that loading doesn't charge appointments a second time. |
| `clinic_load_too_many_events` | 1 | A file with more than 500 appointments throws `FileError`. |
| `clinic_save_to_current_folder_name` | 1 | An empty folder name saves to and loads from the current folder. |

### Input helpers (do/while loops)

| Test | Checks | What it verifies |
|---|---|---|
| `input_read_int` | 3 | Text and out-of-range numbers are rejected with a message until a valid number is typed; running out of input throws. |
| `input_read_double` | 3 | Same, for decimal numbers. |
| `input_read_line` | 4 | Empty input is refused when a value is required and accepted when optional; running out of input throws. |
| `input_read_date` | 3 | Invalid and blank dates are refused with a message until a valid date is typed. |
| `input_read_time` | 2 | Invalid times are refused with a message until a valid time is typed. |

## Code coverage

Measured with gcov and gcovr 8.9 on g++ 13.3:

```
File                                         Lines     Exec  Cover   Missing
------------------------------------------------------------------------------
include/Clinic.h                                 4        4   100%
include/ClockTime.h                              2        2   100%
include/Date.h                                   2        2   100%
include/Doctor.h                                 7        7   100%
include/Event.h                                  7        7   100%
include/Exceptions.h                             5        5   100%
include/Patient.h                               20       20   100%
include/Person.h                                 6        6   100%
include/Roster.h                               102       96    94%   22,22,22,22,42,48
include/Sort.h                                 112      101    90%   18-20,23-26,26,28-30
src/Clinic.cpp                                 290      284    97%   155,164,171,187,195,202
src/ClockTime.cpp                               20       20   100%
src/Date.cpp                                    35       35   100%
src/Doctor.cpp                                  42       42   100%
src/Event.cpp                                   13       13   100%
src/InputUtils.cpp                              58       58   100%
src/Patient.cpp                                 30       30   100%
src/Person.cpp                                   4        4   100%
src/Procedure.cpp                               22       22   100%
------------------------------------------------------------------------------
TOTAL                                          781      758    97%
------------------------------------------------------------------------------
```

Sixteen of the nineteen files have 100% coverage.

### About the lines not covered

- **`Roster.h` and `Sort.h`:** these are templates. gcov counts each version the compiler makes (one for `Patient`, one for `Doctor`, one for `Event`, and so on) separately. Every line is run by at least one version, but some versions never need every line. For example, `Clinic` checks `isFull()` before it calls `Roster<Patient>::add()`, so that version's "roster full" line can't run. The `Roster<int>` version in the tests does run it.
- **`Clinic.cpp` lines 155, 164, 171, 187, 195 and 202:** these are closing braces `}`. g++ adds hidden cleanup code there for exceptions, and gcov reports it as a line.

### What is excluded

`app/main.cpp` and `gui/UtilityWindow.cpp` are not part of the coverage figure. They are only the console menu and the window: they read input and call the `Clinic` methods tested above. The input checking they rely on is in `InputUtils.cpp`, which is fully tested. Both were tested by hand.

### Reproducing the coverage numbers

Needs gcovr (`pip install gcovr`). On Linux with g++:
```
g++ -std=c++17 --coverage -Iinclude src/*.cpp tests/test_main.cpp -o clinic_tests
./clinic_tests
gcovr -r . --filter src/ --filter include/
```

For a web page version, add `--html-details coverage.html` to the last command. On a Mac, add `--gcov-executable "xcrun llvm-cov gcov"` to the gcovr command.

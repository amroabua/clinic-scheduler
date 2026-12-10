# Clinic Scheduler

A C++ program for a small medical office. The office admin uses it to keep track of patients, doctors and appointments, to bill patients, and to see the month's revenue.

Object Oriented Programming final project.

## How to run it

You only need a C++ compiler that supports C++17 (g++ or clang). Nothing else needs to be installed.

From the project folder:

**Run the program**
```
g++ -std=c++17 -Iinclude src/*.cpp app/main.cpp -o clinic
./clinic
```

**Run the tests**
```
g++ -std=c++17 -Iinclude src/*.cpp tests/test_main.cpp -o clinic_tests
./clinic_tests
```

The program starts with two sample doctors and two sample patients, so every menu option has something to show. Every step lists the choices on screen, and you pick by number. The tests print `PASS` for each of the 36 tests, then `36 tests, 362 checks, 0 failure(s)`.

**Run the GUI version** (needs wxWidgets 3.2: `brew install wxwidgets` on macOS, `sudo apt install libwxgtk3.2-dev` on Ubuntu)
```
g++ -std=c++17 -Iinclude $(wx-config --cxxflags) gui/UtilityWindow.cpp src/*.cpp $(wx-config --libs) -o clinic_gui
./clinic_gui
```
The window has a button for each task. Prompts appear in the Output area: type your answer in the Input box and press Enter.

On Windows, use the same commands in a terminal with g++ installed (for example MinGW), and run `clinic.exe`. In Visual Studio, add every file in `src` plus `app/main.cpp` to an empty C++ project, add the `include` folder to the include directories, and set the language standard to C++17.

## The problem

A small medical office needs one place to manage its patients, its doctors and its appointment calendar. The admin has to:

- add patients and doctors, and assign each patient a doctor
- book appointments without double-booking a doctor or overloading their day
- book each doctor only for the procedures they actually do
- charge patients for their appointments and record payments
- look people up by name and appointments by date
- see the office's revenue for a month
- save everything and load it again next time

The office has a fixed capacity: up to 100 patients, 20 doctors and 500 appointments.

## How it's built

| Class | What it does |
|---|---|
| `Person` | Base class with a name and address. Patient and Doctor inherit from it. |
| `Patient` | Patient number, condition, insurance, amount due, age, height, weight, appointments and assigned doctor |
| `Doctor` | License, specialty, the procedures they can do, and their patients |
| `Event` | One appointment: patient, doctor, date, time and procedure |
| `Procedure` | The six procedures the office offers, with their prices |
| `Clinic` | Holds everything and does all the work: booking, searching, sorting, revenue, saving and loading |
| `Roster<T, Capacity>` | Template fixed-size array that holds the patients, doctors and appointments |
| `Date`, `Time` | Appointment date and time |

Full details of every class and method are in [`docs/API.md`](docs/API.md).

## Course topics used

| Topic | Where |
|---|---|
| Data types | `int`, `double`, `bool`, `char`, literals, `std::string`, the `Date` and `Time` structs, the `Procedure` enum, vectors |
| Decisions | `if` throughout; `switch` for procedure names and prices, days in a month, and the menu |
| Loops | `for` throughout; `while` in the merge sort and file loading; `do/while` for input checking and the menu |
| Arrays | `Roster` stores everything in a fixed-size C++ array |
| Functions | `procedureCost`, `mergeSort`, the input helpers, and every class method |
| Classes | every class in the table above |
| Inheritance | `Patient` and `Doctor` inherit from `Person` |
| Polymorphism | virtual `display()` and `role()`, called through `Person*` in `Clinic::directory()` |
| Templates | `Roster<T, Capacity>` and `mergeSort` |
| Recursion | the merge sort (`Sort.h`) and the monthly revenue total (`Clinic.cpp`) |
| Exceptions | `ClinicError` and its subclasses for full schedules, bad input and file problems |
| File operations | `Clinic::save` and `Clinic::load` |
| User interface | console menu in `app/main.cpp`; wxWidgets window in `gui/UtilityWindow.cpp` |

## Rules the program enforces

- A doctor can't have two appointments at the same time, or more than 8 in one day.
- A doctor can only be booked for procedures on their list.
- Booking an appointment adds its price to the patient's bill. A payment can't be more than the patient owes.
- Doctor license numbers must be unique.
- Ages, heights, weights, dates and times are checked when they're entered.

## Testing

36 tests with 362 checks, all passing, cover 97% of the code. See [`docs/TEST_REPORT.md`](docs/TEST_REPORT.md) for what each test checks and the full coverage report.

## Project layout

```
include/   header files (.h) for every class
src/       class code (.cpp)
app/       main.cpp: the console menu
gui/       UtilityWindow.cpp: the wxWidgets window
tests/     test_main.cpp: the unit tests
docs/      API reference, test report and the system documentation PDF
```

`CMakeLists.txt` is included for anyone who prefers CMake or an IDE that uses it (such as CLion). It builds the console program and the tests, and the GUI too when wxWidgets is installed. It isn't needed to build or run the program.

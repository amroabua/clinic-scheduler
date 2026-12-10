/*
Title: Clinic Management Tool.
Written By: Amro Abuazizah and Paul Brancato
Written on: Dec. 12, 2026
Purpose: Generates a window that allows medical clinic staff to manage patients, doctors, and appointments.
*/

#include <wx/wx.h>
#include <wx/stream.h>
#include <wx/evtloop.h>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <streambuf>
#include <string>
#include <vector>
#include "Clinic.h"
#include "InputUtils.h"

Clinic clinic;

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

/*
makeDateTime Function
Summary: Generates a date and time strings used to assist in managing schedules.
Input Parameters: none.
Pre-Condition: none.
Post-Condition: returns a string with the date and time formatted as YYYY-MM-DD HH:MM:SS.
*/
std::string makeDateTime()
{
    std::time_t now = std::time(nullptr);
    std::tm* dateTime = std::localtime(&now);

    std::ostringstream timeStream;
    timeStream << std::put_time(dateTime, "%Y-%m-%d %H:%M:%S");
    return timeStream.str();
}

/*
WxTextCtrlCinBuf Class
Summary: allows the redirect of std::cin to the application window.
Input Parameters: a pointer to the input field object.
Pre-Condition: None.
Post-Condition: overhead for redirecting std::cin established and ready to use.
*/
class WxTextCtrlCinBuf : public std::streambuf
{
    public:
        explicit WxTextCtrlCinBuf(wxTextCtrl* ctrl) : inputCtrl(ctrl) {}

        // Called when the user presses Enter in the input text field
        void pressEnter()
        {
            if (activeLoop != nullptr && activeLoop->IsRunning()) {
                activeLoop->Exit();
            }
        }

        // Called when the window is closing to unblock any waiting std::cin call
        void stopProcess()
        {
            isClosing = true;
            if (activeLoop != nullptr && activeLoop->IsRunning()) {
                activeLoop->Exit();
            }
        }

    protected:
        int_type underflow() override
        {
            if (gptr() < egptr())
            {
                return traits_type::to_int_type(*gptr());
            }

            if (isClosing || inputCtrl == nullptr)
            {
                return traits_type::eof();
            }

            // If the input box is empty, wait for the user to type and press Enter
            if (inputCtrl->GetValue().empty())
            {
                inputCtrl->SetFocus();
                wxEventLoop loop;
                activeLoop = &loop;
                loop.Run();
                activeLoop = nullptr;

                if (isClosing)
                {
                    return traits_type::eof();
                }
            }

            // Read text from the input box and append '\n' like a standard console
            buffer = inputCtrl->GetValue().ToStdString() + "\n";
            inputCtrl->Clear();

            setg(buffer.data(), buffer.data(), buffer.data() + buffer.size());
            return traits_type::to_int_type(*gptr());
        }

    private:
        wxTextCtrl* inputCtrl = nullptr;
        wxEventLoop* activeLoop = nullptr;
        std::string buffer;
        bool isClosing = false;
};

/*
appWindow Class
Summary: creates a window as a child of the imported wxFrame Class.
Input Parameters: a constant string that will become the Title displayed on the window.
Pre-Condition: None.
Post-Condition: a wxFrame window displayed on the computer screen.
*/
class appWindow : public wxFrame
{
    public:
        explicit appWindow(const std::string& title) : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(900, 600))
        {

            // Create a main panel to hold all controls cleanly
            wxPanel* panel = new wxPanel(this, wxID_ANY);

            // Main horizontal layout: Left half (buttons) | Right half (text fields)
            wxBoxSizer* mainField = new wxBoxSizer(wxHORIZONTAL);
            wxBoxSizer* buttonField = new wxBoxSizer(wxVERTICAL);
            wxBoxSizer* textField = new wxBoxSizer(wxVERTICAL);

            wxButton* listPatientsButton = new wxButton(panel, wxID_ANY, "List Patients");
            wxButton* listDoctorsButton = new wxButton(panel, wxID_ANY, "List Doctors");
            wxButton* listApptsButton = new wxButton(panel, wxID_ANY, "Appointment Calendar");
            wxButton* findPatientButton = new wxButton(panel, wxID_ANY, "Find Patient by Name");
            wxButton* ApptsOnDateButton = new wxButton(panel, wxID_ANY, "Appointments on a Date");
            wxButton* loadPatientButton = new wxButton(panel, wxID_ANY, "Add a new Patient");
            wxButton* createApptButton = new wxButton(panel, wxID_ANY, "Book an Appointment");
            wxButton* recordPaymentButton = new wxButton(panel, wxID_ANY, "Record a Payment");
            wxButton* monthlyRevenueButton = new wxButton(panel, wxID_ANY, "Monthly Revenue");
            wxButton* everyoneButton = new wxButton(panel, wxID_ANY, "Everyone (Directory)");
            wxButton* saveFileButton = new wxButton(panel, wxID_ANY, "Save to files");
            wxButton* loadFileButton = new wxButton(panel, wxID_ANY, "Load from Files");
            buttonField->Add(listPatientsButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(listDoctorsButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(listApptsButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(findPatientButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(ApptsOnDateButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(loadPatientButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(createApptButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(recordPaymentButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(monthlyRevenueButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(everyoneButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(saveFileButton, 0, wxEXPAND | wxALL, 8);
            buttonField->Add(loadFileButton, 0, wxEXPAND | wxALL, 8);

            wxStaticText* inputLabel = new wxStaticText(panel, wxID_ANY, "Input:");
            inputField = new wxTextCtrl(panel, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
            wxStaticText* outputLabel = new wxStaticText(panel, wxID_ANY, "Output:");
            outputField = new wxTextCtrl(panel, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);

            coutRedirect = new wxStreamToTextRedirector(outputField);
            cinBuf = new WxTextCtrlCinBuf(inputField);
            originalCinBuf = std::cin.rdbuf(cinBuf);

            textField->Add(inputLabel, 0, wxLEFT | wxTOP, 8);
            textField->Add(inputField, 0, wxEXPAND | wxALL, 8);
            textField->Add(outputLabel, 0, wxLEFT | wxTOP, 8);
            textField->Add(outputField, 1, wxEXPAND | wxALL, 8);

            mainField->Add(buttonField, 1, wxEXPAND | wxALL, 10);
            mainField->Add(textField, 1, wxEXPAND | wxALL, 10);
            panel->SetSizer(mainField);

            listPatientsButton->Bind(wxEVT_BUTTON, &appWindow::appListPatients, this);
            listDoctorsButton->Bind(wxEVT_BUTTON, &appWindow::appListDoctors, this);
            listApptsButton->Bind(wxEVT_BUTTON, &appWindow::appListAppointments, this);
            findPatientButton->Bind(wxEVT_BUTTON, &appWindow::appFindPatient, this);
            ApptsOnDateButton->Bind(wxEVT_BUTTON, &appWindow::appsOnDate, this);
            loadPatientButton->Bind(wxEVT_BUTTON, &appWindow::appLoadPatient, this);
            createApptButton->Bind(wxEVT_BUTTON, &appWindow::appCreateAppointment, this);
            recordPaymentButton->Bind(wxEVT_BUTTON, &appWindow::appRecordPayment, this);
            monthlyRevenueButton->Bind(wxEVT_BUTTON, &appWindow::appMonthlyRevenue, this);
            everyoneButton->Bind(wxEVT_BUTTON, &appWindow::appEveryone, this);
            saveFileButton->Bind(wxEVT_BUTTON, &appWindow::appSaveFile, this);
            loadFileButton->Bind(wxEVT_BUTTON, &appWindow::appLoadFile, this);

            inputField->Bind(wxEVT_TEXT_ENTER, &appWindow::OnInputEnter, this);
            Bind(wxEVT_CLOSE_WINDOW, &appWindow::OnClose, this);

            printOutput("Clinic Admin Utility started.");
        }
        ~appWindow() override
        {
            std::cin.rdbuf(originalCinBuf);
            delete cinBuf;
            delete coutRedirect;
        }

    private:
        wxTextCtrl* inputField = nullptr;
        wxTextCtrl* outputField = nullptr;
        wxStreamToTextRedirector* coutRedirect = nullptr;
        WxTextCtrlCinBuf* cinBuf = nullptr;
        std::streambuf* originalCinBuf = nullptr;

        void printOutput(const std::string& message)
        {
            std::cout << "[" + makeDateTime() + "] " + message + "\n";
        }

        //Notify the std::cin buffer when the user presses Enter
        void OnInputEnter(wxCommandEvent&)
        {
            if (cinBuf != nullptr) {
                cinBuf->pressEnter();
            }
        }

        //Unblock any pending std::cin call if the user closes the window
        void OnClose(wxCloseEvent& event)
        {
            if(cinBuf != nullptr)
            {
                cinBuf->stopProcess();
            }
            event.Skip();
        }


        void appListPatients(wxCommandEvent&)
        {
            outputField->Clear();
            printPatients(clinic.listPatients());
        }

        void appListDoctors(wxCommandEvent&)
        {
            outputField->Clear();
            printDoctors(clinic.listDoctors());
        }

        void appListAppointments(wxCommandEvent&)
        {
            outputField->Clear();
            printEvents(clinic.listCalendar());
        }

        void appFindPatient(wxCommandEvent&)
        {
            outputField->Clear();
            std::cout << "Find a patient by name" << "\n";
            printPatients(clinic.searchByName(readLine(std::cin, std::cout, "Type part of the name (e.g. jan): ", true)));
        }

        void appsOnDate(wxCommandEvent&)
        {
            outputField->Clear();
            std::cout << "Appointments on a date" << "\n";
            printEvents(clinic.searchByDate(readDate(std::cin, std::cout, "Date (YYYY-MM-DD, e.g. 2026-12-01): ")));
        }

        void appLoadPatient(wxCommandEvent&)
        {
            outputField->Clear();
            addPatient(clinic);
        }

        void appCreateAppointment(wxCommandEvent&)
        {
            outputField->Clear();
            bookAppointment(clinic);
        }

        void appRecordPayment(wxCommandEvent&)
        {
            outputField->Clear();
            recordPayment(clinic);
        }

        void appMonthlyRevenue(wxCommandEvent&)
        {
            outputField->Clear();
            monthlyRevenue(clinic);
        }

        void appEveryone(wxCommandEvent&)
        {
            outputField->Clear();
            std::cout << "Everyone" << "\n";
            std::cout << clinic.directory();
        }

        void appSaveFile(wxCommandEvent&)
        {
            outputField->Clear();
            clinic.save(SAVE_FOLDER);
            std::cout << "\nSaved to doctors.txt, patients.txt and events.txt.\n";
        }

        void appLoadFile(wxCommandEvent&)
        {
            outputField->Clear();
            clinic.load(SAVE_FOLDER);
            std::cout << "\nLoaded " << clinic.patientCount() << " patients, "
            << clinic.doctorCount() << " doctors and "
            << clinic.eventCount() << " appointments.\n";
        }

        // Helper to read and clear the small input box
        std::string readInput()
        {
            std::string text = inputField->GetValue().ToStdString();
            inputField->Clear();
            return text;
        }
};

/*
officeCalendar Class
Summary: when called by the wxIMPLEMENT_APP(wxApp X) function, initializes the officer calendar application as a child class of the wxApp.
Input Parameters: a constant string that will become the Title displayed on the window.
Pre-Condition: None.
Post-Condition: a wxWidgets window application initialized and displayed on the screen.
*/
class officeCalendar : public wxApp
{
    public:
        bool OnInit() override
        {
            seed(clinic);
            appWindow* frame = new appWindow("Clinic Admin Utility");
            frame->Show(true);
            return true;
        }
};

wxIMPLEMENT_APP(officeCalendar);

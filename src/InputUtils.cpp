#include "InputUtils.h"
#include "Exceptions.h"

#include <limits>

namespace {
void requireInput(std::istream& in) {
    if (in.eof()) throw InvalidInputError("No more input");
}
}  // namespace

int readInt(std::istream& in, std::ostream& out, const std::string& prompt, int min, int max) {
    int value = 0;
    bool ok = false;
    do {
        out << prompt;
        if (in >> value && value >= min && value <= max) {
            ok = true;
        } else {
            requireInput(in);
            out << "Please enter a whole number from " << min << " to " << max << ".\n";
            in.clear();
        }
        in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    } while (!ok);
    return value;
}

double readDouble(std::istream& in, std::ostream& out, const std::string& prompt, double min, double max) {
    double value = 0;
    bool ok = false;
    do {
        out << prompt;
        if (in >> value && value >= min && value <= max) {
            ok = true;
        } else {
            requireInput(in);
            out << "Please enter a number from " << min << " to " << max << ".\n";
            in.clear();
        }
        in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    } while (!ok);
    return value;
}

std::string readLine(std::istream& in, std::ostream& out, const std::string& prompt, bool allowEmpty) {
    std::string line;
    do {
        out << prompt;
        if (!std::getline(in, line)) throw InvalidInputError("No more input");
        if (line.empty() && !allowEmpty) out << "This field can't be empty.\n";
    } while (line.empty() && !allowEmpty);
    return line;
}

Date readDate(std::istream& in, std::ostream& out, const std::string& prompt) {
    Date date;
    bool ok = false;
    do {
        std::string text = readLine(in, out, prompt, false);
        try {
            date = Date::fromString(text);
            ok = date.isSet();
            if (!ok) out << "Please enter a date.\n";
        } catch (const InvalidInputError& e) {
            out << e.what() << '\n';
        }
    } while (!ok);
    return date;
}

Time readTime(std::istream& in, std::ostream& out, const std::string& prompt) {
    Time time;
    bool ok = false;
    do {
        std::string text = readLine(in, out, prompt, false);
        try {
            time = Time::fromString(text);
            ok = true;
        } catch (const InvalidInputError& e) {
            out << e.what() << '\n';
        }
    } while (!ok);
    return time;
}

#include "ClockTime.h"
#include "Exceptions.h"

#include <iomanip>
#include <sstream>
#include <tuple>

std::string Time::toString() const {
    std::ostringstream out;
    out << std::setw(2) << std::setfill('0') << hour << ':'
        << std::setw(2) << std::setfill('0') << minute;
    return out.str();
}

Time Time::fromString(const std::string& text) {
    std::istringstream in(text);
    Time t;
    char colon = 0;
    in >> t.hour >> colon >> t.minute;
    std::string extra;
    if (!in || colon != ':' || (in >> extra) || !t.isValid())
        throw InvalidInputError("Invalid time \"" + text + "\" (use HH:MM, 24-hour)");
    return t;
}

bool Time::operator<(const Time& other) const {
    return std::tie(hour, minute) < std::tie(other.hour, other.minute);
}

bool Time::operator==(const Time& other) const {
    return hour == other.hour && minute == other.minute;
}

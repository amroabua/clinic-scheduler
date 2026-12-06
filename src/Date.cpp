#include "Date.h"
#include "Exceptions.h"

#include <iomanip>
#include <sstream>
#include <tuple>

int Date::daysInMonth(int year, int month) {
    switch (month) {
        case 2: {
            bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
            return leap ? 29 : 28;
        }
        case 4: case 6: case 9: case 11:
            return 30;
        default:
            return 31;
    }
}

bool Date::isValid() const {
    if (year < 1900 || year > 2200) return false;
    if (month < 1 || month > 12) return false;
    return day >= 1 && day <= daysInMonth(year, month);
}

std::string Date::toString() const {
    if (!isSet()) return "(none)";
    std::ostringstream out;
    out << year << '-' << std::setw(2) << std::setfill('0') << month
        << '-' << std::setw(2) << std::setfill('0') << day;
    return out.str();
}

Date Date::fromString(const std::string& text) {
    if (text.empty() || text == "(none)") return Date{};

    std::istringstream in(text);
    Date d;
    char dash1 = 0, dash2 = 0;
    in >> d.year >> dash1 >> d.month >> dash2 >> d.day;
    std::string extra;
    if (!in || dash1 != '-' || dash2 != '-' || (in >> extra) || !d.isValid())
        throw InvalidInputError("Invalid date \"" + text + "\" (use YYYY-MM-DD)");
    return d;
}

bool Date::operator<(const Date& other) const {
    return std::tie(year, month, day) < std::tie(other.year, other.month, other.day);
}

bool Date::operator==(const Date& other) const {
    return year == other.year && month == other.month && day == other.day;
}

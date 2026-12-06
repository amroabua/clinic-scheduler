#ifndef DATE_H
#define DATE_H

#include <string>

// Simple calendar date used for appointments.
// A Date with year 0 means "not set".
struct Date {
    int year = 0;
    int month = 0;
    int day = 0;

    bool isSet() const { return year != 0; }
    bool isValid() const;            // real calendar date (handles leap years)
    std::string toString() const;    // "YYYY-MM-DD", or "(none)" if not set

    // Parses "YYYY-MM-DD" (or "(none)" / "" for an unset date).
    // Throws InvalidInputError if the text is not a valid date.
    static Date fromString(const std::string& text);
    static int daysInMonth(int year, int month);

    bool operator<(const Date& other) const;
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const { return !(*this == other); }
};

#endif

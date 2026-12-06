#ifndef CLOCK_TIME_H
#define CLOCK_TIME_H

#include <string>

// Time of day for an appointment (24-hour clock).
struct Time {
    int hour = 0;
    int minute = 0;

    bool isValid() const { return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59; }
    std::string toString() const;   // "HH:MM"

    // Parses "HH:MM", e.g. "09:30" or "14:00". Throws InvalidInputError.
    static Time fromString(const std::string& text);

    bool operator<(const Time& other) const;
    bool operator==(const Time& other) const;
    bool operator!=(const Time& other) const { return !(*this == other); }
};

#endif

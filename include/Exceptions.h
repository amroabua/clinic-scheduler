#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

// Base class for every error the clinic code throws.
// The GUI can catch ClinicError and show e.what() in a message box.
class ClinicError : public std::runtime_error {
public:
    explicit ClinicError(const std::string& message) : std::runtime_error(message) {}
};

// A Roster (fixed-size array) has no room left.
class RosterFullError : public ClinicError {
public:
    explicit RosterFullError(const std::string& message) : ClinicError(message) {}
};

// A doctor already has the maximum number of appointments on that day.
class ScheduleFullError : public ClinicError {
public:
    explicit ScheduleFullError(const std::string& message) : ClinicError(message) {}
};

// Bad data typed by the user (empty name, negative age, bad date...).
class InvalidInputError : public ClinicError {
public:
    explicit InvalidInputError(const std::string& message) : ClinicError(message) {}
};

// A save file is missing, unreadable or damaged.
class FileError : public ClinicError {
public:
    explicit FileError(const std::string& message) : ClinicError(message) {}
};

#endif

#ifndef INPUT_UTILS_H
#define INPUT_UTILS_H

#include <istream>
#include <ostream>
#include <string>
#include "Date.h"
#include "ClockTime.h"

// Console input helpers. Each keeps asking until the user types something
// valid (course topic: do/while loops). They take the streams as
// parameters so the unit tests can feed them fake input.
// If the input runs out, they throw InvalidInputError.

int readInt(std::istream& in, std::ostream& out, const std::string& prompt, int min, int max);
double readDouble(std::istream& in, std::ostream& out, const std::string& prompt, double min, double max);
std::string readLine(std::istream& in, std::ostream& out, const std::string& prompt, bool allowEmpty);
Date readDate(std::istream& in, std::ostream& out, const std::string& prompt);
Time readTime(std::istream& in, std::ostream& out, const std::string& prompt);

#endif

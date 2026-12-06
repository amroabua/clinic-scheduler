#ifndef ROSTER_H
#define ROSTER_H

#include <cstddef>
#include <stdexcept>
#include <string>
#include "Exceptions.h"

// Fixed-size container used for patients, doctors and events.
// Covers two course topics at once: arrays (the items are stored in a
// plain C++ array) and templates (one class works for any type T).
// The capacity models the office's real limits, e.g. Roster<Patient, 100>.
//
// Items are never moved once added, so pointers to them stay valid
// until clear() is called.
template <typename T, std::size_t Capacity>
class Roster {
public:
    // Copies item into the next free slot. Throws RosterFullError when full.
    T& add(const T& item) {
        if (count >= Capacity)
            throw RosterFullError("Roster is full (capacity " + std::to_string(Capacity) + ")");
        items[count] = item;
        return items[count++];
    }

    // Bounds-checked access. Throws std::out_of_range.
    T& at(std::size_t index) {
        if (index >= count) throw std::out_of_range("Roster index out of range");
        return items[index];
    }
    const T& at(std::size_t index) const {
        if (index >= count) throw std::out_of_range("Roster index out of range");
        return items[index];
    }

    // Returns a pointer to the first item where match(item) is true, or nullptr.
    template <typename Predicate>
    T* findIf(Predicate match) {
        for (std::size_t i = 0; i < count; ++i)
            if (match(items[i])) return &items[i];
        return nullptr;
    }
    template <typename Predicate>
    const T* findIf(Predicate match) const {
        for (std::size_t i = 0; i < count; ++i)
            if (match(items[i])) return &items[i];
        return nullptr;
    }

    void clear() {
        for (std::size_t i = 0; i < count; ++i) items[i] = T();
        count = 0;
    }

    std::size_t size() const { return count; }
    static constexpr std::size_t capacity() { return Capacity; }
    bool empty() const { return count == 0; }
    bool isFull() const { return count == Capacity; }

    // Allow range-based for loops: for (Patient& p : roster)
    T* begin() { return items; }
    T* end() { return items + count; }
    const T* begin() const { return items; }
    const T* end() const { return items + count; }

private:
    T items[Capacity];
    std::size_t count = 0;
};

#endif

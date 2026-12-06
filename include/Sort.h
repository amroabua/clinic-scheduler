#ifndef SORT_H
#define SORT_H

#include <cstddef>
#include <vector>

// Recursive merge sort (course topic: recursion).
// Works on any vector; "less" decides the order, e.g. by name or by date.
// Stable: items that compare equal keep their original order.

namespace detail {

template <typename T, typename Less>
void mergeSortRange(std::vector<T>& items, std::vector<T>& buffer,
                    std::size_t left, std::size_t right, Less less) {
    if (right - left < 2) return;   // base case: 0 or 1 item is already sorted

    std::size_t mid = left + (right - left) / 2;
    mergeSortRange(items, buffer, left, mid, less);    // sort left half
    mergeSortRange(items, buffer, mid, right, less);   // sort right half

    // Merge the two sorted halves.
    std::size_t i = left, j = mid, k = left;
    while (i < mid && j < right) {
        if (less(items[j], items[i])) buffer[k++] = items[j++];
        else buffer[k++] = items[i++];
    }
    while (i < mid) buffer[k++] = items[i++];
    while (j < right) buffer[k++] = items[j++];
    for (std::size_t n = left; n < right; ++n) items[n] = buffer[n];
}

}  // namespace detail

template <typename T, typename Less>
void mergeSort(std::vector<T>& items, Less less) {
    std::vector<T> buffer(items.size());
    detail::mergeSortRange(items, buffer, 0, items.size(), less);
}

#endif

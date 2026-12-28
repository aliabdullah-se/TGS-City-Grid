#pragma once
#include <string>

struct Incident {
    int id = 0;
    int junctionId = 0;
    std::string category;
    int severity = 0;
    int timestamp = 0;
    // REQUEST can move a reported incident into the pending priority queue.
    std::string status = "REPORTED";
};

inline bool higherPriority(const Incident* a, const Incident* b) {
    if (a->severity != b->severity)
        return a->severity > b->severity;

    // For equal severity the smaller timestamp wins. A newer report
    // with a smaller ID still waits behind an older one.
    if (a->timestamp != b->timestamp)
        return a->timestamp < b->timestamp;

    // Stable priority for equal severity and time comes from the smallest incident ID.
    return a->id < b->id;
}

#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <string>
#include "constants.h"
#include "booking.h"     
struct Route {
    int routeId;
    std::string from;          // "Galaxy Central Terminal"
    std::string to;            // destination name
    std::string departureTime; // e.g. "08:00"
    std::string busNumber;     // e.g. "GX-101"
    int seats;                 // 40
    float distance;            // fictional light-years
    float rate;                // credits per light-year (10)
    float fare;                // one-way fare per seat = distance * rate
};

// One registered passenger.
struct Passenger {
    int passengerId;
    std::string name;
    std::string username;
    std::string password;
};
#endif

#ifndef DATA_H
#define DATA_H

#include <string>
#include "constants.h"
#include "structures.h"
#include "booking.h"

// Defined ONCE in data.cpp
extern Route routes[MAX_ROUTES];
extern Passenger passengers[MAX_USERS];
extern int routeCount;
extern int userCount;
bool loadRoutes();     // routes.txt
bool saveRoutes();
bool loadUsers();      // users.txt
bool saveUsers();
bool loadBookings();   // bookings.txt
bool saveBookings();
bool loadSeats();      // seats.txt 
bool saveSeats();
bool loadAllData();    // loads routes, users, bookings, seats (in that order)
bool saveAllData();    // saves all four files
int findRouteIndex(int routeId);   // array index of the route, -1 if not found
int countFreeSeats(int routeId);   // number of 'O' seats on that route, -1 if bad id

#endif

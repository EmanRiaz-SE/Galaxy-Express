#pragma once
#include <string>
#include "constants.h"

struct Booking {
    int ticketNo, passengerId, routeId, numberOfSeats;
    std::string seatLabels[MAX_SEATS_PER_BOOKING];
    float totalFare;
    std::string status;
};

extern char seatMaps[MAX_ROUTES][ROWS][COLS];
extern Booking bookings[INITIAL_BOOKING_CAPACITY];
extern int bookingCount;

bool isSeatFree(int routeId, int row, int col);
void initSeats();
bool validateSelectedSeats(int routeId, const int rows[], const int cols[], int count, bool isWomanOrChild);
int generateTicketNumber();
int reserveSeats(int userId, int routeId, const int rows[], const int cols[], int count, bool isStudent, bool isWomanOrChild);
bool cancelBooking(int ticketNo);
int findBookingIndex(int ticketNo);   // added during integration

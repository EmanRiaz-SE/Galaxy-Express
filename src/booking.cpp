#include "booking.h"
#include "data.h"        
#include "utilities.h"

char seatMaps[MAX_ROUTES][ROWS][COLS];   // [route][row][column]
Booking bookings[INITIAL_BOOKING_CAPACITY];
int bookingCount = 0;

// Returns true if the seat exists and is free
bool isSeatFree(int routeId, int row, int col) {
    if (routeId < 1 || routeId > MAX_ROUTES) return false;
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return false;
    return seatMaps[routeId - 1][row][col] == 'O';
}

// Makes every seat free
void initSeats() {
    for (int r = 0; r < MAX_ROUTES; r++)
        for (int i = 0; i < ROWS; i++)
            for (int j = 0; j < COLS; j++)
                seatMaps[r][i][j] = 'O';
}

// Checks seat count, free seats, rows 1-2 rule and repeats
bool validateSelectedSeats(int routeId, const int rows[], const int cols[], int count,
    bool isWomanOrChild) {
    if (count < 1 || count > MAX_SEATS_PER_BOOKING) return false;
    for (int i = 0; i < count; i++) {
        if (!isSeatFree(routeId, rows[i], cols[i])) return false;
        if (rows[i] < 2 && !isWomanOrChild) return false;
        for (int j = 0; j < i; j++)
            if (rows[i] == rows[j] && cols[i] == cols[j]) return false;
    }
    return true;
}

// Gives the next ticket number
int generateTicketNumber() {
    return 1001 + bookingCount;
}

// Books the seats. Returns ticket number, or -1 if it fails
int reserveSeats(int userId, int routeId, const int rows[], const int cols[], int count,
    bool isStudent, bool isWomanOrChild) {
    if (bookingCount >= INITIAL_BOOKING_CAPACITY ||
        !validateSelectedSeats(routeId, rows, cols, count, isWomanOrChild))
        return -1;
    int routeIndex = findRouteIndex(routeId);          // from data.h
    if (routeIndex == -1) return -1;
    float fare = calculateFare(routes[routeIndex].fare, count, isStudent);
    if (fare < 0) return -1;

    Booking& b = bookings[bookingCount];
    b.ticketNo = generateTicketNumber();
    b.passengerId = userId;
    b.routeId = routeId;
    b.numberOfSeats = count;
    for (int i = 0; i < count; i++) {
        seatMaps[routeId - 1][rows[i]][cols[i]] = 'X';
        b.seatLabels[i] = std::to_string(rows[i] + 1) + char('A' + cols[i]);
    }
    b.totalFare = fare;
    b.status = "Active";
    bookingCount++;
    return b.ticketNo;
}

// finds a booking by ticket number.
int findBookingIndex(int ticketNo) {
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].ticketNo == ticketNo) return i;
    }
    return -1;
}

// Cancels an active booking and frees its seats
bool cancelBooking(int ticketNo) {
    for (int i = 0; i < bookingCount; i++) {
        Booking& b = bookings[i];
        if (b.ticketNo == ticketNo && b.status == "Active") {
            for (int s = 0; s < b.numberOfSeats; s++) {
                int row = std::stoi(b.seatLabels[s]) - 1;
                int col = b.seatLabels[s].back() - 'A';
                seatMaps[b.routeId - 1][row][col] = 'O';
            }
            b.status = "Cancelled";
            return true;
        }
    }
    return false;
}
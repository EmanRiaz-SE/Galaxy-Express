#include "data.h"
#include "utilities.h"   //countFreeSeats(seatMap)
#include <fstream>
#include <sstream>

using namespace std;

Route routes[MAX_ROUTES];
Passenger passengers[MAX_USERS];
int routeCount = 0;
int userCount = 0;

// Purpose: remove a hidden '\r' at the end of a line (files made on Windows).
void removeCR(string& line) {
    if (!line.empty() && line[line.size() - 1] == '\r')
        line.erase(line.size() - 1);
}

// Purpose: split one line at commas into parts[].
int splitLine(const string& line, string parts[], int maxParts) {
    stringstream ss(line);
    string piece;
    int count = 0;
    while (count < maxParts && getline(ss, piece, ',')) {
        parts[count] = piece;
        count++;
    }
    return count;
}

// Purpose: check that text is a whole number (digits only, not empty).
bool isWholeNumber(const string& text) {
    if (text.empty()) return false;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') return false;
    }
    return true;
}

// Purpose: check that text is a decimal number like 38.4 (digits, at most one '.').
bool isDecimalNumber(const string& text) {
    if (text.empty()) return false;
    int dots = 0;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '.') dots++;
        else if (text[i] < '0' || text[i] > '9') return false;
    }
    return dots <= 1 && text != ".";
}
// File line: routeId,from,to,departureTime,busNumber,seats,distance,rate
bool loadRoutes() {
    routeCount = 0;
    ifstream file("data/routes.txt");
    if (!file.is_open()) return false;

    string line, p[8];
    while (routeCount < MAX_ROUTES && getline(file, line)) {
        removeCR(line);
        if (splitLine(line, p, 8) != 8) continue;                 // bad line: skip
        if (!isWholeNumber(p[0]) || !isWholeNumber(p[5])) continue;
        if (!isDecimalNumber(p[6]) || !isDecimalNumber(p[7])) continue;

        Route& r = routes[routeCount];
        r.routeId = stoi(p[0]);
        r.from = p[1];
        r.to = p[2];
        r.departureTime = p[3];
        r.busNumber = p[4];
        r.seats = stoi(p[5]);
        r.distance = stof(p[6]);
        r.rate = stof(p[7]);
        r.fare = r.distance * r.rate;
        routeCount++;
    }
    file.close();
    return routeCount > 0;
}

// Purpose: write all routes to routes.txt.  Input: none.  Output: true if saved.
bool saveRoutes() {
    if (routeCount == 0) return false;
    ofstream file("data/routes.txt");
    if (!file.is_open()) return false;
    for (int i = 0; i < routeCount; i++) {
        file << routes[i].routeId << "," << routes[i].from << ","
             << routes[i].to << "," << routes[i].departureTime << ","
             << routes[i].busNumber << "," << routes[i].seats << ","
             << routes[i].distance << "," << routes[i].rate << "\n";
    }
    file.close();
    return true;
}
// Purpose: read users.txt into passengers[].
bool loadUsers() {
    userCount = 0;
    ifstream file("data/users.txt");
    if (!file.is_open()) return false;

    string line, p[4];
    while (userCount < MAX_USERS && getline(file, line)) {
        removeCR(line);
        if (splitLine(line, p, 4) != 4) continue;
        if (!isWholeNumber(p[0])) continue;

        passengers[userCount].passengerId = stoi(p[0]);
        passengers[userCount].name = p[1];
        passengers[userCount].username = p[2];
        passengers[userCount].password = p[3];
        userCount++;
    }
    file.close();
    return true;
}

// Purpose: write all passengers to users.txt.  Input: none.  Output: true if saved.
bool saveUsers() {
    ofstream file("data/users.txt");
    if (!file.is_open()) return false;
    for (int i = 0; i < userCount; i++) {
        file << passengers[i].passengerId << "," << passengers[i].name << ","
             << passengers[i].username << "," << passengers[i].password << "\n";
    }
    file.close();
    return true;
}
// Example:   1001,101,1,3B;3C,2,2400,Active
bool loadBookings() {
    bookingCount = 0;
    ifstream file("data/bookings.txt");
    if (!file.is_open()) return false;

    string line, p[7];
    while (bookingCount < INITIAL_BOOKING_CAPACITY && getline(file, line)) {
        removeCR(line);
        if (splitLine(line, p, 7) != 7) continue;
        if (!isWholeNumber(p[0]) || !isWholeNumber(p[1]) ||
            !isWholeNumber(p[2]) || !isWholeNumber(p[4])) continue;
        if (!isDecimalNumber(p[5])) continue;

        int seatCount = stoi(p[4]);
        if (seatCount < 1 || seatCount > MAX_SEATS_PER_BOOKING) continue;

        // split the seat labels at ';'
        string labels[MAX_SEATS_PER_BOOKING];
        stringstream ss(p[3]);
        string label;
        int found = 0;
        while (found < MAX_SEATS_PER_BOOKING && getline(ss, label, ';')) {
            labels[found] = label;
            found++;
        }
        if (found != seatCount) continue;                 // labels must match count

        Booking& b = bookings[bookingCount];
        b.ticketNo = stoi(p[0]);
        b.passengerId = stoi(p[1]);
        b.routeId = stoi(p[2]);
        b.numberOfSeats = seatCount;
        for (int i = 0; i < seatCount; i++) b.seatLabels[i] = labels[i];
        b.totalFare = stof(p[5]);
        b.status = p[6];
        bookingCount++;
    }
    file.close();
    return true;
}

// Purpose: write all bookings to bookings.txt.  Input: none.  Output: true if saved.
bool saveBookings() {
    ofstream file("data/bookings.txt");
    if (!file.is_open()) return false;
    for (int i = 0; i < bookingCount; i++) {
        const Booking& b = bookings[i];
        file << b.ticketNo << "," << b.passengerId << "," << b.routeId << ",";
        for (int s = 0; s < b.numberOfSeats; s++) {
            if (s > 0) file << ";";
            file << b.seatLabels[s];
        }
        file << "," << b.numberOfSeats << "," << b.totalFare << ","
             << b.status << "\n";
    }
    file.close();
    return true;
}

// Purpose: read seats.txt into Member 4's seatMaps[][][].
bool loadSeats() {
    initSeats();                                  // function: all 'O'
    ifstream file("data/seats.txt");
    if (!file.is_open()) return false;

    string line, p[2];
    while (getline(file, line)) {
        removeCR(line);
        if (splitLine(line, p, 2) != 2) continue;
        if (!isWholeNumber(p[0])) continue;
        int routeId = stoi(p[0]);
        if (routeId < 1 || routeId > MAX_ROUTES) continue;
        if ((int)p[1].size() != ROWS * COLS) continue;

        bool allGood = true;
        for (int k = 0; k < ROWS * COLS; k++) {
            if (p[1][k] != 'O' && p[1][k] != 'X') allGood = false;
        }
        if (!allGood) continue;

        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                seatMaps[routeId - 1][r][c] = p[1][r * COLS + c];
    }
    file.close();
    return true;
}

// Purpose: write the seat map of every route to seats.txt.
// Input:   none.  Output: true if saved.
bool saveSeats() {
    ofstream file("data/seats.txt");
    if (!file.is_open()) return false;
    for (int route = 0; route < MAX_ROUTES; route++) {
        file << (route + 1) << ",";
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                file << seatMaps[route][r][c];
        file << "\n";
    }
    file.close();
    return true;
}

// Purpose: load everything at program start (order matters).
bool loadAllData() {
    bool routesOk = loadRoutes();
    loadUsers();
    loadBookings();
    loadSeats();
    return routesOk;
}

// Purpose: save all four files.
bool saveAllData() {
    bool ok = true;
    if (routeCount > 0 && !saveRoutes()) ok = false;   // never overwrite with nothing
    if (!saveUsers()) ok = false;
    if (!saveBookings()) ok = false;
    if (!saveSeats()) ok = false;
    return ok;
}

// Purpose: find a route in routes[] by its ID.
int findRouteIndex(int routeId) {
    for (int i = 0; i < routeCount; i++) {
        if (routes[i].routeId == routeId) return i;
    }
    return -1;
}

// Purpose: count free seats on a route (for the route list screen).
int countFreeSeats(int routeId) {
    if (routeId < 1 || routeId > MAX_ROUTES) return -1;
    return countFreeSeats(seatMaps[routeId - 1]);   // Member 4's counter does the counting
}

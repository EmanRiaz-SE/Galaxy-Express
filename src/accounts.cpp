#include "accounts.h"
#include "data.h"

using namespace std;

const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "admin123";

// Purpose: find a passenger by username.
int findPassenger(const string& username) {
    for (int i = 0; i < userCount; i++) {
        if (passengers[i].username == username) {
            return i;
        }}
    return -1;}
// Purpose: check that text is not empty and has no comma (comma splits our file lines).
bool isValidField(const string& text) {
    if (text.empty()) return false;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == ',') return false;
    }
    return true;
}
// Purpose: give the next free passenger ID (first one is 101).
int getNextPassengerId() {
    int biggest = 100;
    for (int i = 0; i < userCount; i++) {
        if (passengers[i].passengerId > biggest) biggest = passengers[i].passengerId;
    }
    return biggest + 1;
}
// Purpose: convert a password into a simple coded form.
string codePassword(const string& password)
{
    string coded = password;

    for (int i = 0; i < (int)coded.size(); i++)
    {
        coded[i] = coded[i] + 3;
    }

    return coded;
}
// Purpose: register a new passenger and save users.txt.
int registerPassenger(const string& name, const string& username,
    const string& password) {
    if (!isValidField(name) ||
        !isValidField(username) ||
        !isValidField(password))
        return -1;
    // Exact, case-sensitive username comparison.
    if (username == ADMIN_USERNAME || findPassenger(username) != -1)
        return -2;
    if (userCount >= MAX_USERS)
        return -3;
    passengers[userCount].passengerId = getNextPassengerId();
    passengers[userCount].name = name;
    passengers[userCount].username = username;
    passengers[userCount].password = codePassword(password);
    userCount++;
    saveUsers();
    return passengers[userCount - 1].passengerId;}

// Purpose: check username + password for a passenger or the admin.
int login(const string& username, const string& password, const string& role) {
    if (role == "admin") {
        if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD) return 1;
        return -1;
    }
    if (role == "passenger") {
        int index = findPassenger(username);
        if (index != -1 && passengers[index].password == codePassword(password))
            return passengers[index].passengerId;
    }
    return -1;
}

#ifndef ACCOUNTS_H
#define ACCOUNTS_H
#include <string>

int registerPassenger(const std::string& name, const std::string& username,
                      const std::string& password);
// Returns the passenger ID or 1 for the admin, -1 if login fails
int login(const std::string& username, const std::string& password,
          const std::string& role);
// Returns index of the passenger in passengers[], -1 if not found.
int findPassenger(const std::string& username);
#endif

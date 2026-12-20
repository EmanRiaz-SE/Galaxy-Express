#include "utilities.h"
#include "constants.h"

// Named constants instead of "magic numbers" in the formulas.
const float STUDENT_DISCOUNT = 0.20f;   // 20% off for students
const float REFUND_RATE      = 0.80f;   // 80% refunded, 20% cancellation charge


float calculateFare(float fare, int seats, bool isStudent)
{
    if (fare < 0 || seats < 1 || seats > MAX_SEATS_PER_BOOKING)
        return -1.0f;                       // error signal

    float total = fare * seats;             // original total

    if (isStudent)
        total = total - (total * STUDENT_DISCOUNT);   // take 20% off

    return total;
}

float calculateRefund(float totalFare)
{
    if (totalFare < 0)
        return -1.0f;                       // error signal

    return totalFare * REFUND_RATE;
}
int countFreeSeats(const char seats[10][4])
{
    int count = 0;

    for (int row = 0; row < ROWS; row++)        // rows 0..9
    {
        for (int col = 0; col < COLS; col++)    // cols 0..3
        {
            if (seats[row][col] == 'O')         // free seat
                count++;
        }
    }
    return count;
}

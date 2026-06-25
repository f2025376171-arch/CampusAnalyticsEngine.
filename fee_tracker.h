#ifndef FEE_TRACKER_H
#define FEE_TRACKER_H

#include <vector>
#include <string>
using namespace std;

// fees.txt column indices
const int FCOL_ROLL = 0;
const int FCOL_SEMESTER = 1;
const int FCOL_DUE = 2;
const int FCOL_PAID = 3;
const int FCOL_DUE_DATE = 4;
const int FCOL_PAID_DATE = 5;

const string FEES_FILE = "data/fees.txt";

// Validates a date string is in DD-MM-YYYY format using string checks (no regex).
bool isValidDateFormat(const string& date);

// Parses two DD-MM-YYYY strings into a manual day count (using a fixed
// month-length array, no ctime) and returns date2 - date1 in days.
int daysBetween(const string& date1, const string& date2);

// Validates date format, updates fees.txt's amount_paid and paid_date for
// the given roll+semester. Returns false on validation failure.
bool recordPayment(const string& roll, const string& semester, double amount, const string& paidDate);

// Reads due_date and paid_date (or today's placeholder if unpaid) from
// fees.txt, calls daysBetween, and charges 2% of amount_due per complete
// overdue week. Returns 0 if not overdue or already settled on time.
double computeLateFine(const string& roll, const string& semester);

// Prints a formatted receipt: tuition breakdown, late fine if any, total
// due, paid, balance. Uses setw/setfill from <iomanip>.
void generateReceipt(const string& roll, const string& semester);

// Returns rows {roll, semester, balance} for students with balance > 0
// past their due date, sorted descending by outstanding amount (bubble sort).
vector<vector<string>> getDefaulters();

#endif

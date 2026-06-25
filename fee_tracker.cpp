#include "fee_tracker.h"
#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>
using namespace std;

bool isValidDateFormat(const string& date) {
    // expects exactly DD-MM-YYYY (10 characters)
    if (date.length() != 10) return false;
    if (date[2] != '-' || date[5] != '-') return false;

    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) continue;
        if (!isdigit(date[i])) return false;
    }

    int day = atoi(date.substr(0, 2).c_str());
    int month = atoi(date.substr(3, 2).c_str());

    if (day < 1 || day > 31) return false;
    if (month < 1 || month > 12) return false;

    return true;
}

// manual month-length lookup (non-leap default; Feb handled with leap check)
static int daysInMonth(int month, int year) {
    int lengths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2) {
        bool isLeap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        if (isLeap) return 29;
    }
    return lengths[month - 1];
}

// converts a DD-MM-YYYY date into a running day count from a fixed epoch (year 0)
static long toDayCount(const string& date) {
    int day = atoi(date.substr(0, 2).c_str());
    int month = atoi(date.substr(3, 2).c_str());
    int year = atoi(date.substr(6, 4).c_str());

    long totalDays = 0;

    // add days for all complete years before this year
    for (int y = 0; y < year; y++) {
        bool isLeap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
        totalDays += isLeap ? 366 : 365;
    }

    // add days for all complete months before this month, in this year
    for (int m = 1; m < month; m++) {
        totalDays += daysInMonth(m, year);
    }

    totalDays += day;
    return totalDays;
}

int daysBetween(const string& date1, const string& date2) {
    if (!isValidDateFormat(date1) || !isValidDateFormat(date2)) return 0;
    long d1 = toDayCount(date1);
    long d2 = toDayCount(date2);
    return (int)(d2 - d1);
}

bool recordPayment(const string& roll, const string& semester, double amount, const string& paidDate) {
    if (!isValidDateFormat(paidDate)) {
        cout << "Invalid date format. Expected DD-MM-YYYY." << endl;
        return false;
    }
    if (amount <= 0) {
        cout << "Payment amount must be positive." << endl;
        return false;
    }

    vector<vector<string>> all = readTXT(FEES_FILE);
    vector<string> header = readHeader(FEES_FILE);
    bool found = false;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= FCOL_PAID_DATE) continue;
        if (all[i][FCOL_ROLL] == roll && all[i][FCOL_SEMESTER] == semester) {
            double existingPaid = atof(all[i][FCOL_PAID].c_str());
            double newPaid = existingPaid + amount;

            char buf[16];
            snprintf(buf, sizeof(buf), "%.2f", newPaid);
            all[i][FCOL_PAID] = string(buf);
            all[i][FCOL_PAID_DATE] = paidDate;
            found = true;
            break;
        }
    }

    if (found) writeTXT(FEES_FILE, header, all);
    else cout << "No fee record found for roll " << roll << ", semester " << semester << endl;
    return found;
}

double computeLateFine(const string& roll, const string& semester) {
    vector<vector<string>> all = readTXT(FEES_FILE);

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= FCOL_PAID_DATE) continue;
        if (all[i][FCOL_ROLL] != roll || all[i][FCOL_SEMESTER] != semester) continue;

        string dueDate = all[i][FCOL_DUE_DATE];
        string paidDate = all[i][FCOL_PAID_DATE];

        if (paidDate.length() == 0) return 0.0; // not yet paid, can't measure lateness without ctime

        int diff = daysBetween(dueDate, paidDate);
        if (diff <= 0) return 0.0; // paid on or before due date

        int completeWeeks = diff / 7;
        if (completeWeeks == 0) return 0.0;

        double amountDue = atof(all[i][FCOL_DUE].c_str());
        return amountDue * 0.02 * completeWeeks;
    }
    return 0.0;
}

void generateReceipt(const string& roll, const string& semester) {
    vector<vector<string>> all = readTXT(FEES_FILE);

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= FCOL_PAID_DATE) continue;
        if (all[i][FCOL_ROLL] != roll || all[i][FCOL_SEMESTER] != semester) continue;

        vector<string> student = searchByRoll(roll);
        string name = (student.size() > COL_NAME) ? student[COL_NAME] : "";

        double due = atof(all[i][FCOL_DUE].c_str());
        double paid = atof(all[i][FCOL_PAID].c_str());
        double fine = computeLateFine(roll, semester);
        double balance = due + fine - paid;

        cout << "\n================= FEE RECEIPT =================" << endl;
        cout << left << setw(18) << "Roll No:" << roll << endl;
        cout << left << setw(18) << "Name:" << name << endl;
        cout << left << setw(18) << "Semester:" << semester << endl;
        cout << "-------------------------------------------------" << endl;
        cout << left << setw(22) << "Tuition Due" << right << setw(10) << fixed << setprecision(2) << due << endl;
        if (fine > 0) {
            cout << left << setw(22) << "Late Fine" << right << setw(10) << fixed << setprecision(2) << fine << endl;
        }
        cout << left << setw(22) << "Total Payable" << right << setw(10) << fixed << setprecision(2) << (due + fine) << endl;
        cout << left << setw(22) << "Amount Paid" << right << setw(10) << fixed << setprecision(2) << paid << endl;
        cout << "-------------------------------------------------" << endl;
        cout << left << setw(22) << "Balance" << right << setw(10) << fixed << setprecision(2) << balance << endl;
        cout << "=================================================\n" << endl;
        return;
    }

    cout << "No fee record found for roll " << roll << ", semester " << semester << endl;
}

vector<vector<string>> getDefaulters() {
    vector<vector<string>> all = readTXT(FEES_FILE);
    vector<vector<string>> defaulters;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= FCOL_PAID_DATE) continue;

        double due = atof(all[i][FCOL_DUE].c_str());
        double paid = atof(all[i][FCOL_PAID].c_str());
        double fine = computeLateFine(all[i][FCOL_ROLL], all[i][FCOL_SEMESTER]);
        double balance = due + fine - paid;

        // unpaid past due date if paid_date empty and balance > 0
        if (balance > 0 && all[i][FCOL_PAID_DATE].length() == 0) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%.2f", balance);

            vector<string> row;
            row.push_back(all[i][FCOL_ROLL]);
            row.push_back(all[i][FCOL_SEMESTER]);
            row.push_back(string(buf));
            defaulters.push_back(row);
        }
    }

    // bubble sort descending by outstanding amount (index 2)
    int n = defaulters.size();
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            double a = atof(defaulters[j][2].c_str());
            double b = atof(defaulters[j + 1][2].c_str());
            if (a < b) {
                vector<string> temp = defaulters[j];
                defaulters[j] = defaulters[j + 1];
                defaulters[j + 1] = temp;
            }
        }
    }

    return defaulters;
}

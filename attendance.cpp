#include "attendance.h"
#include "course_ops.h"
#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>
using namespace std;

// Module-level backup of the file rows as they existed right before the
// most recent markAttendance() call, used by undoLastSession().
static vector<vector<string>> g_backup;
static bool g_backupExists = false;

void markAttendance(const string& courseCode, const string& date) {
    vector<vector<string>> enrolled = listEnrolledStudents(courseCode);
    if (enrolled.size() == 0) {
        cout << "No students enrolled in " << courseCode << "." << endl;
        return;
    }

    // snapshot current file state before any new rows are appended
    g_backup = readTXT(ATTENDANCE_FILE);
    g_backupExists = true;

    vector<vector<string>> newRows = g_backup; // start with existing rows

    for (size_t i = 0; i < enrolled.size(); i++) {
        string roll = enrolled[i][ECOL_ROLL];
        vector<string> student = searchByRoll(roll);
        string name = (student.size() > COL_NAME) ? student[COL_NAME] : roll;

        string status = "";
        while (status != "P" && status != "A" && status != "L") {
            cout << "Mark attendance for " << roll << " (" << name << ") [P/A/L]: ";
            cin >> status;
        }

        vector<string> row;
        row.push_back(roll);
        row.push_back(courseCode);
        row.push_back(date);
        row.push_back(status);

        appendTXT(ATTENDANCE_FILE, row);
        newRows.push_back(row);
    }

    cout << "Attendance recorded for " << enrolled.size() << " student(s)." << endl;
}

double getAttendancePct(const string& roll, const string& courseCode) {
    vector<vector<string>> all = readTXT(ATTENDANCE_FILE);
    double presentEquivalent = 0.0;
    int totalSessions = 0;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= ACOL_STATUS) continue;
        if (all[i][ACOL_ROLL] != roll || all[i][ACOL_COURSE] != courseCode) continue;

        totalSessions++;
        string status = all[i][ACOL_STATUS];
        if (status == "P") {
            presentEquivalent += 1.0;
        } else if (status == "L") {
            presentEquivalent += 0.5;
        }
        // "A" contributes 0
    }

    if (totalSessions == 0) return 0.0;
    return (presentEquivalent / (double)totalSessions) * 100.0;
}

vector<vector<string>> getShortageList(const string& courseCode) {
    vector<vector<string>> result;
    vector<vector<string>> enrolled = listEnrolledStudents(courseCode);

    for (size_t i = 0; i < enrolled.size(); i++) {
        string roll = enrolled[i][ECOL_ROLL];
        double pct = getAttendancePct(roll, courseCode);

        if (pct < 75.0) {
            vector<string> student = searchByRoll(roll);
            string name = (student.size() > COL_NAME) ? student[COL_NAME] : "";

            char buf[16];
            snprintf(buf, sizeof(buf), "%.2f", pct);

            vector<string> row;
            row.push_back(roll);
            row.push_back(name);
            row.push_back(courseCode);
            row.push_back(string(buf));
            result.push_back(row);
        }
    }
    return result;
}

bool undoLastSession() {
    if (!g_backupExists) {
        cout << "No previous session to undo." << endl;
        return false;
    }

    vector<string> header = readHeader(ATTENDANCE_FILE);
    writeTXT(ATTENDANCE_FILE, header, g_backup);
    g_backupExists = false; // backup consumed
    cout << "Last attendance session undone." << endl;
    return true;
}

void printDailySheet(const string& courseCode, const string& date) {
    vector<vector<string>> all = readTXT(ATTENDANCE_FILE);

    cout << "\n----- Daily Attendance Sheet: " << courseCode << " (" << date << ") -----" << endl;
    cout << left << setw(14) << "Roll" << setw(20) << "Name" << setw(8) << "Status" << endl;
    cout << "-----------------------------------------------" << endl;

    bool any = false;
    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= ACOL_STATUS) continue;
        if (all[i][ACOL_COURSE] != courseCode || all[i][ACOL_DATE] != date) continue;

        string roll = all[i][ACOL_ROLL];
        vector<string> student = searchByRoll(roll);
        string name = (student.size() > COL_NAME) ? student[COL_NAME] : "";

        cout << left << setw(14) << roll << setw(20) << name << setw(8) << all[i][ACOL_STATUS] << endl;
        any = true;
    }

    if (!any) cout << "No attendance recorded for this date." << endl;
    cout << "-------------------------------------------------\n" << endl;
}

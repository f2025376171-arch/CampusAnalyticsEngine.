#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#include <vector>
#include <string>
using namespace std;

// attendance_log.txt column indices
const int ACOL_ROLL = 0;
const int ACOL_COURSE = 1;
const int ACOL_DATE = 2;
const int ACOL_STATUS = 3;

const string ATTENDANCE_FILE = "data/attendance_log.txt";

// Iterates enrolled students of courseCode, prompts P/A/L for each.
// Saves a backup of the pre-session file rows before appending new ones.
void markAttendance(const string& courseCode, const string& date);

// Computes (present + 0.5*late) / totalSessions * 100.0 using an
// accumulator loop. Returns 0.0 if the student has no sessions.
double getAttendancePct(const string& roll, const string& courseCode);

// Returns rows {roll, name, courseCode, pct as string} for students
// enrolled in courseCode whose attendance percentage is below 75.
vector<vector<string>> getShortageList(const string& courseCode);

// Restores attendance_log.txt from the pre-session backup snapshot.
// Returns false if no backup exists (i.e. markAttendance was never called
// in this run).
bool undoLastSession();

// Prints a formatted console table of all enrolled students and their
// attendance status for the given course + date.
void printDailySheet(const string& courseCode, const string& date);

#endif

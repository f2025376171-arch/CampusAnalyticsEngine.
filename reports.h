#ifndef REPORTS_H
#define REPORTS_H

#include <string>
using namespace std;

// All active students sorted by CGPA descending, formatted with a rank column.
void printMeritList();

// Students with any course attendance < 75%. Shows roll, name, course, pct.
void printAttendanceDefaulters();

// Calls getDefaulters() and prints with outstanding amount + weeks overdue.
void printFeeDefaulters();

// Full result sheet with borders: grade, GPA, attendance status per student.
void printSemesterResult(const string& semester);

// Groups students by dept using nested loops + parallel arrays. Shows
// count, average CGPA, and pass rate (based on grades.txt) per department.
void printDepartmentSummary();

// Redirects cout to an ofstream for the chosen report, restores cout after.
// reportName: "merit" | "attendance" | "fees" | "department"
void exportReportToFile(const string& reportName, const string& outFile);

#endif

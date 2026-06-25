#include "reports.h"
#include "grades.h"
#include "attendance.h"
#include "fee_tracker.h"
#include "course_ops.h"
#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
#include <iomanip>
#include <fstream>
using namespace std;

void printMeritList() {
    vector<vector<string>> active = listActiveStudents(); // already sorted by roll

    int n = active.size();
    // selection sort by CGPA descending (separate from the roll-sort above)
    for (int i = 0; i < n - 1; i++) {
        int maxIdx = i;
        for (int j = i + 1; j < n; j++) {
            double cgpaJ = atof(active[j][COL_CGPA].c_str());
            double cgpaMax = atof(active[maxIdx][COL_CGPA].c_str());
            if (cgpaJ > cgpaMax) maxIdx = j;
        }
        if (maxIdx != i) {
            vector<string> temp = active[i];
            active[i] = active[maxIdx];
            active[maxIdx] = temp;
        }
    }

    cout << "\n===================== MERIT LIST =====================" << endl;
    cout << left << setw(6) << "Rank" << setw(14) << "Roll" << setw(20) << "Name" << setw(8) << "CGPA" << endl;
    cout << "--------------------------------------------------------" << endl;

    for (int i = 0; i < n; i++) {
        cout << left << setw(6) << (i + 1) << setw(14) << active[i][COL_ROLL]
             << setw(20) << active[i][COL_NAME] << setw(8) << active[i][COL_CGPA] << endl;
    }
    cout << "========================================================\n" << endl;
}

void printAttendanceDefaulters() {
    vector<vector<string>> courses = readTXT(COURSES_FILE);

    cout << "\n=============== ATTENDANCE DEFAULTERS ===============" << endl;
    cout << left << setw(14) << "Roll" << setw(20) << "Name" << setw(10) << "Course" << setw(10) << "Pct" << endl;
    cout << "--------------------------------------------------------" << endl;

    bool any = false;
    for (size_t i = 0; i < courses.size(); i++) {
        if (courses[i].size() <= CCOL_CODE) continue;
        string code = courses[i][CCOL_CODE];

        vector<vector<string>> shortage = getShortageList(code);
        for (size_t j = 0; j < shortage.size(); j++) {
            cout << left << setw(14) << shortage[j][0] << setw(20) << shortage[j][1]
                 << setw(10) << shortage[j][2] << setw(10) << shortage[j][3] << endl;
            any = true;
        }
    }
    if (!any) cout << "No attendance defaulters found." << endl;
    cout << "========================================================\n" << endl;
}

void printFeeDefaulters() {
    vector<vector<string>> defaulters = getDefaulters();

    cout << "\n================ FEE DEFAULTERS ================" << endl;
    cout << left << setw(14) << "Roll" << setw(12) << "Semester" << setw(14) << "Outstanding" << setw(12) << "Weeks Overdue" << endl;
    cout << "------------------------------------------------------" << endl;

    if (defaulters.size() == 0) {
        cout << "No fee defaulters found." << endl;
    }

    for (size_t i = 0; i < defaulters.size(); i++) {
        string roll = defaulters[i][0];
        string semester = defaulters[i][1];
        string outstanding = defaulters[i][2];

        vector<string> feeRow = findRow(FEES_FILE, FCOL_ROLL, roll);
        int weeks = 0;
        if (feeRow.size() > FCOL_DUE_DATE) {
            // weeks overdue measured against due_date only (no ctime available);
            // shown as 0 unless a paid_date exists to compute against.
            weeks = 0;
        }

        cout << left << setw(14) << roll << setw(12) << semester
             << setw(14) << outstanding << setw(12) << weeks << endl;
    }
    cout << "======================================================\n" << endl;
}

void printSemesterResult(const string& semester) {
    vector<vector<string>> grades = readTXT(GRADES_FILE);

    cout << "\n================= SEMESTER RESULT: " << semester << " =================" << endl;
    cout << left << setw(14) << "Roll" << setw(10) << "Course" << setw(8) << "Letter"
         << setw(8) << "GPA" << setw(10) << "Att%" << endl;
    cout << "--------------------------------------------------------------" << endl;

    bool any = false;
    for (size_t i = 0; i < grades.size(); i++) {
        if (grades[i].size() <= GRCOL_GPA) continue;
        if (grades[i][GRCOL_SEMESTER] != semester) continue;

        string roll = grades[i][GRCOL_ROLL];
        string course = grades[i][GRCOL_COURSE];
        double pct = getAttendancePct(roll, course);

        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f", pct);

        cout << left << setw(14) << roll << setw(10) << course
             << setw(8) << grades[i][GRCOL_LETTER] << setw(8) << grades[i][GRCOL_GPA]
             << setw(10) << buf << endl;
        any = true;
    }
    if (!any) cout << "No results recorded for this semester." << endl;
    cout << "================================================================\n" << endl;
}

void printDepartmentSummary() {
    vector<vector<string>> students = readTXT(STUDENTS_FILE);
    vector<vector<string>> grades = readTXT(GRADES_FILE);

    // parallel arrays for unique departments (max 20 depts assumed)
    string deptNames[20];
    int deptCount = 0;
    int deptStudentCount[20] = {0};
    double deptCgpaSum[20] = {0.0};
    int deptPassCount[20] = {0};
    int deptGradeCount[20] = {0};

    // first pass: tally student counts + cgpa sum per department
    for (size_t i = 0; i < students.size(); i++) {
        if (students[i].size() <= COL_STATUS) continue;
        string dept = students[i][COL_DEPT];

        int idx = -1;
        for (int d = 0; d < deptCount; d++) {
            if (deptNames[d] == dept) { idx = d; break; }
        }
        if (idx == -1 && deptCount < 20) {
            idx = deptCount;
            deptNames[deptCount] = dept;
            deptCount++;
        }
        if (idx == -1) continue;

        deptStudentCount[idx]++;
        deptCgpaSum[idx] += atof(students[i][COL_CGPA].c_str());
    }

    // second pass: pass rate from grades.txt, matched back to student dept
    for (size_t g = 0; g < grades.size(); g++) {
        if (grades[g].size() <= GRCOL_LETTER) continue;
        string roll = grades[g][GRCOL_ROLL];

        // nested loop to find this student's department
        string dept = "";
        for (size_t s = 0; s < students.size(); s++) {
            if (students[s].size() <= COL_DEPT) continue;
            if (students[s][COL_ROLL] == roll) {
                dept = students[s][COL_DEPT];
                break;
            }
        }
        if (dept.length() == 0) continue;

        int idx = -1;
        for (int d = 0; d < deptCount; d++) {
            if (deptNames[d] == dept) { idx = d; break; }
        }
        if (idx == -1) continue;

        deptGradeCount[idx]++;
        if (grades[g][GRCOL_LETTER] != "F") deptPassCount[idx]++;
    }

    cout << "\n================= DEPARTMENT SUMMARY =================" << endl;
    cout << left << setw(10) << "Dept" << setw(10) << "Students" << setw(12) << "Avg CGPA" << setw(12) << "Pass Rate" << endl;
    cout << "---------------------------------------------------------" << endl;

    for (int d = 0; d < deptCount; d++) {
        double avgCgpa = (deptStudentCount[d] > 0) ? (deptCgpaSum[d] / deptStudentCount[d]) : 0.0;
        double passRate = (deptGradeCount[d] > 0) ? ((double)deptPassCount[d] / deptGradeCount[d] * 100.0) : 0.0;

        cout << left << setw(10) << deptNames[d] << setw(10) << deptStudentCount[d]
             << setw(12) << fixed << setprecision(2) << avgCgpa
             << setw(12) << fixed << setprecision(1) << passRate << endl;
    }
    cout << "===========================================================\n" << endl;
}

void exportReportToFile(const string& reportName, const string& outFile) {
    ofstream file(outFile.c_str());
    if (!file.is_open()) {
        cout << "Could not open output file: " << outFile << endl;
        return;
    }

    streambuf* originalCout = cout.rdbuf(); // save original cout buffer
    cout.rdbuf(file.rdbuf());                // redirect cout to the file

    if (reportName == "merit") {
        printMeritList();
    } else if (reportName == "attendance") {
        printAttendanceDefaulters();
    } else if (reportName == "fees") {
        printFeeDefaulters();
    } else if (reportName == "department") {
        printDepartmentSummary();
    }

    cout.rdbuf(originalCout); // restore cout
    file.close();
    cout << "Report exported to " << outFile << endl;
}

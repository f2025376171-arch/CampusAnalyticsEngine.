#include <iostream>
#include <iomanip>
#include <limits>
#include "filehandler.h"
#include "student_ops.h"
#include "course_ops.h"
#include "attendance.h"
#include "grades.h"
#include "fee_tracker.h"
#include "reports.h"
using namespace std;

// ---------- small input helpers ----------
static int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid number, try again." << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

static double readDouble(const string& prompt) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid number, try again." << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

static string readLine(const string& prompt) {
    string line;
    cout << prompt;
    getline(cin, line);
    return line;
}

// ---------- Bonus feature: search-as-you-type ----------
// Reads one character at a time in a while loop; after every keystroke
// re-filters the active student list by prefix match (using substr +
// length comparisons only) and reprints it.
static void liveSearchStudents() {
    vector<vector<string>> all = listActiveStudents();
    string query = "";
    char ch;

    cout << "\nLive search (type a name prefix, press Enter to finish):" << endl;
    cout << "> " << query << flush;

    while (cin.get(ch)) {
        if (ch == '\n') break;

        if (ch == 127 || ch == 8) { // backspace handling, best-effort
            if (query.length() > 0) query = query.substr(0, query.length() - 1);
        } else {
            query += ch;
        }

        // reprint filtered list after each keystroke
        cout << "\n--- matches for \"" << query << "\" ---" << endl;
        bool any = false;
        for (size_t i = 0; i < all.size(); i++) {
            string name = all[i][COL_NAME];
            if (name.length() >= query.length() &&
                name.substr(0, query.length()) == query) {
                cout << "  " << all[i][COL_ROLL] << "  " << name << endl;
                any = true;
            }
        }
        if (!any) cout << "  (no matches)" << endl;
        cout << "> " << query << flush;
    }
    cout << endl;
}

// ---------- Level 3 menus ----------
static void studentMenu() {
    int choice;
    do {
        cout << "\n--- Student Management ---" << endl;
        cout << "1. Add Student" << endl;
        cout << "2. Search by Roll" << endl;
        cout << "3. Search by Name" << endl;
        cout << "4. Live Search (bonus)" << endl;
        cout << "5. Update Student" << endl;
        cout << "6. Soft Delete Student" << endl;
        cout << "7. List Active Students" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) {
            string roll = readLine("Roll (BSAI-YY-XXX): ");
            string name = readLine("Name: ");
            string dept = readLine("Department: ");
            double cgpa = readDouble("CGPA: ");
            if (addStudent(roll, name, dept, cgpa)) cout << "Student added." << endl;
        } else if (choice == 2) {
            string roll = readLine("Roll: ");
            vector<string> s = searchByRoll(roll);
            if (s.size() == 0) cout << "Not found." << endl;
            else cout << s[COL_ROLL] << " | " << s[COL_NAME] << " | " << s[COL_DEPT]
                      << " | " << s[COL_CGPA] << " | " << s[COL_STATUS] << endl;
        } else if (choice == 3) {
            string sub = readLine("Name contains: ");
            vector<vector<string>> results = searchByName(sub);
            for (size_t i = 0; i < results.size(); i++) {
                cout << results[i][COL_ROLL] << " | " << results[i][COL_NAME] << endl;
            }
            if (results.size() == 0) cout << "No matches." << endl;
        } else if (choice == 4) {
            liveSearchStudents();
        } else if (choice == 5) {
            string roll = readLine("Roll to update: ");
            cout << "Field: 1=Name 2=Dept 3=CGPA 4=Status" << endl;
            int field = readInt("Field number: ");
            int colIndex = (field == 1) ? COL_NAME : (field == 2) ? COL_DEPT
                          : (field == 3) ? COL_CGPA : COL_STATUS;
            string newVal = readLine("New value: ");
            if (updateStudent(roll, colIndex, newVal)) cout << "Updated." << endl;
            else cout << "Student not found." << endl;
        } else if (choice == 6) {
            string roll = readLine("Roll to soft-delete: ");
            if (softDelete(roll)) cout << "Student marked inactive." << endl;
            else cout << "Student not found." << endl;
        } else if (choice == 7) {
            vector<vector<string>> active = listActiveStudents();
            for (size_t i = 0; i < active.size(); i++) {
                cout << active[i][COL_ROLL] << " | " << active[i][COL_NAME]
                     << " | " << active[i][COL_DEPT] << " | " << active[i][COL_CGPA] << endl;
            }
        }
    } while (choice != 0);
}

static void courseMenu() {
    int choice;
    do {
        cout << "\n--- Course Management ---" << endl;
        cout << "1. Enroll Student" << endl;
        cout << "2. Drop Course" << endl;
        cout << "3. View Credit Load" << endl;
        cout << "4. List Enrolled Students" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) {
            string roll = readLine("Roll: ");
            string code = readLine("Course code: ");
            string sem = readLine("Semester (e.g. Fall2025): ");
            EnrollResult r = enrollStudent(roll, code, sem);
            cout << enrollResultToString(r) << endl;
        } else if (choice == 2) {
            string roll = readLine("Roll: ");
            string code = readLine("Course code: ");
            string sem = readLine("Semester: ");
            if (dropCourse(roll, code, sem)) cout << "Course dropped." << endl;
            else cout << "Drop not permitted or enrollment not found." << endl;
        } else if (choice == 3) {
            string roll = readLine("Roll: ");
            string sem = readLine("Semester: ");
            cout << "Credit load: " << getCreditLoad(roll, sem) << " hrs" << endl;
        } else if (choice == 4) {
            string code = readLine("Course code: ");
            vector<vector<string>> list = listEnrolledStudents(code);
            for (size_t i = 0; i < list.size(); i++) {
                cout << list[i][ECOL_ROLL] << " | " << list[i][ECOL_SEMESTER] << endl;
            }
        }
    } while (choice != 0);
}

static void attendanceMenu() {
    int choice;
    do {
        cout << "\n--- Attendance ---" << endl;
        cout << "1. Mark Attendance" << endl;
        cout << "2. View Attendance %" << endl;
        cout << "3. Shortage List" << endl;
        cout << "4. Undo Last Session" << endl;
        cout << "5. Print Daily Sheet" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) {
            string code = readLine("Course code: ");
            string date = readLine("Date (DD-MM-YYYY): ");
            markAttendance(code, date);
        } else if (choice == 2) {
            string roll = readLine("Roll: ");
            string code = readLine("Course code: ");
            cout << "Attendance %: " << getAttendancePct(roll, code) << endl;
        } else if (choice == 3) {
            string code = readLine("Course code: ");
            vector<vector<string>> list = getShortageList(code);
            for (size_t i = 0; i < list.size(); i++) {
                cout << list[i][0] << " | " << list[i][1] << " | " << list[i][3] << "%" << endl;
            }
        } else if (choice == 4) {
            undoLastSession();
        } else if (choice == 5) {
            string code = readLine("Course code: ");
            string date = readLine("Date: ");
            printDailySheet(code, date);
        }
    } while (choice != 0);
}

static void gradesMenu() {
    int choice;
    do {
        cout << "\n--- Grades ---" << endl;
        cout << "1. Enter Marks" << endl;
        cout << "2. View GPA" << endl;
        cout << "3. Class Statistics" << endl;
        cout << "4. Apply Attendance Penalty" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) {
            string roll = readLine("Roll: ");
            string code = readLine("Course code: ");
            string sem = readLine("Semester: ");

            int nQuiz = readInt("Number of quizzes (max 5): ");
            if (nQuiz > 5) nQuiz = 5;
            double quiz[5];
            for (int i = 0; i < nQuiz; i++) quiz[i] = readDouble("  Quiz mark: ");

            int nAsgn = readInt("Number of assignments: ");
            double asgn[20];
            if (nAsgn > 20) nAsgn = 20;
            for (int i = 0; i < nAsgn; i++) asgn[i] = readDouble("  Assignment mark: ");

            double mid = readDouble("Mid marks (out of 40): ");
            double final_ = readDouble("Final marks (out of 60): ");

            if (enterMarks(roll, code, sem, quiz, nQuiz, asgn, nAsgn, mid, final_)) {
                cout << "Marks recorded." << endl;
            }
        } else if (choice == 2) {
            string roll = readLine("Roll: ");
            string sem = readLine("Semester: ");
            cout << "GPA: " << computeGPA(roll, sem) << endl;
        } else if (choice == 3) {
            string code = readLine("Course code: ");
            string sem = readLine("Semester: ");
            Stats s = computeClassStats(code, sem);
            cout << "Highest: " << s.highest << " Lowest: " << s.lowest
                 << " Mean: " << s.mean << " Median: " << s.median << endl;
        } else if (choice == 4) {
            string roll = readLine("Roll: ");
            string code = readLine("Course code: ");
            string letter = applyAttendancePenalty(roll, code);
            cout << "Final letter grade: " << letter << endl;
        }
    } while (choice != 0);
}

static void feeMenu() {
    int choice;
    do {
        cout << "\n--- Fees ---" << endl;
        cout << "1. Record Payment" << endl;
        cout << "2. Compute Late Fine" << endl;
        cout << "3. Generate Receipt" << endl;
        cout << "4. List Fee Defaulters" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) {
            string roll = readLine("Roll: ");
            string sem = readLine("Semester: ");
            double amount = readDouble("Amount paid: ");
            string date = readLine("Paid date (DD-MM-YYYY): ");
            if (recordPayment(roll, sem, amount, date)) cout << "Payment recorded." << endl;
        } else if (choice == 2) {
            string roll = readLine("Roll: ");
            string sem = readLine("Semester: ");
            cout << "Late fine: " << computeLateFine(roll, sem) << endl;
        } else if (choice == 3) {
            string roll = readLine("Roll: ");
            string sem = readLine("Semester: ");
            generateReceipt(roll, sem);
        } else if (choice == 4) {
            vector<vector<string>> d = getDefaulters();
            for (size_t i = 0; i < d.size(); i++) {
                cout << d[i][0] << " | " << d[i][1] << " | " << d[i][2] << endl;
            }
        }
    } while (choice != 0);
}

static void reportsMenu() {
    int choice;
    do {
        cout << "\n--- Reports ---" << endl;
        cout << "1. Merit List" << endl;
        cout << "2. Attendance Defaulters" << endl;
        cout << "3. Fee Defaulters" << endl;
        cout << "4. Semester Result" << endl;
        cout << "5. Department Summary" << endl;
        cout << "6. Export Report to File" << endl;
        cout << "0. Back" << endl;
        choice = readInt("Choice: ");

        if (choice == 1) printMeritList();
        else if (choice == 2) printAttendanceDefaulters();
        else if (choice == 3) printFeeDefaulters();
        else if (choice == 4) {
            string sem = readLine("Semester: ");
            printSemesterResult(sem);
        } else if (choice == 5) printDepartmentSummary();
        else if (choice == 6) {
            cout << "Which report? merit / attendance / fees / department" << endl;
            string name = readLine("Report name: ");
            string out = readLine("Output filename (e.g. report.txt): ");
            exportReportToFile(name, out);
        }
    } while (choice != 0);
}

// ---------- Level 1: main menu ----------
int main() {
    int choice;
    cout << "=========================================" << endl;
    cout << "      CAMPUS ANALYTICS ENGINE" << endl;
    cout << "=========================================" << endl;

    do {
        cout << "\n========== MAIN MENU ==========" << endl;
        cout << "1. Student Management" << endl;
        cout << "2. Course Management" << endl;
        cout << "3. Attendance" << endl;
        cout << "4. Grades" << endl;
        cout << "5. Fees" << endl;
        cout << "6. Reports" << endl;
        cout << "0. Exit" << endl;
        choice = readInt("Choice: ");

        switch (choice) {
            case 1: studentMenu(); break;
            case 2: courseMenu(); break;
            case 3: attendanceMenu(); break;
            case 4: gradesMenu(); break;
            case 5: feeMenu(); break;
            case 6: reportsMenu(); break;
            case 0: cout << "Goodbye!" << endl; break;
            default: cout << "Invalid choice." << endl;
        }
    } while (choice != 0);

    return 0;
}

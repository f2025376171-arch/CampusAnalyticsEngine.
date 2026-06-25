#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
using namespace std;

// Format required: BSAI-YY-XXX  e.g. BSAI-23-014
bool isValidRollFormat(const string& roll) {
    if (roll.length() != 11) return false;

    if (roll.substr(0, 5) != "BSAI-") return false;

    // YY part: roll[5], roll[6] must be digits
    if (!isdigit(roll[5]) || !isdigit(roll[6])) return false;

    if (roll[7] != '-') return false;

    // XXX part: roll[8], roll[9], roll[10] must be digits
    if (!isdigit(roll[8]) || !isdigit(roll[9]) || !isdigit(roll[10])) return false;

    return true;
}

bool isValidName(const string& name) {
    for (size_t i = 0; i < name.length(); i++) {
        if (isdigit(name[i])) return false;
    }
    return name.length() > 0;
}

bool addStudent(const string& roll, const string& name, const string& dept, double cgpa) {
    if (!isValidRollFormat(roll)) {
        cout << "Invalid roll format. Expected BSAI-YY-XXX." << endl;
        return false;
    }
    if (!isValidName(name)) {
        cout << "Invalid name: must not contain digits." << endl;
        return false;
    }
    if (cgpa < 0.0 || cgpa > 4.0) {
        cout << "Invalid CGPA: must be between 0.0 and 4.0." << endl;
        return false;
    }
    if (rowExists(STUDENTS_FILE, COL_ROLL, roll)) {
        cout << "Duplicate roll number: " << roll << endl;
        return false;
    }

    vector<string> row;
    row.push_back(roll);
    row.push_back(name);
    row.push_back(dept);

    // format cgpa to 2 decimal places manually
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.2f", cgpa);
    row.push_back(string(buffer));
    row.push_back("active");

    appendTXT(STUDENTS_FILE, row);
    return true;
}

vector<string> searchByRoll(const string& roll) {
    return findRow(STUDENTS_FILE, COL_ROLL, roll);
}

vector<vector<string>> searchByName(const string& sub) {
    vector<vector<string>> matches;
    vector<vector<string>> all = readTXT(STUDENTS_FILE);

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= COL_NAME) continue;
        string name = all[i][COL_NAME];

        // does name contain sub? manual substring search
        bool found = false;
        if (sub.length() == 0) {
            found = true;
        } else if (name.length() >= sub.length()) {
            for (size_t start = 0; start + sub.length() <= name.length(); start++) {
                if (name.substr(start, sub.length()) == sub) {
                    found = true;
                    break;
                }
            }
        }
        if (found) matches.push_back(all[i]);
    }
    return matches;
}

bool updateStudent(const string& roll, int fieldIndex, const string& newValue) {
    if (fieldIndex == COL_ROLL) {
        cout << "Roll number cannot be updated." << endl;
        return false;
    }

    vector<vector<string>> all = readTXT(STUDENTS_FILE);
    vector<string> header = readHeader(STUDENTS_FILE);
    bool found = false;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() > COL_ROLL && all[i][COL_ROLL] == roll) {
            if (fieldIndex >= 0 && fieldIndex < (int)all[i].size()) {
                all[i][fieldIndex] = newValue;
                found = true;
            }
            break;
        }
    }

    if (found) writeTXT(STUDENTS_FILE, header, all);
    return found;
}

bool softDelete(const string& roll) {
    return updateStudent(roll, COL_STATUS, "inactive");
}

vector<vector<string>> listActiveStudents() {
    vector<vector<string>> all = readTXT(STUDENTS_FILE);
    vector<vector<string>> active;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() > COL_STATUS && all[i][COL_STATUS] == "active") {
            active.push_back(all[i]);
        }
    }

    // selection sort by roll number (string comparison, lexical = fine since
    // BSAI-YY-XXX format keeps fixed width digits)
    int n = active.size();
    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < n; j++) {
            if (active[j][COL_ROLL] < active[minIdx][COL_ROLL]) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            vector<string> temp = active[i];
            active[i] = active[minIdx];
            active[minIdx] = temp;
        }
    }

    return active;
}

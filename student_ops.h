#ifndef STUDENT_OPS_H
#define STUDENT_OPS_H

#include <vector>
#include <string>
using namespace std;

// students.txt column indices
const int COL_ROLL = 0;
const int COL_NAME = 1;
const int COL_DEPT = 2;
const int COL_CGPA = 3;
const int COL_STATUS = 4;

const string STUDENTS_FILE = "data/students.txt";

// Validates roll format BSAI-YY-XXX using substr + character checks (no regex).
bool isValidRollFormat(const string& roll);

// Validates that a name contains no digit characters.
bool isValidName(const string& name);

// Checks duplicates, validates roll/name/cgpa, appends to students.txt.
// Returns true on success, false if validation fails.
bool addStudent(const string& roll, const string& name, const string& dept, double cgpa);

// Returns student row, or empty vector if roll not found.
vector<string> searchByRoll(const string& roll);

// Returns all students whose name contains the given substring.
vector<vector<string>> searchByName(const string& substr);

// Loads file, finds row by roll, updates fieldIndex (not roll), rewrites file.
bool updateStudent(const string& roll, int fieldIndex, const string& newValue);

// Sets status field to 'inactive'. Row stays in file (soft delete).
bool softDelete(const string& roll);

// Returns all active students sorted by roll number using selection sort.
vector<vector<string>> listActiveStudents();

#endif

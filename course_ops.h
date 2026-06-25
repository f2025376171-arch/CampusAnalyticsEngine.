#ifndef COURSE_OPS_H
#define COURSE_OPS_H

#include <vector>
#include <string>
using namespace std;

// courses.txt column indices
const int CCOL_CODE = 0;
const int CCOL_TITLE = 1;
const int CCOL_CREDITS = 2;
const int CCOL_SEATS = 3;
const int CCOL_PREREQ = 4;

// enrollments.txt column indices
const int ECOL_ROLL = 0;
const int ECOL_COURSE = 1;
const int ECOL_SEMESTER = 2;
const int ECOL_STATUS = 3;

const string COURSES_FILE = "data/courses.txt";
const string ENROLLMENTS_FILE = "data/enrollments.txt";
const int MAX_CREDIT_LOAD = 21;

enum EnrollResult {
    ENROLL_SUCCESS,
    STUDENT_INACTIVE,
    COURSE_NOT_FOUND,
    NO_SEATS,
    ALREADY_ENROLLED,
    CREDIT_LIMIT_EXCEEDED,
    PREREQ_NOT_MET
};

// Returns a human readable string for an EnrollResult (helper for menus).
string enrollResultToString(EnrollResult result);

// Checks: student active, course exists, seats > enrolled count,
// student not already enrolled, credit load <= 21, prereq passed.
EnrollResult enrollStudent(const string& roll, const string& courseCode, const string& semester);

// Only permitted if no attendance rows exist for this student+course+semester.
// Updates enrollment status to 'dropped'. Returns false if not permitted.
bool dropCourse(const string& roll, const string& courseCode, const string& semester);

// Sums credit hours of all 'enrolled' enrollments for the given semester,
// using a nested loop over enrollments and courses files.
int getCreditLoad(const string& roll, const string& semester);

// Looks up the prereq field of courseCode. If not NONE, checks the grades
// file to confirm the student has a non-F grade in the prereq course.
bool checkPrerequisite(const string& roll, const string& courseCode);

// Returns all 'enrolled' status rows for the given course code.
vector<vector<string>> listEnrolledStudents(const string& courseCode);

#endif

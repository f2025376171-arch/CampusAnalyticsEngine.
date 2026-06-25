#include "course_ops.h"
#include "student_ops.h"
#include "filehandler.h"
#include <iostream>
using namespace std;

// grades.txt is read directly here (not via the grades module) to keep
// course_ops's dependency limited to filehandler + student_ops as per spec.
const string GRADES_FILE_PATH = "data/grades.txt";
// grades.txt columns: roll, course_code, semester, total, letter, gpa_points
const int GCOL_ROLL = 0;
const int GCOL_COURSE = 1;
const int GCOL_LETTER = 4;

string enrollResultToString(EnrollResult result) {
    switch (result) {
        case ENROLL_SUCCESS: return "Enrollment successful.";
        case STUDENT_INACTIVE: return "Student is not active.";
        case COURSE_NOT_FOUND: return "Course does not exist.";
        case NO_SEATS: return "No seats available in this course.";
        case ALREADY_ENROLLED: return "Student already enrolled in this course.";
        case CREDIT_LIMIT_EXCEEDED: return "Credit load limit (21 hrs) exceeded.";
        case PREREQ_NOT_MET: return "Prerequisite not met.";
    }
    return "Unknown result.";
}

int getCreditLoad(const string& roll, const string& semester) {
    vector<vector<string>> enrollments = readTXT(ENROLLMENTS_FILE);
    vector<vector<string>> courses = readTXT(COURSES_FILE);
    int totalCredits = 0;

    for (size_t i = 0; i < enrollments.size(); i++) {
        if (enrollments[i].size() <= ECOL_STATUS) continue;
        if (enrollments[i][ECOL_ROLL] != roll) continue;
        if (enrollments[i][ECOL_SEMESTER] != semester) continue;
        if (enrollments[i][ECOL_STATUS] != "enrolled") continue;

        string code = enrollments[i][ECOL_COURSE];

        // nested loop: find matching course to read its credit hours
        for (size_t j = 0; j < courses.size(); j++) {
            if (courses[j].size() <= CCOL_CREDITS) continue;
            if (courses[j][CCOL_CODE] == code) {
                totalCredits += atoi(courses[j][CCOL_CREDITS].c_str());
                break;
            }
        }
    }
    return totalCredits;
}

bool checkPrerequisite(const string& roll, const string& courseCode) {
    vector<string> course = findRow(COURSES_FILE, CCOL_CODE, courseCode);
    if (course.size() <= CCOL_PREREQ) return false; // course not found

    string prereq = course[CCOL_PREREQ];
    if (prereq == "NONE") return true; // no prerequisite required

    // search grades file for roll + prereq course, confirm grade != F
    vector<vector<string>> grades = readTXT(GRADES_FILE_PATH);
    for (size_t i = 0; i < grades.size(); i++) {
        if (grades[i].size() <= GCOL_LETTER) continue;
        if (grades[i][GCOL_ROLL] == roll && grades[i][GCOL_COURSE] == prereq) {
            if (grades[i][GCOL_LETTER] != "F") return true;
        }
    }
    return false; // not found, or found with an F
}

EnrollResult enrollStudent(const string& roll, const string& courseCode, const string& semester) {
    vector<string> student = searchByRoll(roll);
    if (student.size() <= COL_STATUS || student[COL_STATUS] != "active") {
        return STUDENT_INACTIVE;
    }

    vector<string> course = findRow(COURSES_FILE, CCOL_CODE, courseCode);
    if (course.size() <= CCOL_SEATS) {
        return COURSE_NOT_FOUND;
    }

    // count currently enrolled students in this course
    int enrolledCount = 0;
    vector<vector<string>> enrollments = readTXT(ENROLLMENTS_FILE);
    for (size_t i = 0; i < enrollments.size(); i++) {
        if (enrollments[i].size() <= ECOL_STATUS) continue;
        if (enrollments[i][ECOL_COURSE] == courseCode && enrollments[i][ECOL_STATUS] == "enrolled") {
            enrolledCount++;
        }
        if (enrollments[i][ECOL_ROLL] == roll && enrollments[i][ECOL_COURSE] == courseCode
            && enrollments[i][ECOL_SEMESTER] == semester && enrollments[i][ECOL_STATUS] == "enrolled") {
            return ALREADY_ENROLLED;
        }
    }

    int totalSeats = atoi(course[CCOL_SEATS].c_str());
    if (enrolledCount >= totalSeats) {
        return NO_SEATS;
    }

    int courseCredits = atoi(course[CCOL_CREDITS].c_str());
    if (getCreditLoad(roll, semester) + courseCredits > MAX_CREDIT_LOAD) {
        return CREDIT_LIMIT_EXCEEDED;
    }

    if (!checkPrerequisite(roll, courseCode)) {
        return PREREQ_NOT_MET;
    }

    vector<string> row;
    row.push_back(roll);
    row.push_back(courseCode);
    row.push_back(semester);
    row.push_back("enrolled");
    appendTXT(ENROLLMENTS_FILE, row);

    return ENROLL_SUCCESS;
}

bool dropCourse(const string& roll, const string& courseCode, const string& semester) {
    // check attendance_log.txt for any rows of this student+course+semester combo.
    // attendance_log.txt columns: roll, course_code, date, status (no semester column,
    // so we treat any existing attendance row for roll+course as blocking the drop).
    vector<vector<string>> attendance = readTXT("data/attendance_log.txt");
    for (size_t i = 0; i < attendance.size(); i++) {
        if (attendance[i].size() < 2) continue;
        if (attendance[i][0] == roll && attendance[i][1] == courseCode) {
            cout << "Cannot drop: attendance already recorded for this course." << endl;
            return false;
        }
    }

    vector<vector<string>> enrollments = readTXT(ENROLLMENTS_FILE);
    vector<string> header = readHeader(ENROLLMENTS_FILE);
    bool found = false;

    for (size_t i = 0; i < enrollments.size(); i++) {
        if (enrollments[i].size() <= ECOL_STATUS) continue;
        if (enrollments[i][ECOL_ROLL] == roll && enrollments[i][ECOL_COURSE] == courseCode
            && enrollments[i][ECOL_SEMESTER] == semester && enrollments[i][ECOL_STATUS] == "enrolled") {
            enrollments[i][ECOL_STATUS] = "dropped";
            found = true;
            break;
        }
    }

    if (found) writeTXT(ENROLLMENTS_FILE, header, enrollments);
    return found;
}

vector<vector<string>> listEnrolledStudents(const string& courseCode) {
    vector<vector<string>> result;
    vector<vector<string>> enrollments = readTXT(ENROLLMENTS_FILE);

    for (size_t i = 0; i < enrollments.size(); i++) {
        if (enrollments[i].size() <= ECOL_STATUS) continue;
        if (enrollments[i][ECOL_COURSE] == courseCode && enrollments[i][ECOL_STATUS] == "enrolled") {
            result.push_back(enrollments[i]);
        }
    }
    return result;
}

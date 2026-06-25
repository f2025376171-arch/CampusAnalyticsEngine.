#ifndef GRADES_H
#define GRADES_H

#include <vector>
#include <string>
using namespace std;

// grades.txt column indices
// columns: roll, course_code, semester, total, letter, gpa_points
const int GRCOL_ROLL = 0;
const int GRCOL_COURSE = 1;
const int GRCOL_SEMESTER = 2;
const int GRCOL_TOTAL = 3;
const int GRCOL_LETTER = 4;
const int GRCOL_GPA = 5;

const string GRADES_FILE = "data/grades.txt";

struct Stats {
    double highest;
    double lowest;
    double mean;
    double median;
};

// Finds and excludes the two lowest values among up to 5 quiz marks using
// a manual loop (no sort). Returns the average of the remaining values.
// If n < 3, simply averages whatever values are present (edge case).
double bestThreeOfFive(double marks[], int n);

// Applies: quizPct*0.10 + asgnPct*0.10 + midPct*0.30 + finalPct*0.50
// All four inputs must already be percentages (0-100). Returns total out of 100.
double computeWeightedTotal(double quizPct, double asgnPct, double midPct, double finalPct);

// Maps total -> letter grade: >=85 A, >=80 B+, >=70 B, >=65 C+, >=60 C, >=50 D, else F.
string getLetterGrade(double total);

// Returns the GPA points for a letter grade (A=4.0 ... F=0.0).
double letterToGpaPoints(const string& letter);

// Accepts up to 5 quiz marks (each out of 100, uses bestThreeOfFive),
// an assignment array (each out of 100), mid (out of 40), final_ (out of 60).
// Validates ranges, computes total + letter, writes/updates grades.txt.
bool enterMarks(const string& roll, const string& courseCode, const string& semester,
                 double quiz[], int nQuiz, double asgn[], int nAsgn,
                 double mid, double final_);

// Credit-weighted average of GPA points across all courses for the student
// in the given semester. Manual loop, no algorithm library.
double computeGPA(const string& roll, const string& semester);

// Returns {highest, lowest, mean, median} of totals for a course+semester.
Stats computeClassStats(const string& courseCode, const string& semester);

// If the student's attendance % in courseCode is below 75, overrides their
// stored letter grade for that course to F regardless of marks. Returns
// the (possibly overridden) letter grade.
string applyAttendancePenalty(const string& roll, const string& courseCode);

#endif

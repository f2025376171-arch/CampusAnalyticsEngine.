#include "grades.h"
#include "attendance.h"
#include "course_ops.h"
#include "filehandler.h"
#include <iostream>
using namespace std;

double bestThreeOfFive(double marks[], int n) {
    if (n <= 0) return 0.0;
    if (n < 3) {
        // edge case: average whatever is present, nothing to exclude
        double sum = 0.0;
        for (int i = 0; i < n; i++) sum += marks[i];
        return sum / (double)n;
    }

    // copy into a working array so we don't disturb the caller's data
    double work[5];
    for (int i = 0; i < n; i++) work[i] = marks[i];

    // find and "remove" the two lowest values (mark them used) using loops
    bool excluded[5] = {false, false, false, false, false};

    for (int round = 0; round < 2; round++) {
        int lowestIdx = -1;
        for (int i = 0; i < n; i++) {
            if (excluded[i]) continue;
            if (lowestIdx == -1 || work[i] < work[lowestIdx]) {
                lowestIdx = i;
            }
        }
        if (lowestIdx != -1) excluded[lowestIdx] = true;
    }

    double sum = 0.0;
    int count = 0;
    for (int i = 0; i < n; i++) {
        if (!excluded[i]) {
            sum += work[i];
            count++;
        }
    }
    if (count == 0) return 0.0;
    return sum / (double)count;
}

double computeWeightedTotal(double quizPct, double asgnPct, double midPct, double finalPct) {
    return quizPct * 0.10 + asgnPct * 0.10 + midPct * 0.30 + finalPct * 0.50;
}

string getLetterGrade(double total) {
    if (total >= 85) return "A";
    if (total >= 80) return "B+";
    if (total >= 70) return "B";
    if (total >= 65) return "C+";
    if (total >= 60) return "C";
    if (total >= 50) return "D";
    return "F";
}

double letterToGpaPoints(const string& letter) {
    if (letter == "A") return 4.0;
    if (letter == "B+") return 3.5;
    if (letter == "B") return 3.0;
    if (letter == "C+") return 2.5;
    if (letter == "C") return 2.0;
    if (letter == "D") return 1.0;
    return 0.0; // F
}

bool enterMarks(const string& roll, const string& courseCode, const string& semester,
                 double quiz[], int nQuiz, double asgn[], int nAsgn,
                 double mid, double final_) {
    // validate ranges
    for (int i = 0; i < nQuiz; i++) {
        if (quiz[i] < 0 || quiz[i] > 100) {
            cout << "Invalid quiz mark at index " << i << endl;
            return false;
        }
    }
    for (int i = 0; i < nAsgn; i++) {
        if (asgn[i] < 0 || asgn[i] > 100) {
            cout << "Invalid assignment mark at index " << i << endl;
            return false;
        }
    }
    if (mid < 0 || mid > 40) {
        cout << "Invalid mid marks (must be 0-40)." << endl;
        return false;
    }
    if (final_ < 0 || final_ > 60) {
        cout << "Invalid final marks (must be 0-60)." << endl;
        return false;
    }

    double quizAvgPct = bestThreeOfFive(quiz, nQuiz); // already a percentage 0-100

    double asgnSum = 0.0;
    for (int i = 0; i < nAsgn; i++) asgnSum += asgn[i];
    double asgnAvgPct = (nAsgn > 0) ? (asgnSum / (double)nAsgn) : 0.0;

    double midPct = (mid / 40.0) * 100.0;
    double finalPct = (final_ / 60.0) * 100.0;

    double total = computeWeightedTotal(quizAvgPct, asgnAvgPct, midPct, finalPct);
    string letter = getLetterGrade(total);
    double gpaPoints = letterToGpaPoints(letter);

    // build new row
    char totalBuf[16], gpaBuf[16];
    snprintf(totalBuf, sizeof(totalBuf), "%.2f", total);
    snprintf(gpaBuf, sizeof(gpaBuf), "%.2f", gpaPoints);

    vector<string> newRow;
    newRow.push_back(roll);
    newRow.push_back(courseCode);
    newRow.push_back(semester);
    newRow.push_back(string(totalBuf));
    newRow.push_back(letter);
    newRow.push_back(string(gpaBuf));

    // update existing row for this roll+course+semester, or append new one
    vector<vector<string>> all = readTXT(GRADES_FILE);
    vector<string> header = readHeader(GRADES_FILE);
    bool found = false;

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= GRCOL_SEMESTER) continue;
        if (all[i][GRCOL_ROLL] == roll && all[i][GRCOL_COURSE] == courseCode
            && all[i][GRCOL_SEMESTER] == semester) {
            all[i] = newRow;
            found = true;
            break;
        }
    }

    if (found) {
        writeTXT(GRADES_FILE, header, all);
    } else {
        appendTXT(GRADES_FILE, newRow);
    }

    return true;
}

double computeGPA(const string& roll, const string& semester) {
    vector<vector<string>> grades = readTXT(GRADES_FILE);
    vector<vector<string>> courses = readTXT(COURSES_FILE);

    double weightedSum = 0.0;
    double totalCredits = 0.0;

    for (size_t i = 0; i < grades.size(); i++) {
        if (grades[i].size() <= GRCOL_GPA) continue;
        if (grades[i][GRCOL_ROLL] != roll || grades[i][GRCOL_SEMESTER] != semester) continue;

        string code = grades[i][GRCOL_COURSE];
        double gpaPoints = atof(grades[i][GRCOL_GPA].c_str());

        // nested loop: find course credit hours
        for (size_t j = 0; j < courses.size(); j++) {
            if (courses[j].size() <= CCOL_CREDITS) continue;
            if (courses[j][CCOL_CODE] == code) {
                double credits = atof(courses[j][CCOL_CREDITS].c_str());
                weightedSum += gpaPoints * credits;
                totalCredits += credits;
                break;
            }
        }
    }

    if (totalCredits == 0.0) return 0.0;
    return weightedSum / totalCredits;
}

Stats computeClassStats(const string& courseCode, const string& semester) {
    vector<vector<string>> grades = readTXT(GRADES_FILE);
    double totals[1000];
    int count = 0;

    for (size_t i = 0; i < grades.size() && count < 1000; i++) {
        if (grades[i].size() <= GRCOL_TOTAL) continue;
        if (grades[i][GRCOL_COURSE] != courseCode || grades[i][GRCOL_SEMESTER] != semester) continue;
        totals[count] = atof(grades[i][GRCOL_TOTAL].c_str());
        count++;
    }

    Stats stats = {0.0, 0.0, 0.0, 0.0};
    if (count == 0) return stats;

    double sum = 0.0;
    double highest = totals[0];
    double lowest = totals[0];

    for (int i = 0; i < count; i++) {
        sum += totals[i];
        if (totals[i] > highest) highest = totals[i];
        if (totals[i] < lowest) lowest = totals[i];
    }

    // manual sort (selection sort) for median, since STL sort is forbidden
    double sorted[1000];
    for (int i = 0; i < count; i++) sorted[i] = totals[i];
    for (int i = 0; i < count - 1; i++) {
        int minIdx = i;
        for (int j = i + 1; j < count; j++) {
            if (sorted[j] < sorted[minIdx]) minIdx = j;
        }
        double temp = sorted[i];
        sorted[i] = sorted[minIdx];
        sorted[minIdx] = temp;
    }

    double median;
    if (count % 2 == 1) {
        median = sorted[count / 2];
    } else {
        median = (sorted[count / 2 - 1] + sorted[count / 2]) / 2.0;
    }

    stats.highest = highest;
    stats.lowest = lowest;
    stats.mean = sum / (double)count;
    stats.median = median;
    return stats;
}

string applyAttendancePenalty(const string& roll, const string& courseCode) {
    double pct = getAttendancePct(roll, courseCode);

    vector<vector<string>> all = readTXT(GRADES_FILE);
    vector<string> header = readHeader(GRADES_FILE);
    string finalLetter = "";

    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].size() <= GRCOL_GPA) continue;
        if (all[i][GRCOL_ROLL] != roll || all[i][GRCOL_COURSE] != courseCode) continue;

        if (pct < 75.0) {
            all[i][GRCOL_LETTER] = "F";
            all[i][GRCOL_GPA] = "0.00";
            finalLetter = "F";
        } else {
            finalLetter = all[i][GRCOL_LETTER];
        }
        writeTXT(GRADES_FILE, header, all);
        break;
    }
    return finalLetter;
}

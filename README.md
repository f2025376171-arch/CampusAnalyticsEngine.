# Campus Analytics Engine

A multi-file, menu-driven C++ console system for managing a fictional university
campus: students, course enrollments, attendance, grades, and fee transactions.
Built for the BS AI Programming Fundamentals project — **pure C++, no OOP, no
STL algorithms**.

## Features

- Student records: add, search (by roll / by name / live "search-as-you-type"),
  update, soft-delete, list active students
- Course enrollment: prerequisite checks, seat limits, 21-credit-hour cap
- Attendance: mark P/A/L per session, % calculation, shortage list (<75%),
  undo-last-session
- Grades: best-3-of-5 quizzes, weighted total, letter grade, GPA, class stats,
  attendance-based grade override
- Fees: payments, manual date-arithmetic late fines (2%/week, no `<ctime>`),
  receipts, defaulter list
- Reports: merit list, attendance/fee defaulters, semester result sheet,
  department summary, export-to-file

## File Structure

```
CampusAnalyticsEngine/
├── main.cpp                 # 3-level nested menu, entry point
├── filehandler.h/.cpp       # all txt read/write (M1)
├── student_ops.h/.cpp       # student CRUD (M2)
├── course_ops.h/.cpp        # enrollment logic (M3)
├── attendance.h/.cpp        # attendance tracking (M4)
├── grades.h/.cpp            # grading & GPA (M5)
├── fee_tracker.h/.cpp       # fees & fines (M6)
├── reports.h/.cpp           # consolidated reports (M7)
└── data/
    ├── students.txt
    ├── courses.txt
    ├── enrollments.txt
    ├── attendance_log.txt
    └── fees.txt
```

> **Note on `data/grades.txt`:** the brief lists 5 data files, but M5/M3's spec
> requires a persistent place to store entered marks and to check prerequisite
> grades. I added `data/grades.txt` (roll, course_code, semester, total,
> letter, gpa_points) to make those features actually work end-to-end. Flag
> this to your instructor — if they want exactly 5 files, the simplest fix is
> folding these same six columns into `enrollments.txt` instead.

## Build & Run

```bash
g++ -std=c++11 -Wall -o campus_engine main.cpp filehandler.cpp student_ops.cpp \
    course_ops.cpp attendance.cpp grades.cpp fee_tracker.cpp reports.cpp
./campus_engine
```

Run it from the project root so the `data/` paths resolve correctly.

## Sample Data

`data/` ships pre-populated with 10 students across 3 departments (AI/SE/CS),
8 courses (with a prerequisite chain: CS101→CS102, AI201→AI202, MT101→MT102),
and enrollments/attendance/fees spanning **two semesters** (Fall2025 and
Spring2026) so GPA, credit-load, and defaulter logic all have real data to
chew on immediately.

## Constraints Honored

- No `<algorithm>`, `<map>`/`<unordered_map>`/`<set>`, `class`, or `<ctime>`
- All sorting done manually (selection sort, bubble sort)
- Date arithmetic done manually with a month-length lookup table
- Cross-file function calls throughout (see dependency chain in spec)

## ⚠️ Before You Submit

Per the AI Use Policy in the brief: **you must be able to explain and trace
every function during viva.** I generated the full first draft of this code
for you, but that means the burden is on you now to actually read every file,
trace `enrollStudent`, `bestThreeOfFive`, `daysBetween`, and the menu flow by
hand, and be ready to modify any function live. Also:

- Commit **per completed module** (not one giant commit) — the grading rubric
  explicitly fails single-dump commits.
- Write descriptive commit messages (not "update"/"fix").
- The grades.txt addition above is a judgment call — confirm it's fine with
  your instructor before viva.

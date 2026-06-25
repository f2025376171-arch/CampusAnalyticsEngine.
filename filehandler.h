#ifndef FILEHANDLER_H
#define FILEHANDLER_H

#include <vector>
#include <string>
using namespace std;

// Parses one raw line of a txt file into fields, handling quoted fields
// (so commas inside quotes don't split). Uses a manual character loop.
vector<string> splitLine(const string& line);

// Builds one CSV-style line from fields, wrapping any field that itself
// contains a comma in double quotes.
string joinFields(const vector<string>& fields);

// Opens file, skips header row, parses every remaining line into a
// vector<string> using a character loop (no getline+stringstream split).
// Returns an empty vector<vector<string>> if the file cannot be opened.
vector<vector<string>> readTXT(const string& filename);

// Reads just the header row of a txt file (first line). Empty if missing.
vector<string> readHeader(const string& filename);

// Opens file for overwrite, writes the header row, then every row in
// 'rows'. Each field separated by a comma; fields with commas are quoted.
void writeTXT(const string& filename, const vector<string>& header,
              const vector<vector<string>>& rows);

// Appends a single row to the existing file without loading it fully
// into memory (opens in append mode only).
void appendTXT(const string& filename, const vector<string>& row);

// Linear search through file rows; returns matching row or empty vector.
vector<string> findRow(const string& filename, int colIndex, const string& value);

// Returns true if any row has 'value' at colIndex.
bool rowExists(const string& filename, int colIndex, const string& value);

#endif

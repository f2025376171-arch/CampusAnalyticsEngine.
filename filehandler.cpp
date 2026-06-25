#include "filehandler.h"
#include <fstream>
#include <iostream>
using namespace std;

vector<string> splitLine(const string& line) {
    vector<string> fields;
    string current = "";
    bool insideQuotes = false;

    for (size_t i = 0; i < line.length(); i++) {
        char c = line[i];

        if (c == '"') {
            insideQuotes = !insideQuotes;
            continue; // do not store the quote character itself
        }

        if (c == ',' && !insideQuotes) {
            fields.push_back(current);
            current = "";
        } else {
            current += c;
        }
    }
    fields.push_back(current); // last field after final comma
    return fields;
}

string joinFields(const vector<string>& fields) {
    string line = "";
    for (size_t i = 0; i < fields.size(); i++) {
        string field = fields[i];

        // check if field contains a comma -> needs quoting
        bool hasComma = false;
        for (size_t j = 0; j < field.length(); j++) {
            if (field[j] == ',') {
                hasComma = true;
                break;
            }
        }

        if (hasComma) {
            line += "\"" + field + "\"";
        } else {
            line += field;
        }

        if (i != fields.size() - 1) {
            line += ",";
        }
    }
    return line;
}

vector<vector<string>> readTXT(const string& filename) {
    vector<vector<string>> rows;
    ifstream file(filename.c_str());

    if (!file.is_open()) {
        cout << "[filehandler] Could not open file: " << filename << endl;
        return rows;
    }

    string line;
    bool isHeader = true;

    while (getline(file, line)) {
        if (line.length() == 0) continue; // skip blank lines

        if (isHeader) {
            isHeader = false;
            continue; // skip header row
        }
        rows.push_back(splitLine(line));
    }

    file.close();
    return rows;
}

vector<string> readHeader(const string& filename) {
    ifstream file(filename.c_str());
    vector<string> header;
    if (!file.is_open()) return header;

    string line;
    if (getline(file, line)) {
        header = splitLine(line);
    }
    file.close();
    return header;
}

void writeTXT(const string& filename, const vector<string>& header,
              const vector<vector<string>>& rows) {
    ofstream file(filename.c_str(), ios::trunc); // overwrite
    if (!file.is_open()) {
        cout << "[filehandler] Could not write file: " << filename << endl;
        return;
    }

    file << joinFields(header) << "\n";

    for (size_t i = 0; i < rows.size(); i++) {
        file << joinFields(rows[i]) << "\n";
    }

    file.close();
}

void appendTXT(const string& filename, const vector<string>& row) {
    ofstream file(filename.c_str(), ios::app); // append only, no full load
    if (!file.is_open()) {
        cout << "[filehandler] Could not append to file: " << filename << endl;
        return;
    }
    file << joinFields(row) << "\n";
    file.close();
}

vector<string> findRow(const string& filename, int colIndex, const string& value) {
    ifstream file(filename.c_str());
    vector<string> empty;
    if (!file.is_open()) return empty;

    string line;
    bool isHeader = true;

    while (getline(file, line)) {
        if (line.length() == 0) continue;
        if (isHeader) { isHeader = false; continue; }

        vector<string> fields = splitLine(line);
        if (colIndex >= 0 && colIndex < (int)fields.size()) {
            if (fields[colIndex] == value) {
                file.close();
                return fields;
            }
        }
    }
    file.close();
    return empty;
}

bool rowExists(const string& filename, int colIndex, const string& value) {
    vector<string> result = findRow(filename, colIndex, value);
    return result.size() > 0;
}

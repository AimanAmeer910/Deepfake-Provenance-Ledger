
#ifndef FILESTORAGE_H
#define FILESTORAGE_H

#include <windows.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <cctype>

#include "MediaRecord.h"

using namespace std;

class FileStorage {

private:

    const string folderName = "data";
    const string fileName = "data/ledger.txt";

    // Convert normal text into hexadecimal.
    string encode(const string& input) {

        stringstream ss;

        ss << hex << setfill('0');

        for (unsigned char c : input) {
            ss << setw(2) << static_cast<int>(c);
        }

        return ss.str();
    }

    // Convert hexadecimal back into normal text.
    bool decode(const string& input, string& output) {

        if (input.size() % 2 != 0)
            return false;

        output.clear();

        for (size_t i = 0; i < input.size(); i += 2) {

            int value = 0;

            string byte = input.substr(i, 2);

            for (char c : byte) {
                if (!isxdigit(static_cast<unsigned char>(c)))
                    return false;
            }

            stringstream ss;

            ss << hex << byte;

            ss >> value;

            output += static_cast<char>(value);
        }

        return true;
    }

    vector<string> splitLine(const string& line) {

        vector<string> fields;

        string field;

        stringstream ss(line);

        while (getline(ss, field, '|')) {
            fields.push_back(field);
        }

        // Preserve an empty final field.
        if (!line.empty() && line.back() == '|')
            fields.push_back("");

        return fields;
    }

    bool parseRecord(
        const string& line,
        bool encoded,
        MediaRecord& record
    ) {

        vector<string> fields = splitLine(line);

        if (fields.size() != 8)
            return false;

        if (encoded) {

            vector<string> decoded(8);

            for (int i = 0; i < 8; i++) {

                if (!decode(fields[i], decoded[i]))
                    return false;
            }

            fields = decoded;
        }

        record = MediaRecord(
            fields[0],
            fields[1],
            fields[2],
            fields[3],
            fields[4],
            fields[5],
            fields[6],
            fields[7]
        );

        return true;
    }

public:

    // Save all records in the new encoded format.
    bool saveRecords(const vector<MediaRecord>& records) {

        CreateDirectoryA(folderName.c_str(), NULL);

        ofstream file(fileName, ios::out | ios::trunc);

        if (!file.is_open())
            return false;

        // Format marker.
        file << "DPL2\n";

        for (const auto& record : records) {

            file
                << encode(record.getMediaId()) << "|"
                << encode(record.getCreator()) << "|"
                << encode(record.getMediaType()) << "|"
                << encode(record.getFileName()) << "|"
                << encode(record.getTimestamp()) << "|"
                << encode(record.getContentHash()) << "|"
                << encode(record.getParentId()) << "|"
                << encode(record.getEditDescription())
                << "\n";
        }

        file.flush();

        bool success = file.good();

        file.close();

        return success;
    }

    // Load both old plain-text and new encoded records.
    vector<MediaRecord> loadRecords() {

        vector<MediaRecord> records;

        ifstream file(fileName);

        if (!file.is_open())
            return records;

        string line;

        bool newFormat = false;

        bool firstLine = true;

        while (getline(file, line)) {

            if (firstLine) {

                firstLine = false;

                if (line == "DPL2") {

                    newFormat = true;

                    continue;
                }
            }

            if (line.empty())
                continue;

            MediaRecord record;

            if (parseRecord(line, newFormat, record)) {

                records.push_back(record);
            }
        }

        file.close();

        return records;
    }
};

#endif

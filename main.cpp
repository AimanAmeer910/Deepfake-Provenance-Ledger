#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <fstream>
#include <ctime>
#include <sstream>
#include <iterator>
#include <algorithm>
#include <cctype>
#include "include/MediaRecord.h"
#include "include/BloomFilter.h"
#include "include/MerkleDAG.h"
#include "include/Ledger.h"
#include "include/FileStorage.h"
#include "include/SHA256.h"
using namespace std;
#define DASH 1
#define REG 2
#define VERIFY 3
#define SEARCH 4
#define HISTORY 5
#define ALL 6
#define B_REGISTER 20
#define B_VERIFY 21
#define B_SEARCH 22
#define B_HISTORY 23
#define B_ALL 24
#define B_BROWSE 25
#define B_SUBMIT 26
#define B_CHECK 27
#define B_SAVE 28
#define B_VERIFY_ALL 29
HWND mainWindow = NULL;
Ledger ledger;
FileStorage storage;
vector<MediaRecord> records;
vector<HWND> pageControls;
vector<HWND> sidebarControls;
HWND creatorBox = NULL;
HWND typeBox = NULL;
HWND fileBox = NULL;
HWND parentBox = NULL;
HWND descriptionBox = NULL;
HWND idBox = NULL;
HWND searchBox = NULL;
HWND resultBox = NULL;
HFONT appFont = NULL;
int currentPage = DASH;
int nextID = 1;
int verifiedCount = 0;
int tamperedCount = 0;
COLORREF pink = RGB(190, 35, 100);
COLORREF lightPink = RGB(35, 8, 25);
COLORREF sidebarPink = RGB(55, 10, 35);
COLORREF darkPink = RGB(255, 215, 160);
COLORREF white = RGB(255, 240, 230);
COLORREF gold = RGB(245, 190, 85);
COLORREF burgundy = RGB(45, 5, 25);
COLORREF neonPink = RGB(230, 55, 145);
COLORREF cardColor = RGB(75, 12, 43);
string getValue(HWND h) {
    if (!h)
        return "";
    int length = GetWindowTextLengthA(h);
    if (length <= 0)
        return "";
    vector<char> buffer(length + 1, '\0');
    GetWindowTextA(
        h,
        buffer.data(),
        length + 1
    );
    return string(buffer.data());
}
void setValue(HWND h, const string& value) {
    if (h)
        SetWindowTextA(h, value.c_str());
}
string getTimeNow() {
    time_t now = time(0);
    tm* t = localtime(&now);
    if (!t)
        return "";
    char buffer[80] = {};
    strftime(
        buffer,
        sizeof(buffer),
        "%Y-%m-%d %H:%M:%S",
        t
    );
    return string(buffer);
}
string getFileName(const string& path) {
    size_t position = path.find_last_of("\\/");
    if (position != string::npos)
        return path.substr(position + 1);
    return path;
}
string getFileType(const string& path) {
    size_t dot = path.find_last_of('.');
    if (dot == string::npos)
        return "Unknown";
    string extension = path.substr(dot + 1);
    transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        }
    );
    if (
        extension == "jpg" ||
        extension == "jpeg" ||
        extension == "png" ||
        extension == "bmp" ||
        extension == "gif" ||
        extension == "webp"
    )
        return "Image";
    if (
        extension == "mp4" ||
        extension == "avi" ||
        extension == "mov" ||
        extension == "mkv"
    )
        return "Video";
    if (
        extension == "mp3" ||
        extension == "wav" ||
        extension == "aac" ||
        extension == "flac"
    )
        return "Audio";
    return "Other";
}
string getHash(const string& path) {
    ifstream file(path, ios::binary);
    if (!file.is_open())
        return "";
    string data(
        (istreambuf_iterator<char>(file)),
        istreambuf_iterator<char>()
    );
    file.close();
    return SHA256::hash(data);
}
string generateMediaID() {
    return "MED" + to_string(nextID);
}
bool saveData() {
    return storage.saveRecords(records);
}
void rebuildLedger() {
    ledger = Ledger();
    for (const auto& record : records) {
        ledger.registerMedia(record);
    }
}
void loadData() {
    records.clear();
    ledger = Ledger();
    vector<MediaRecord> loaded = storage.loadRecords();
    vector<bool> processed(loaded.size(), false);
    int remaining = static_cast<int>(loaded.size());
    while (remaining > 0) {
        bool progress = false;
        for (size_t i = 0; i < loaded.size(); i++) {
            if (processed[i])
                continue;
            if (ledger.registerMedia(loaded[i])) {
                records.push_back(loaded[i]);
                processed[i] = true;
                remaining--;
                progress = true;
            }
            else {
            }
        }
        if (!progress)
            break;
    }
    int maximumID = 0;
    for (const auto& record : records) {
        string id = record.getMediaId();
        if (id.size() > 3 && id.substr(0, 3) == "MED") {
            try {
                int number = stoi(id.substr(3));
                maximumID = max(maximumID, number);
            }
            catch (...) {
            }
        }
    }
    nextID = maximumID + 1;
}
string browseFile() {
    OPENFILENAMEA ofn = {};
    char name[MAX_PATH] = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = mainWindow;
    ofn.lpstrFile = name;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        "All Files\0*.*\0"
        "Images\0*.jpg;*.png;*.jpeg;*.bmp;*.gif\0"
        "Videos\0*.mp4;*.avi;*.mov;*.mkv\0"
        "Audio\0*.mp3;*.wav;*.aac;*.flac\0";
    ofn.Flags =
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST;
    if (GetOpenFileNameA(&ofn))
        return string(name);
    return "";
}
HWND addControl(
    const char* type,
    const char* text,
    int x,
    int y,
    int w,
    int h,
    int id,
    DWORD style,
    bool permanent = false
) {
    HWND control = CreateWindowExA(
        0,
        type,
        text,
        WS_CHILD | WS_VISIBLE | style,
        x, y, w, h,
        mainWindow,
        (HMENU)(INT_PTR)id,
        GetModuleHandle(NULL),
        NULL
    );
    if (control) {
        SendMessageA(
            control,
            WM_SETFONT,
            (WPARAM)appFont,
            TRUE
        );
        if (permanent)
            sidebarControls.push_back(control);
        else
            pageControls.push_back(control);
    }
    return control;
}
void label(string text, int x, int y, int w = 600) {
    addControl(
        "STATIC",
        text.c_str(),
        x, y, w, 28,
        0,
        SS_LEFT
    );
}
HWND edit(int x, int y, int w, int id) {
    return addControl(
        "EDIT",
        "",
        x, y, w, 32,
        id,
        WS_BORDER | ES_AUTOHSCROLL
    );
}
void button(string text, int x, int y, int w, int id) {
    addControl(
        "BUTTON",
        text.c_str(),
        x, y, w, 42,
        id,
        BS_OWNERDRAW
    );
}
void outputBox(int x, int y, int w, int h) {
    resultBox = addControl(
        "EDIT",
        "",
        x, y, w, h,
        90,
        WS_BORDER |
        ES_MULTILINE |
        ES_AUTOVSCROLL |
        ES_READONLY |
        WS_VSCROLL
    );
}
void showResult(const string& text) {
    if (resultBox)
        setValue(resultBox, text);
}
void clearPage() {
    for (HWND h : pageControls) {
        if (IsWindow(h))
            DestroyWindow(h);
    }
    pageControls.clear();
    creatorBox = NULL;
    typeBox = NULL;
    fileBox = NULL;
    parentBox = NULL;
    descriptionBox = NULL;
    idBox = NULL;
    searchBox = NULL;
    resultBox = NULL;
}
void createSidebar() {
    button("Dashboard", 25, 125, 220, DASH);
    button("Register Media", 25, 180, 220, REG);
    button("Verify Media", 25, 235, 220, VERIFY);
    button("Search Media", 25, 290, 220, SEARCH);
    button("History", 25, 345, 220, HISTORY);
    button("All Records", 25, 400, 220, ALL);
    for (int i = 0; i < 6 && !pageControls.empty(); i++) {
        sidebarControls.push_back(pageControls.front());
        pageControls.erase(pageControls.begin());
    }
}
void dashboard() {
    clearPage();
    currentPage = DASH;
    label(
        "WELCOME TO DEEPFAKE PROVENANCE LEDGER",
        315, 35, 700
    );
    label(
        "Track, Register and Verify Digital Media",
        315, 75, 700
    );
    label("TOTAL RECORDS", 320, 135);
    label(to_string(records.size()), 320, 165, 180);
    label("VERIFIED FILES", 535, 135);
    label(to_string(verifiedCount), 535, 165, 180);
    label("TAMPERED FILES", 750, 135);
    label(to_string(tamperedCount), 750, 165, 180);
    label("QUICK ACTIONS", 320, 230);
    button("Register New Media", 320, 275, 230, B_REGISTER);
    button("Verify Media", 570, 275, 210, B_VERIFY);
    button("Search Records", 320, 335, 230, B_SEARCH);
    button("View History", 570, 335, 210, B_HISTORY);
    button("View All Records", 320, 395, 460, B_ALL);
    button("Save Records", 320, 455, 460, B_SAVE);
    label("RECENT ACTIVITY", 320, 530);
    string recent = "";
    int start = static_cast<int>(records.size()) - 3;
    if (start < 0)
        start = 0;
    for (
        int i = static_cast<int>(records.size()) - 1;
        i >= start;
        i--
    ) {
        recent += records[i].getMediaId();
        recent += "   |   ";
        recent += records[i].getFileName();
        recent += "\r\n";
    }
    if (recent.empty())
        recent = "No records registered yet.";
    outputBox(320, 565, 650, 100);
    showResult(recent);
}
void registerPage() {
    clearPage();
    currentPage = REG;
    label("REGISTER NEW MEDIA", 315, 40);
    label("Creator Name", 315, 95);
    creatorBox = edit(315, 120, 400, 101);
    label("Media Type (Automatically Detected)", 315, 165);
    typeBox = addControl(
        "EDIT",
        "",
        315, 190, 400, 32,
        102,
        WS_BORDER | ES_AUTOHSCROLL | ES_READONLY
    );
    label("Select Media File", 315, 235);
    fileBox = edit(315, 260, 300, 103);
    button("Browse", 625, 260, 90, B_BROWSE);
    label("Parent Media ID (optional)", 315, 305);
    parentBox = edit(315, 330, 400, 104);
    label("Edit Description", 315, 375);
    descriptionBox = edit(315, 400, 400, 105);
    button("Register Media", 315, 455, 400, B_SUBMIT);
    outputBox(315, 515, 600, 100);
}
void verifyPage() {
    clearPage();
    currentPage = VERIFY;
    label("VERIFY MEDIA INTEGRITY", 315, 45);
    label("Media ID", 315, 115);
    idBox = edit(315, 145, 400, 101);
    label("Select Original Media File", 315, 195);
    fileBox = edit(315, 225, 300, 102);
    button("Browse", 625, 225, 90, B_BROWSE);
    button("Verify Now", 315, 285, 400, B_CHECK);
    outputBox(315, 350, 600, 130);
}
void searchPage() {
    clearPage();
    currentPage = SEARCH;
    label("SEARCH MEDIA RECORD", 315, 45);
    label(
        "Enter Media ID or SHA-256 Fingerprint",
        315, 120
    );
    searchBox = edit(315, 150, 400, 101);
    button("Search Record", 315, 205, 400, B_CHECK);
    outputBox(315, 275, 600, 200);
}
void historyPage() {
    clearPage();
    currentPage = HISTORY;
    label("PROVENANCE HISTORY", 315, 45);
    label("Enter Media ID", 315, 120);
    idBox = edit(315, 150, 400, 101);
    button("View History", 315, 205, 400, B_CHECK);
    outputBox(315, 275, 600, 230);
}
void allPage() {
    clearPage();
    currentPage = ALL;
    label("ALL REGISTERED RECORDS", 315, 35);
    button("Verify All Records", 315, 75, 300, B_VERIFY_ALL);
    outputBox(315, 130, 650, 480);
    string result = "";
    for (const auto& r : records) {
        result += "Media ID: " + r.getMediaId() + "\r\n";
        result += "Creator: " + r.getCreator() + "\r\n";
        result += "Type: " + r.getMediaType() + "\r\n";
        result += "File: " + r.getFileName() + "\r\n";
        result += "Timestamp: " + r.getTimestamp() + "\r\n";
        result += "SHA-256: " + r.getContentHash() + "\r\n";
        result += "Parent: " + r.getParentId() + "\r\n";
        result += "Merkle Node Hash: ";
        result += ledger.getNodeHash(r.getMediaId());
        result += "\r\n------------------------------------\r\n";
    }
    if (result.empty())
        result = "No media records found.";
    showResult(result);
}
void showPage(int page) {
    switch (page) {
        case DASH:
            dashboard();
            break;
        case REG:
            registerPage();
            break;
        case VERIFY:
            verifyPage();
            break;
        case SEARCH:
            searchPage();
            break;
        case HISTORY:
            historyPage();
            break;
        case ALL:
            allPage();
            break;
    }
    InvalidateRect(mainWindow, NULL, TRUE);
}
void registerNow() {
    string creator = getValue(creatorBox);
    string path = getValue(fileBox);
    string parent = getValue(parentBox);
    string description = getValue(descriptionBox);
    if (creator.empty() || path.empty()) {
        showResult(
            "Please enter Creator Name and select a media file."
        );
        return;
    }
    ifstream test(path, ios::binary);
    if (!test.is_open()) {
        showResult("Cannot open selected media file.");
        return;
    }
    test.close();
    string hash = getHash(path);
    if (hash.empty()) {
        showResult("Could not generate SHA-256 fingerprint.");
        return;
    }
    string type = getFileType(path);
    string id = generateMediaID();
    string timestamp = getTimeNow();
    MediaRecord record(
        id,
        creator,
        type,
        getFileName(path),
        timestamp,
        hash,
        parent,
        description
    );
    if (!ledger.registerMedia(record)) {
        showResult(
            "REGISTRATION FAILED!\r\n\r\n"
            "Possible reasons:\r\n"
            "1. Duplicate Media ID.\r\n"
            "2. Duplicate fingerprint.\r\n"
            "3. Parent ID does not exist."
        );
        return;
    }
    records.push_back(record);
    if (!saveData()) {
        records.pop_back();
        rebuildLedger();
        showResult(
            "SAVE FAILED!\r\n"
            "Record was removed from the current session.\r\n"
            "Check the data folder and permissions."
        );
        return;
    }
    nextID++;
    showResult(
        "MEDIA REGISTERED SUCCESSFULLY!\r\n\r\n"
        "Media ID: " + id +
        "\r\nCreator: " + creator +
        "\r\nMedia Type: " + type +
        "\r\nFile Name: " + getFileName(path) +
        "\r\nTimestamp: " + timestamp +
        "\r\nSHA-256: " + hash +
        "\r\nMerkle Node Hash: " + ledger.getNodeHash(id) +
        "\r\n\r\nData saved successfully."
    );
}
void verifyNow() {
    string id = getValue(idBox);
    string path = getValue(fileBox);
    if (id.empty() || path.empty()) {
        showResult("Enter Media ID and select a file.");
        return;
    }
    const MediaRecord* record = nullptr;
    for (const auto& r : records) {
        if (r.getMediaId() == id) {
            record = &r;
            break;
        }
    }
    if (!record) {
        showResult("Media ID not found.");
        return;
    }
    string hash = getHash(path);
    if (hash.empty()) {
        showResult("Cannot read selected file.");
        return;
    }
    bool fileMatches =
        record->getContentHash() == hash;
    bool dagValid =
        ledger.verifyMedia(id, hash);
    if (fileMatches && dagValid) {
        verifiedCount++;
        showResult(
            "VERIFICATION SUCCESSFUL!\r\n\r\n"
            "File fingerprint matches.\r\n"
            "Merkle DAG verification passed.\r\n"
            "Media ID: " + id +
            "\r\nNode Hash: " + ledger.getNodeHash(id)
        );
    }
    else {
        tamperedCount++;
        showResult(
            "WARNING: VERIFICATION FAILED!\r\n\r\n"
            "File fingerprint mismatch or DAG integrity failure."
        );
    }
}
void verifyAllRecordsNow() {
    if (records.empty()) {
        showResult("There are no records to verify.");
        return;
    }
    bool valid = ledger.verifyAllRecords();
    if (valid) {
        showResult(
            "ALL RECORDS VERIFIED!\r\n\r\n"
            "All stored Merkle DAG node hashes are valid."
        );
    }
    else {
        showResult(
            "INTEGRITY WARNING!\r\n\r\n"
            "At least one Merkle DAG record failed verification."
        );
    }
}
void searchNow() {
    string key = getValue(searchBox);
    if (key.empty()) {
        showResult(
            "Enter a Media ID or SHA-256 fingerprint."
        );
        return;
    }
    const MediaRecord* found = nullptr;
    if (ledger.searchMedia(key)) {
        for (const auto& r : records) {
            if (r.getMediaId() == key) {
                found = &r;
                break;
            }
        }
    }
    else if (ledger.fingerprintExists(key)) {
        for (const auto& r : records) {
            if (r.getContentHash() == key) {
                found = &r;
                break;
            }
        }
    }
    if (!found) {
        showResult("No matching record found.");
        return;
    }
    showResult(
        "RECORD FOUND!\r\n\r\n"
        "Media ID: " + found->getMediaId() +
        "\r\nCreator: " + found->getCreator() +
        "\r\nType: " + found->getMediaType() +
        "\r\nFile: " + found->getFileName() +
        "\r\nTimestamp: " + found->getTimestamp() +
        "\r\nFingerprint: " + found->getContentHash() +
        "\r\nParent: " + found->getParentId() +
        "\r\nMerkle Node Hash: " +
        ledger.getNodeHash(found->getMediaId())
    );
}
void historyNow() {
    string id = getValue(idBox);
    if (id.empty()) {
        showResult("Please enter a Media ID.");
        return;
    }
    vector<MediaRecord> history =
        ledger.viewHistory(id);
    if (history.empty()) {
        showResult("No provenance history found.");
        return;
    }
    string result = "PROVENANCE HISTORY\r\n\r\n";
    for (const auto& r : history) {
        result += "Media ID: " + r.getMediaId();
        result += "\r\nCreator: " + r.getCreator();
        result += "\r\nFile: " + r.getFileName();
        result += "\r\nType: " + r.getMediaType();
        result += "\r\nTimestamp: " + r.getTimestamp();
        result += "\r\nEdit: " + r.getEditDescription();
        result += "\r\nSHA-256: " + r.getContentHash();
        result += "\r\nMerkle Node Hash: ";
        result += ledger.getNodeHash(r.getMediaId());
        result += "\r\n-------------------------\r\n";
    }
    showResult(result);
}
void browseCurrent() {
    string path = browseFile();
    if (path.empty())
        return;
    if (currentPage == REG || currentPage == VERIFY)
        setValue(fileBox, path);
    if (currentPage == REG && typeBox)
        setValue(typeBox, getFileType(path));
}
void paintButton(DRAWITEMSTRUCT* d) {
    HDC dc = d->hDC;
    RECT r = d->rcItem;
    bool selected =
        (static_cast<int>(d->CtlID) == currentPage);
    COLORREF buttonColor =
        selected ? gold : cardColor;
    COLORREF textColor =
        selected ? burgundy : RGB(255, 225, 235);
    HBRUSH brush = CreateSolidBrush(buttonColor);
    FillRect(dc, &r, brush);
    DeleteObject(brush);
    HPEN pen = CreatePen(
        PS_SOLID,
        2,
        selected ? gold : neonPink
    );
    HPEN oldPen = (HPEN)SelectObject(dc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(
        dc,
        GetStockObject(NULL_BRUSH)
    );
    RoundRect(
        dc,
        r.left + 1,
        r.top + 1,
        r.right - 1,
        r.bottom - 1,
        15,
        15
    );
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, textColor);
    char buffer[200] = {};
    GetWindowTextA(
        d->hwndItem,
        buffer,
        sizeof(buffer)
    );
    HFONT oldFont = (HFONT)SelectObject(dc, appFont);
    DrawTextA(
        dc,
        buffer,
        -1,
        &r,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE
    );
    SelectObject(dc, oldFont);
}
void drawTechBackground(HDC dc, RECT r) {
    int width = r.right;
    int height = r.bottom;
    HBRUSH bg = CreateSolidBrush(burgundy);
    FillRect(dc, &r, bg);
    DeleteObject(bg);
    for (int x = 275; x < width; x += 4) {
        int t = (x - 275) * 100 /
            ((width - 275) ? (width - 275) : 1);
        COLORREF c = RGB(
            35 + t / 5,
            5 + t / 20,
            23 + t / 10
        );
        HBRUSH bandBrush = CreateSolidBrush(c);
        RECT band = {
            x, 0, x + 4, height
        };
        FillRect(dc, &band, bandBrush);
        DeleteObject(bandBrush);
    }
    RECT side = {0, 0, 275, height};
    HBRUSH sideBrush = CreateSolidBrush(sidebarPink);
    FillRect(dc, &side, sideBrush);
    DeleteObject(sideBrush);
    HPEN dividerPen = CreatePen(PS_SOLID, 2, gold);
    HPEN oldPen = (HPEN)SelectObject(dc, dividerPen);
    MoveToEx(dc, 274, 0, NULL);
    LineTo(dc, 274, height);
    SelectObject(dc, oldPen);
    DeleteObject(dividerPen);
    HPEN circuitPen = CreatePen(
        PS_SOLID,
        1,
        RGB(125, 30, 75)
    );
    oldPen = (HPEN)SelectObject(dc, circuitPen);
    for (int i = 0; i < 12; ++i) {
        int x = 320 + i * 65;
        int y = 120 + (i % 4) * 115;
        MoveToEx(dc, x, y, NULL);
        LineTo(dc, x + 35, y);
        LineTo(dc, x + 35, y + 35);
        LineTo(dc, x + 75, y + 35);
        Ellipse(
            dc,
            x + 70,
            y + 30,
            x + 80,
            y + 40
        );
    }
    SelectObject(dc, oldPen);
    DeleteObject(circuitPen);
    HPEN goldPen = CreatePen(PS_SOLID, 2, gold);
    oldPen = (HPEN)SelectObject(dc, goldPen);
    Ellipse(dc, 350, 350, 550, 550);
    Ellipse(dc, 370, 370, 530, 530);
    SelectObject(dc, oldPen);
    DeleteObject(goldPen);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, gold);
    HFONT oldFont = (HFONT)SelectObject(dc, appFont);
    TextOutA(dc, 25, 35, "DEEPFAKE", 8);
    TextOutA(dc, 25, 65, "PROVENANCE LEDGER", 17);
    TextOutA(dc, 25, 465, "Secure - Traceable - Trusted", 28);
    SelectObject(dc, oldFont);
}
LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT msg,
    WPARAM wp,
    LPARAM lp
) {
    switch (msg) {
        case WM_COMMAND: {
            int command = LOWORD(wp);
            switch (command) {
                case DASH:
                case REG:
                case VERIFY:
                case SEARCH:
                case HISTORY:
                case ALL:
                    showPage(command);
                    return 0;
            }
            switch (command) {
                case B_REGISTER:
                    showPage(REG);
                    return 0;
                case B_VERIFY:
                    showPage(VERIFY);
                    return 0;
                case B_SEARCH:
                    showPage(SEARCH);
                    return 0;
                case B_HISTORY:
                    showPage(HISTORY);
                    return 0;
                case B_ALL:
                    showPage(ALL);
                    return 0;
                case B_SAVE:
                    if (saveData()) {
                        MessageBoxA(
                            hwnd,
                            "Records saved successfully!",
                            "Deepfake Provenance Ledger",
                            MB_OK | MB_ICONINFORMATION
                        );
                    }
                    else {
                        MessageBoxA(
                            hwnd,
                            "Could not save records!",
                            "Storage Error",
                            MB_OK | MB_ICONERROR
                        );
                    }
                    return 0;
                case B_BROWSE:
                    browseCurrent();
                    return 0;
                case B_SUBMIT:
                    registerNow();
                    return 0;
                case B_VERIFY_ALL:
                    verifyAllRecordsNow();
                    return 0;
                case B_CHECK:
                    if (currentPage == VERIFY)
                        verifyNow();
                    else if (currentPage == SEARCH)
                        searchNow();
                    else if (currentPage == HISTORY)
                        historyNow();
                    return 0;
            }
            break;
        }
        case WM_DRAWITEM:
            paintButton((DRAWITEMSTRUCT*)lp);
            return TRUE;
        case WM_CTLCOLORSTATIC: {
            HDC dc = (HDC)wp;
            SetTextColor(dc, gold);
            SetBkMode(dc, TRANSPARENT);
            return (LRESULT)GetStockObject(NULL_BRUSH);
        }
        case WM_CTLCOLOREDIT: {
            HDC dc = (HDC)wp;
            SetTextColor(dc, RGB(255, 235, 225));
            SetBkColor(dc, cardColor);
            static HBRUSH editBrush =
                CreateSolidBrush(cardColor);
            return (LRESULT)editBrush;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT r;
            GetClientRect(hwnd, &r);
            drawTechBackground(dc, r);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            saveData();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}
int WINAPI WinMain(
    HINSTANCE hInst,
    HINSTANCE,
    LPSTR,
    int nCmdShow
) {
    appFont = CreateFontA(
        19,
        0, 0, 0,
        FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH,
        "Segoe UI"
    );
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInst;
    wc.lpszClassName = "DeepfakeLedger";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground =
        (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassA(&wc)) {
        if (appFont)
            DeleteObject(appFont);
        return 0;
    }
    mainWindow = CreateWindowA(
        "DeepfakeLedger",
        "Deepfake Provenance Ledger",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1100,
        750,
        NULL,
        NULL,
        hInst,
        NULL
    );
    if (!mainWindow) {
        if (appFont)
            DeleteObject(appFont);
        return 0;
    }
    loadData();
    ShowWindow(mainWindow, nCmdShow);
    UpdateWindow(mainWindow);
    createSidebar();
    showPage(DASH);
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (appFont)
        DeleteObject(appFont);
    return static_cast<int>(msg.wParam);
}

#include "util.h"
#include "config.h"
#include <cstdio>
#include <cstring>
#include <iostream>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

// Kisi number ko min aur max value ke beech rakhna
int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

// String ke start aur end se extra spaces remove karna
void trimWhitespace(char* str) {
    if (str == nullptr) return;

    int len = 0;
    while (str[len] != '\0') {
        len++;
    }

    int start = 0;
    while (start < len && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')) {
        start++;
    }

    int end = len;
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r' || str[end - 1] == '\n')) {
        end--;
    }

    int newLen = end - start;
    for (int i = 0; i < newLen; i++) {
        str[i] = str[start + i];
    }
    str[newLen] = '\0';
}

// Check karna ke dono strings same hain ya nahi
bool stringEquals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return false;
    return std::strcmp(a, b) == 0;
}

// Screen par heading ko center mein show karna
void printHeader(const char* title) {
    const int width = 60;

    for (int i = 0; i < width; i++) {
        std::cout << '=';
    }
    std::cout << "\n";

    int len = (int)std::strlen(title);
    int pad = (width - len) / 2;
    if (pad < 0) pad = 0;

    for (int i = 0; i < pad; i++) {
        std::cout << ' ';
    }
    std::cout << title << "\n";

    for (int i = 0; i < width; i++) {
        std::cout << '=';
    }
    std::cout << "\n";
}

// Agar terminal par game chal rahi ho to screen clear karna
void clearScreen() {
    if (isInteractiveInput()) {
        std::cout << "\033[2J\033[H";
    }
}

// Ek string ko doosri string mein copy karna
void copyString(char* dest, const char* src, int destSize) {
    if (dest == nullptr || destSize <= 0) return;

    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }

    int i = 0;
    while (i < destSize - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

// String ke capital letters ko small letters mein change karna
void toLowerCase(char* str) {
    if (str == nullptr) return;

    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'A' && str[i] <= 'Z') {
            str[i] = str[i] + ('a' - 'A');
        }
    }
}

// String se integer number read karna aur check karna ke input sahi hai
bool parseIntStrict(const char* text, int& value) {
    if (text == nullptr || text[0] == '\0') return false;

    int i = 0;
    bool negative = false;

    // Agar number ke start mein minus ho
    if (text[0] == '-') {
        negative = true;
        i = 1;
    }

    int digits = 0;
    long result = 0;

    // String ke har character ko check karna
    for (; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9') return false;

        result = result * 10 + (text[i] - '0');
        digits++;

        // Bohat zyada digits hon to input accept nahi karna
        if (digits > 9) return false;
    }

    if (digits == 0) return false;

    value = (int)(negative ? -result : result);
    return true;
}

// KEY: VALUE wali line ko alag key aur value mein divide karna
bool splitKeyValue(const char* line, char* key, int keySize, char* value, int valueSize) {
    if (line == nullptr || key == nullptr || value == nullptr) return false;

    int colonIdx = -1;

    // Line mein colon dhoondna
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ':') {
            colonIdx = i;
            break;
        }
    }

    if (colonIdx == -1) return false;

    int keyLen = colonIdx;
    if (keyLen >= keySize) keyLen = keySize - 1;

    // Colon se pehle wala part key mein copy karna
    for (int i = 0; i < keyLen; i++) {
        key[i] = line[i];
    }
    key[keyLen] = '\0';
    trimWhitespace(key);

    // Colon ke baad wala part value mein copy karna
    copyString(value, line + colonIdx + 1, valueSize);
    trimWhitespace(value);

    return true;
}

// Yes ya No wali input ko true ya false mein change karna
bool parseYesNo(const char* text, bool& value) {
    char word[MAX_NAME_LEN];

    copyString(word, text, MAX_NAME_LEN);
    trimWhitespace(word);
    toLowerCase(word);

    // Agar input yes, true ya 1 ho
    if (stringEquals(word, "yes") || stringEquals(word, "true") || stringEquals(word, "1")) {
        value = true;
        return true;
    }

    // Agar input no, false ya 0 ho
    if (stringEquals(word, "no") || stringEquals(word, "false") || stringEquals(word, "0")) {
        value = false;
        return true;
    }

    return false;
}

// User se ek line input lena
bool readInputLine(char* buffer, int bufferSize) {
    if (buffer == nullptr || bufferSize <= 1) return false;

    buffer[0] = '\0';
    std::cin.getline(buffer, bufferSize);

    if (std::cin.bad()) return false;
    if (std::cin.eof() && std::cin.gcount() == 0) return false;

    // Agar input buffer se bara ho to extra input hata dena
    if (std::cin.fail() && !std::cin.eof()) {
        std::cin.clear();
        std::cin.ignore(100000, '\n');
    }

    trimWhitespace(buffer);
    return true;
}

// Check karna ke input terminal se aa rahi hai ya nahi
bool isInteractiveInput() {
#ifdef _WIN32
    return _isatty(0) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}
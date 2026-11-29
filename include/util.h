#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();

// Extra helpers used by the other modules
void copyString(char* dest, const char* src, int destSize);   // safe copy, always '\0' terminated
void toLowerCase(char* str);
bool parseIntStrict(const char* text, int& value);            // digits only (optional leading '-'), no overflow
bool splitKeyValue(const char* line, char* key, int keySize, char* value, int valueSize);   // "KEY: VALUE"
bool parseYesNo(const char* text, bool& value);               // YES/NO/TRUE/FALSE/1/0 (any case)
bool readInputLine(char* buffer, int bufferSize);             // false at end of input (EOF)
bool isInteractiveInput();                                    // true when typing in a real terminal

#endif // UTIL_H

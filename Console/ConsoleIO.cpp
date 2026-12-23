#include "ConsoleIO.h"

#include <iostream>
#include <string>

namespace console {

namespace {

HANDLE cancel_event = nullptr;
constexpr size_t kMaximumLineLength = 4096;

std::string Trim(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string ToUtf8(const std::wstring& value) {
    if (value.empty()) {
        return {};
    }
    const int required = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()),
        nullptr, 0, nullptr, nullptr);
    if (required <= 0) {
        return {};
    }
    std::string output(static_cast<size_t>(required), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()),
        output.data(), required, nullptr, nullptr);
    return output;
}

bool Cancelled() {
    return cancel_event != nullptr && WaitForSingleObject(cancel_event, 0) == WAIT_OBJECT_0;
}

void Echo(HANDLE output, const wchar_t* text, DWORD length) {
    DWORD written = 0;
    WriteConsoleW(output, text, length, &written, nullptr);
}

// Interactive console: read key events so a revoked session can interrupt a half-typed line.
Line ReadInteractive(HANDLE input, bool masked) {
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    std::wstring buffer;
    for (;;) {
        HANDLE handles[2] = { input, cancel_event };
        const DWORD count = cancel_event != nullptr ? 2u : 1u;
        const DWORD wait = WaitForMultipleObjects(count, handles, FALSE, INFINITE);
        if (wait == WAIT_OBJECT_0 + 1) {
            std::cout << '\n';
            return { ReadStatus::Cancelled, {} };
        }
        if (wait != WAIT_OBJECT_0) {
            return { ReadStatus::EndOfInput, {} };
        }
        INPUT_RECORD record{};
        DWORD read = 0;
        if (!ReadConsoleInputW(input, &record, 1, &read)) {
            return { ReadStatus::EndOfInput, {} };
        }
        if (read == 0 || record.EventType != KEY_EVENT) {
            continue;
        }
        const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
        // Characters normally arrive on key-down. Alt+numpad entry and some IME/paste input
        // deliver the character on the Alt (VK_MENU) key-up instead.
        const bool alt_composed = !key.bKeyDown && key.wVirtualKeyCode == VK_MENU && key.uChar.UnicodeChar != 0;
        if (!key.bKeyDown && !alt_composed) {
            continue;
        }
        const wchar_t character = key.uChar.UnicodeChar;
        if (key.wVirtualKeyCode == VK_RETURN || character == L'\r') {
            Echo(output, L"\r\n", 2);
            return { ReadStatus::Ok, masked ? ToUtf8(buffer) : Trim(ToUtf8(buffer)) };
        }
        if (character == 0x1a && buffer.empty()) {  // Ctrl+Z
            Echo(output, L"\r\n", 2);
            return { ReadStatus::EndOfInput, {} };
        }
        if (key.wVirtualKeyCode == VK_BACK || character == L'\b') {
            if (!buffer.empty()) {
                buffer.pop_back();
                if (!buffer.empty() && buffer.back() >= 0xd800 && buffer.back() <= 0xdbff) {
                    buffer.pop_back();
                }
                Echo(output, L"\b \b", 3);
            }
            continue;
        }
        if (character < 0x20 || character == 0x7f) {
            continue;
        }
        for (WORD repeat = 0; repeat < (key.wRepeatCount == 0 ? 1 : key.wRepeatCount); ++repeat) {
            if (buffer.size() >= kMaximumLineLength) {
                break;
            }
            buffer.push_back(character);
            const bool low_surrogate = character >= 0xdc00 && character <= 0xdfff;
            if (masked) {
                if (!low_surrogate) Echo(output, L"*", 1);
            } else if (low_surrogate && buffer.size() >= 2) {
                Echo(output, buffer.data() + buffer.size() - 2, 2);
            } else if (!(character >= 0xd800 && character <= 0xdbff)) {
                Echo(output, &character, 1);
            }
        }
    }
}

}

void Initialise() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

void SetCancelEvent(HANDLE event) {
    cancel_event = event;
}

bool InteractiveInput() {
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != FALSE;
}

Line ReadLine(const std::string& prompt, bool masked) {
    if (Cancelled()) {
        return { ReadStatus::Cancelled, {} };
    }
    std::cout << prompt << std::flush;
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (input != nullptr && input != INVALID_HANDLE_VALUE && GetConsoleMode(input, &mode)) {
        return ReadInteractive(input, masked);
    }
    // Redirected stdin (pipe/file): plain blocking line reads; never waits for a console.
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << '\n';
        return { ReadStatus::EndOfInput, {} };
    }
    if (masked) {
        std::cout << '\n';
    }
    if (line.size() > kMaximumLineLength) {
        line.resize(kMaximumLineLength);
    }
    if (Cancelled()) {
        return { ReadStatus::Cancelled, {} };
    }
    if (masked) {
        // Passwords are used verbatim (only the line terminator is removed).
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return { ReadStatus::Ok, line };
    }
    return { ReadStatus::Ok, Trim(line) };
}

bool ReadRequired(const std::string& prompt, std::string& value, bool masked) {
    for (;;) {
        const Line line = ReadLine(prompt, masked);
        if (line.status != ReadStatus::Ok) {
            return false;
        }
        if (!line.text.empty()) {
            value = line.text;
            return true;
        }
        std::cout << "   [!] This value is required.\n";
    }
}

}

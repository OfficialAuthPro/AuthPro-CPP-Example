#pragma once

#include <string>

#include <windows.h>

// Console helpers for the example: UTF-8 output, UTF-8 line input that works both with an
// interactive console (ReadConsoleInputW, cancellable) and with redirected stdin (std::getline).
namespace console {

enum class ReadStatus {
    Ok,
    EndOfInput,   // stdin closed (EOF / Ctrl+Z at the start of a line)
    Cancelled,    // the cancel event was signalled (for example: session revoked)
};

struct Line {
    ReadStatus status{ ReadStatus::EndOfInput };
    std::string text;  // UTF-8; trimmed of surrounding whitespace unless masked
};

void Initialise();

// When the event is signalled, a pending or future ReadLine returns ReadStatus::Cancelled.
void SetCancelEvent(HANDLE event);

// Prints the prompt and reads one line. masked=true hides the typed characters (passwords).
Line ReadLine(const std::string& prompt, bool masked = false);

// Re-prompts until a non-empty value is entered. Returns false on EOF or cancellation.
bool ReadRequired(const std::string& prompt, std::string& value, bool masked = false);

bool InteractiveInput();

}

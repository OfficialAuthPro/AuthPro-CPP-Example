#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <windows.h>
#include <shellapi.h>

#include "authpro.h"
#include "ConsoleIO.h"

#pragma comment(lib, "shell32.lib")

std::string name = " "; // Project Name
std::string ownerid = " "; // Owner ID for the Project
std::string version = "1.0"; // Leave unless changed in the Project Settings
std::string url = "https://authpro.cc"; // Leave unless there is issues connecting (Alternatives Coming Soon)
std::string public_key = "";

AuthPro::api AuthProApp(name, ownerid, version, url, public_key);

namespace {

HANDLE session_revoked_event = nullptr;

void PrintResult(const std::string& success_text = {}) {
    if (AuthProApp.response.success) {
        std::cout << "\n " << (success_text.empty() ? AuthProApp.response.message : success_text) << '\n';
    } else {
        std::cout << "\n Status: " << AuthProApp.response.message << '\n';
    }
}

std::wstring Widen(const std::string& text) {
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, nullptr, 0);
    if (length <= 1) return {};
    std::wstring wide(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, wide.data(), length);
    wide.pop_back();
    return wide;
}

// Opens only HTTPS update links in the browser; never executes downloaded content.
void OpenDownloadLink(const std::string& link) {
    if (link.rfind("https://", 0) != 0 || link.find_first_of(" \t\r\n\"") != std::string::npos) {
        return;
    }
    const std::wstring wide = Widen(link);
    if (!wide.empty()) ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void PrintUserData() {
    const auto& user = AuthProApp.user_data;
    std::cout << "\n User data:"
              << "\n Username: " << user.username
              << "\n IP address: " << user.ip
              << "\n Hardware-Id: " << user.hwid
              << "\n Create date: " << user.createdate
              << "\n Last login: " << user.lastlogin
              << "\n Subscription(s): ";
    for (const auto& subscription : user.subscriptions) {
        std::cout << "\n level: " << subscription.name << " : expiry: " << subscription.expiry
                  << (subscription.active ? "" : " (expired or disabled)");
    }
    std::cout << '\n';
    Sleep(-1);// Freezes the program - testing purposes only.
}


// Returns false when the user chose a login type that failed; the caller retries.
bool Login() {
    std::cout << "\n\n [1] Login\n [2] Register\n [3] Upgrade\n [4] License key only\n\n Choose option: ";
    const console::Line choice = console::ReadLine("");
    if (choice.status != console::ReadStatus::Ok) exit(0);

    std::string username, password, key;
    if (choice.text == "1") {
        if (!console::ReadRequired("\n Enter username: ", username) ||
            !console::ReadRequired("\n Enter password: ", password, true)) exit(0);
        AuthProApp.login(username, password);
    }
    else if (choice.text == "2") {
        if (!console::ReadRequired("\n Enter username: ", username) ||
            !console::ReadRequired("\n Enter password: ", password, true) ||
            !console::ReadRequired("\n Enter license: ", key)) exit(0);
        AuthProApp.regstr(username, password, key);
    }
    else if (choice.text == "3") {
        if (!console::ReadRequired("\n Enter username: ", username) ||
            !console::ReadRequired("\n Enter password: ", password, true) ||
            !console::ReadRequired("\n Enter license: ", key)) exit(0);
        AuthProApp.upgrade(username, password, key);
        PrintResult();
        return false;  // upgrading adds time but does not log in
    }
    else if (choice.text == "4") {
        if (!console::ReadRequired("\n Enter license: ", key)) exit(0);
        AuthProApp.license(key);
    }
    else {
        std::cout << "\n Invalid selection\n";
        return false;  // menu typos are not failed logins
    }

    if (!AuthProApp.response.success) {
        PrintResult();
        AuthPro::api::record_login_failure();
        return false;
    }
    AuthPro::api::reset_lockout();
    return true;
    }
}


int main() {
    console::Initialise();
    SetConsoleTitleW(L"AuthPro C++ Example");

    std::cout << "\n Connecting..";
    AuthProApp.init();
    if (!AuthProApp.response.success) {
        std::cout << "\n Status: " << AuthProApp.response.message;
        OpenDownloadLink(AuthProApp.app_data.downloadLink);
        Sleep(1500);
        return 1;
    }
    if (AuthProApp.checkblack()) {
        std::cout << "\n This device is blacklisted";
        Sleep(1500);
        return 1;
    }

    while (true) {
        if (AuthPro::api::lockout_active()) {
            const long long wait = AuthPro::api::lockout_remaining_ms();
            std::cout << "\n Too many failed attempts, wait " << (wait + 999) / 1000 << " seconds..";
            Sleep(static_cast<DWORD>(wait));
        }
        if (Login()) break;
    }

    std::cout << "\n Logged in!";
    PrintUserData();

    // The monitor only signals; the main thread reacts (the callback must not touch AuthProApp).
    session_revoked_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    console::SetCancelEvent(session_revoked_event);
    AuthProApp.start_session_monitor(45, [] { SetEvent(session_revoked_event); });

    console::SetCancelEvent(nullptr);

    if (AuthProApp.session_revoked()) {
        system("cls");
        std::cout << "\n Your session has ended (banned, expired or deleted).\n";
        Sleep(1500);
        return 2;
    }
    AuthProApp.logout();
    std::cout << "\n Logged out.\n";
    return 0;
}

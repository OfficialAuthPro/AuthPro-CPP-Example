# AuthPro C++ Example

C++ example for [AuthPro](https://authpro.cc), the hosted license key and account system. It's a console program that shows the sign-in flow, with the prebuilt library already in `Console/AuthPro/`.

[Documentation](https://authpro.cc/docs#cpp) · [Dashboard](https://authpro.cc/dashboard) · [GitHub](https://github.com/OfficialAuthPro)

## Support

We provide **no support** for adding AuthPro to your applications. If this page and the documentation aren't enough, learn more about C++ first.

## Requirements

- Windows 10 or 11.
- Visual Studio 2022 or 2026 with the **Desktop development with C++** workload.
- C++20. No third-party dependencies.

## Setup

1. Create an application and a license key in the [dashboard](https://authpro.cc/dashboard).
2. Copy the five values from **Settings > Application credentials** into the top of `Console/main.cpp`.
3. Open `AuthPro.slnx`, choose **Release** and **x64** (or **x86**), then **Build Solution**.
4. Run `builds\console\<Platform>\<Configuration>\C++ Example.exe`, choose **[4] License key**, and enter your key.

To use AuthPro in your own program, copy the `Console/AuthPro` folder into it (see the [AuthPro C++ Library](https://github.com/OfficialAuthPro/AuthPro-CPP-Library) for the project settings).

Calls never throw and never print. Check `AuthProApp.response.success` and show `AuthProApp.response.message`. If every call fails with "Server response signature is invalid", check the five values again.

## Initialize

```cpp
#include "authpro.h"

AuthPro::api AuthProApp(name, ownerid, version, url, public_key);

AuthProApp.init();
if (!AuthProApp.response.success)
    std::cout << AuthProApp.response.message; // app_data.downloadLink is set when outdated
```

## Sign in

```cpp
AuthProApp.login(username, password);
AuthProApp.regstr(username, password, key);
AuthProApp.upgrade(username, password, key); // adds the key's time and level to the account, doesn't log in
AuthProApp.license(key);

if (!AuthProApp.response.success)
    std::cout << AuthProApp.response.message;
```

## User data

```cpp
const auto& user = AuthProApp.user_data;
std::cout << user.username << user.ip << user.hwid << user.createdate << user.lastlogin;
for (const auto& sub : user.subscriptions)
    std::cout << sub.name << sub.expiry << sub.active;

if (AuthProApp.has_level("premium")) { /* ... */ }
```

## Session

```cpp
AuthProApp.check(); // revalidate now

AuthProApp.start_session_monitor(45, [] { /* session ended */ }); // runs once, on the monitor thread
AuthProApp.stop_session_monitor();
```

## Variables

```cpp
std::string value = AuthProApp.var("name"); // global variable (public ones work before login)
value = AuthProApp.getvar("name");          // user variable (account logins only)
AuthProApp.setvar("name", "value");
```

## Files

```cpp
std::vector<unsigned char> data = AuthProApp.download("file_id");
```

## Webhooks

```cpp
std::string body = AuthProApp.webhook("webhook_id", R"({"key":"value"})"); // the webhook must allow client calls
```

## Logs

```cpp
AuthProApp.log("message"); // shows in the Client logs tab
AuthProApp.event("update_check", "1.2.0"); // also sent to webhooks subscribed to client.update_check
```

## Chat

```cpp
AuthProApp.chatsend("Hello", "general");
AuthProApp.chatget("general");
for (const auto& msg : AuthProApp.response.channeldata)
    std::cout << msg.author << ": " << msg.message << " (" << msg.timestamp << ")\n";
```

## Account

```cpp
AuthProApp.changeUsername("new_name"); // ends every session
AuthProApp.changePassword("current", "new");
```

## Blacklist and ban

```cpp
if (AuthProApp.checkblack()) { /* this device's HWID or IP address is blacklisted */ }
AuthProApp.ban("reason"); // disables the account or key and blacklists this HWID and IP address
```

## Statistics

```cpp
AuthProApp.fetchstats();
std::cout << AuthProApp.app_data.numUsers << AuthProApp.app_data.numOnlineUsers << AuthProApp.app_data.numKeys;
std::vector<std::string> online = AuthProApp.fetchonline();  // usernames online in the last 5 minutes
```

## Log out

```cpp
AuthProApp.logout();
```

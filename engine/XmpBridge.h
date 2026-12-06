// XMP local telemetry bridge. GPL-3.0-only; modifications to the bundled engine.
// One authenticated NDJSON frame per local pipe connection. No commands or passwords.
#pragma once
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <chrono>
#ifndef XMP_BRIDGE_SOURCE
#define XMP_BRIDGE_SOURCE "core"
#endif
namespace XmpBridge
{
    inline ULONGLONG Milliseconds()
    {
        return static_cast<ULONGLONG>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    inline LONG sequence = 0;
    inline ULONGLONG epoch = Milliseconds() + 1;
    inline bool Safe(const char* s, bool host = false)
    {
        for (; *s; ++s)
            if (!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '-' || (host && *s == '.')))
                return false;
        return true;
    }
    inline void Emit(const char* event, const char* code = "none", const char* host = nullptr, unsigned short port = 0)
    {
        char pipe[256] = {}, session[80] = {}, token[80] = {};
        const DWORD a = GetEnvironmentVariableA("XMP_BRIDGE_PIPE", pipe, sizeof(pipe));
        const DWORD b = GetEnvironmentVariableA("XMP_BRIDGE_SESSION", session, sizeof(session));
        const DWORD c = GetEnvironmentVariableA("XMP_BRIDGE_TOKEN", token, sizeof(token));
        const char* prefix = "\\\\.\\pipe\\xmp-";
        if (!a || a >= sizeof(pipe) || !b || b >= sizeof(session) || c != 64 || std::strncmp(pipe, prefix, std::strlen(prefix)) ||
            !Safe(session) || !Safe(token) || !Safe(event) || !Safe(code)) return;
        char target[320] = {};
        if (host && std::strlen(host) <= 253 && Safe(host, true) && port)
            ::_snprintf_s(target, sizeof(target), _TRUNCATE, ",\"address\":\"%s:%u\"", host, unsigned(port));
        char frame[1024] = {};
        const int n = ::_snprintf_s(frame, sizeof(frame), _TRUNCATE,
            "{\"v\":1,\"session\":\"%s\",\"token\":\"%s\",\"source\":\"" XMP_BRIDGE_SOURCE "\",\"epoch\":%llu,\"seq\":%ld,\"pid\":%lu,\"event\":\"%s\",\"code\":\"%s\"%s}\n",
            session, token, static_cast<unsigned long long>(epoch), InterlockedIncrement(&sequence), GetCurrentProcessId(), event, code, target);
        if (n <= 0 || n >= int(sizeof(frame))) return;
        HANDLE handle = CreateFileA(pipe, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        if (handle == INVALID_HANDLE_VALUE) return; // No WaitNamedPipe: never wait for Shell startup.
        OVERLAPPED ov = {}; ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!ov.hEvent) { CloseHandle(handle); return; }
        DWORD written = 0;
        if (!WriteFile(handle, frame, DWORD(n), &written, &ov) && GetLastError() == ERROR_IO_PENDING)
        {
            if (WaitForSingleObject(ov.hEvent, 5) != WAIT_OBJECT_0) CancelIoEx(handle, &ov);
            GetOverlappedResult(handle, &ov, &written, TRUE); // Keep stack alive until cancellation completes.
        }
        CloseHandle(ov.hEvent); CloseHandle(handle);
    }
    inline void Pulse()
    {
        static ULONGLONG previous = 0;
        const ULONGLONG now = Milliseconds();
        if (now - previous >= 2000) { previous = now; Emit("heartbeat"); }
    }
}

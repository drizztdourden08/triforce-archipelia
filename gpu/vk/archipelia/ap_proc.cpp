// Archipelia: child process (CreateProcessW, no window, one pipe for stdout and stderr).
#include "ap_proc.h"

#ifndef _WIN32
namespace ap {
std::unique_ptr<Process> Process::spawn(const std::string&, const std::vector<std::string>&, std::string& error) {
    error = "not available yet";
    return nullptr;
}
}
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace ap {
namespace {
std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

std::wstring quote(const std::string& arg) {   // CommandLineToArgvW rules
    std::wstring w = widen(arg), out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : w) {
        if (c == L'\\') { slashes++; continue; }
        if (c == L'"') out.append(slashes * 2 + 1, L'\\');
        else out.append(slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}

class WinProcess final : public Process {
public:
    WinProcess(HANDLE process, HANDLE pipe) : process_(process), pipe_(pipe) {}
    ~WinProcess() override {
        if (process_) { if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT) TerminateProcess(process_, 1); CloseHandle(process_); }
        if (pipe_) CloseHandle(pipe_);
    }
    std::string read() override {
        std::string out;
        char buf[4096];
        DWORD avail = 0, got = 0;
        while (PeekNamedPipe(pipe_, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
            if (!ReadFile(pipe_, buf, sizeof buf, &got, nullptr) || !got) break;
            out.append(buf, got);
        }
        return out;
    }
    bool finished(int& code) override {
        if (WaitForSingleObject(process_, 0) != WAIT_OBJECT_0) return false;
        DWORD c = 1;
        GetExitCodeProcess(process_, &c);
        code = (int)c;
        return true;
    }
private:
    HANDLE process_, pipe_;
};
}  // namespace

std::unique_ptr<Process> Process::spawn(const std::string& exe, const std::vector<std::string>& args, std::string& error) {
    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) { error = "cannot create a pipe"; return nullptr; }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = si.hStdError = wr;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    std::wstring cmd = quote(exe);
    for (const auto& a : args) cmd += L" " + quote(a);
    PROCESS_INFORMATION pi = {};
    BOOL ok = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(wr);
    if (!ok) { CloseHandle(rd); error = "cannot start " + exe + " (error " + std::to_string((unsigned long)GetLastError()) + ")"; return nullptr; }
    CloseHandle(pi.hThread);
    return std::unique_ptr<Process>(new WinProcess(pi.hProcess, rd));
}
}  // namespace ap
#endif

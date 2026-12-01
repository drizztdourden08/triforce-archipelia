// Archipelia: run a child process without a window and read its output without blocking. Windows only; elsewhere
// spawn() returns null with an error (ap_proc.cpp).
#pragma once
#include <memory>
#include <string>
#include <vector>

namespace ap {
class Process {
public:
    virtual ~Process() = default;
    virtual std::string read() = 0;                  // new stdout+stderr text since the last call, never blocks
    virtual bool finished(int& exit_code) = 0;       // true once the child ended (all its output is readable by read())
    static std::unique_ptr<Process> spawn(const std::string& exe, const std::vector<std::string>& args, std::string& error);
};
}

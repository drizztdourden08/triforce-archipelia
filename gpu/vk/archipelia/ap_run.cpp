// Archipelia: run OOTRR to its end (see ap_run.h).
#include "ap_run.h"
#include <chrono>
#include <thread>
#include "ap_proc.h"

namespace ap {
// Runs the program to its end (up to `seconds`, or until `cancel`: the child is then ended); the output is stdout and stderr as one text.
Run run_to_end(const std::string& exe, const std::vector<std::string>& args, int seconds, const std::atomic<bool>* cancel) {
    Run r;
    auto p = Process::spawn(exe, args, r.error);
    if (!p) { r.error = "The randomizer could not be started: " + r.error; return r; }
    r.started = true;
    auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    for (;;) {
        r.output += p->read();
        if (p->finished(r.exit)) { r.output += p->read(); r.finished = true; return r; }
        if (cancel && cancel->load()) { r.cancelled = true; r.error = "The randomizer was stopped."; return r; }
        if (std::chrono::steady_clock::now() > until) { r.error = "The randomizer took too long."; return r; }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

// What OOTRR said when it stopped: its last line, without the "The randomizer stopped: " lead.
std::string error_of(const Run& r) {
    std::string t = trim(r.output);
    size_t nl = t.find_last_of('\n');
    std::string line = trim(nl == std::string::npos ? t : t.substr(nl + 1));
    const std::string lead = "The randomizer stopped: ";
    if (line.compare(0, lead.size(), lead) == 0) line = line.substr(lead.size());
    return line.empty() ? "The randomizer stopped (exit " + std::to_string(r.exit) + ")." : line;
}

bool decode_output(const std::string& exe, const std::string& text, std::string& output, std::string& error, const std::atomic<bool>* cancel) {
    Run run = run_to_end(exe, {"settings-dump", "--decode", text, "--compact"}, 60, cancel);
    if (!run.finished) { error = run.error; return false; }
    if (run.exit != 0) { error = error_of(run); return false; }
    output = run.output;
    return true;
}
}  // namespace ap

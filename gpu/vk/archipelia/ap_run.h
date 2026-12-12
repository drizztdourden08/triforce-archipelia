// Archipelia: run the pinned OOTRR to its end and read what it said (a blocking call: the callers are workers or one-off).
#pragma once
#include <atomic>
#include <string>
#include <vector>

namespace ap {
struct Run { bool started = false, finished = false, cancelled = false; int exit = -1; std::string output, error; };

// Runs the program to its end (up to `seconds`, or until `cancel`: the child is then ended); the output is stdout and stderr as one text.
Run run_to_end(const std::string& exe, const std::vector<std::string>& args, int seconds, const std::atomic<bool>* cancel);
std::string trim(const std::string& s);
// What OOTRR said when it stopped: its last line, without the "The randomizer stopped: " lead.
std::string error_of(const Run& r);
// `<exe> settings-dump --decode <text> --compact` (60 s at most): its output, unparsed. False (error set) when it could not be run or failed.
bool decode_output(const std::string& exe, const std::string& text, std::string& output, std::string& error, const std::atomic<bool>* cancel = nullptr);
}

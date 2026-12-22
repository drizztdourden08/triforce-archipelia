// Archipelia: what the panel shows of OOTRR's build output. Its "only link to Longshot" warning is about OOTRR's own
// client; we send checks with ours, so that one line is replaced. Every other line is kept.
#pragma once
#include <string>

namespace ap {
inline constexpr char kOotrrLinkWarning[] =
    "Warning: the Archipelago client can only link to Longshot. With this emulator, no checks are sent and no items "
    "arrive. Build the mod for Longshot instead.";
inline constexpr char kOwnLinkNote[] = "Kaeporalia sends checks and receives items itself: no other emulator is needed.";

inline std::string clean_build_log(std::string log) {
    const std::string warning = kOotrrLinkWarning, note = kOwnLinkNote;
    for (size_t at = log.find(warning); at != std::string::npos; at = log.find(warning, at + note.size()))
        log.replace(at, warning.size(), note);
    return log;
}
}  // namespace ap

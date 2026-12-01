// Archipelia: settings strings through the pinned OOTRR. Encode: write settings.json, run `generate <settings.json> check <out>`, read
// "settings" from the seed file (there is no encode command). Decode: `settings-dump --decode <string> --compact`. Both are
// synchronous (the service calls them from a worker thread) and keep their last answer per input.
#pragma once
#include <atomic>
#include <filesystem>
#include <string>
#include <vector>
#include "rando_schema.h"

namespace ap::rando {
struct EncodeResult {
    bool ok = false;               // OOTRR made a seed: settings_string is its string
    bool refused = false;          // OOTRR ran and said no (error is its words); false with !ok: it could not be run (not kept)
    std::string settings_string, error;
};
struct DecodeResult {
    bool ok = false;
    json values;                   // adopted over the defaults
    std::vector<std::string> warnings;   // OOTRR's own, then what this release cannot apply
    std::string error;
};

class Codec {
public:
    // `cancel`, when set, ends a running OOTRR call at once (the service sets it when it stops; the result is then not kept).
    Codec(std::string ootrr_exe, std::filesystem::path work_dir, const std::atomic<bool>* cancel = nullptr)
        : exe_(std::move(ootrr_exe)), work_(std::move(work_dir)), cancel_(cancel) {}
    EncodeResult encode(const Schema& s, const json& values);
    DecodeResult decode(const Schema& s, const std::string& text);
private:
    std::string exe_;
    std::filesystem::path work_;
    const std::atomic<bool>* cancel_;
    std::string enc_key_, dec_key_;     // what the kept answers are for
    EncodeResult enc_;
    DecodeResult dec_;
};

// Runs `<exe> settings-dump --compact` (30 s at most, or until `cancel`) and gives its output. Blocks. False (error set) when it
// could not be run, failed or was cancelled.
bool dump_settings(const std::string& exe, std::string& output, std::string& error, const std::atomic<bool>* cancel = nullptr);

// The pure parts.
std::string settings_json_text(const Schema& s, const json& values);   // the file generate takes (for_ootrr, indented)
// The seed file's "settings" string; false (error set) when it has none.
bool read_seed_settings(const std::string& seed_text, std::string& settings, std::string& error);
// A string as OOTRR takes it: one word, not empty, not over 4000 characters. Empty result: fine; else what is wrong.
std::string check_string_shape(const Schema& s, const std::string& text);
// The JSON `settings-dump --decode` printed (log lines around it are skipped) read into a DecodeResult over the defaults.
bool parse_decode_output(const Schema& s, const std::string& output, DecodeResult& out);
}

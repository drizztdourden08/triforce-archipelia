// Archipelia: settings strings through OOTRR (see rando_codec.h).
#include "rando_codec.h"
#include <chrono>
#include <thread>
#include "../ap_proc.h"
#include "../ap_run.h"
#include "../ap_settings.h"
#include "rando_values.h"

namespace ap::rando {
namespace fs = std::filesystem;
std::string settings_json_text(const Schema& s, const json& values) { return for_ootrr(s, values).dump(2); }

bool read_seed_settings(const std::string& seed_text, std::string& settings, std::string& error) {
    json root = json::parse(seed_text, nullptr, false);
    if (root.is_discarded() || !root.is_object() || !root.contains("settings") || !root["settings"].is_string() ||
        root["settings"].get<std::string>().empty()) {
        error = "The randomizer's seed has no settings string.";
        return false;
    }
    settings = root["settings"].get<std::string>();
    return true;
}

std::string check_string_shape(const Schema& s, const std::string& text) {
    bool bad = text.empty() || text.size() > 4000;
    for (unsigned char c : text) if (c <= ' ') bad = true;
    return bad ? "That is not a settings string: one comes as a single word that starts with " +
                     (s.string_prefix.empty() ? std::string("OOTRR") : s.string_prefix) + "."
               : "";
}

bool parse_decode_output(const Schema& s, const std::string& output, DecodeResult& out) {
    size_t a = output.find('{'), b = output.rfind('}');
    json root = a != std::string::npos && b != std::string::npos && b > a ? json::parse(output.substr(a, b - a + 1), nullptr, false) : json();
    if (root.is_discarded() || !root.is_object()) { out.error = "The randomizer's answer could not be read."; return false; }
    if (root.contains("warnings") && root["warnings"].is_array())
        for (const auto& w : root["warnings"]) if (w.is_string() && !w.get<std::string>().empty()) out.warnings.push_back(w.get<std::string>());
    json raw = root.contains("settings") && root["settings"].is_object() ? root["settings"] : json::object();
    for (const auto& g : gaps(s, raw))   // what this release cannot apply yet, or would refuse: the default there, and said
        out.warnings.push_back(std::get<0>(g) + ": " + std::get<1>(g) + " cannot be used with this randomizer, so it is " + std::get<2>(g));
    out.values = adopt(s, raw);
    out.ok = true;
    return true;
}

bool dump_settings(const std::string& exe, std::string& output, std::string& error, const std::atomic<bool>* cancel) {
    Run run = run_to_end(exe, {"settings-dump", "--compact"}, 30, cancel);
    if (!run.finished) { error = run.error; return false; }
    if (run.exit != 0) { error = error_of(run); return false; }
    output = run.output;
    return true;
}

EncodeResult Codec::encode(const Schema& s, const json& values) {
    std::string text = settings_json_text(s, values);
    if (enc_key_ == text) return enc_;
    EncodeResult r;
    fs::path dir = work_ / "check", file = dir / "settings.json", seed = dir / "check.ootrr";
    std::error_code ec;
    fs::remove(seed, ec);
    if (!write_text_atomic(file, text)) { r.error = "The randomizer's work folder could not be written."; return r; }
    Run run = run_to_end(exe_, {"generate", file.string(), "check", seed.string()}, 180, cancel_);
    if (!run.finished) { r.error = run.error; return r; }   // could not be run: not kept, asked again next time
    if (run.exit != 0) { r.refused = true; r.error = error_of(run); }
    else {
        std::string seed_text;
        if (!read_text_file(seed, seed_text)) { r.refused = true; r.error = "The randomizer made no seed file."; }
        else if (read_seed_settings(seed_text, r.settings_string, r.error)) r.ok = true;
        else r.refused = true;
    }
    enc_key_ = text;
    enc_ = r;
    return r;
}

DecodeResult Codec::decode(const Schema& s, const std::string& raw) {
    std::string text = trim(raw), shape = check_string_shape(s, text);
    DecodeResult r;
    if (!shape.empty()) { r.error = shape; return r; }
    if (dec_key_ == text) return dec_;
    std::string output;
    if (!decode_output(exe_, text, output, r.error, cancel_)) return r;
    parse_decode_output(s, output, r);
    dec_key_ = text;
    dec_ = r;
    return r;
}
}

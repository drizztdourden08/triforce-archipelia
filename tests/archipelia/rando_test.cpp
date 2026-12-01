// Archipelia Randomizer page model (gpu/vk/archipelia/rando): the pure parts, against a real settings-dump of the pinned OOTRR.
// Written for this repository (I-47). Driver: tests/test_archipelia_rando.py.
//
//   rando_test <settings-dump.json> <temp-dir>
//
// 1. schema and menu parse the dump; 2. defaults, clean, dependency states, effective and for_ootrr; 3. presets and
// matching_preset; 4. adopt; 5. the store round trip; 6. the codec's pure parts (settings.json text, seed file, decode output).
#include <cstdio>
#include <filesystem>
#include <string>

#include "../../gpu/vk/archipelia/ap_settings.h"
#include "../../gpu/vk/archipelia/rando/rando_codec.h"
#include "../../gpu/vk/archipelia/rando/rando_menu.h"
#include "../../gpu/vk/archipelia/rando/rando_schema.h"
#include "../../gpu/vk/archipelia/rando/rando_store.h"
#include "../../gpu/vk/archipelia/rando/rando_values.h"

using namespace ap::rando;

static int gFails = 0;
static void Check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL: %s\n", what.c_str()); gFails++; }
}

static Schema gSchema;
static json gDump;

static void Parsing() {
    Check(gSchema.settings.size() == 144, "144 settings, got " + std::to_string(gSchema.settings.size()));
    Check(gSchema.presets.size() == 6 && gSchema.presets[0].id == "default", "6 presets, default first");
    Check(gSchema.string_prefix == "OOTRR1-" && gSchema.version == 1, "prefix and version");
    Check(!gSchema.groups.empty(), "groups");
    const Setting* kak = gSchema.find("open_kakariko");
    Check(kak && kak->kind == "choice" && kak->default_value == "closed" && !kak->choices.empty(), "open_kakariko is a choice, default closed");
    const Setting* hp = gSchema.find("enemy_health");
    Check(hp && hp->kind == "number" && hp->step == 25 && hp->times == 100 && hp->min == 50 && hp->max == 500, "enemy_health numbers");
    const Setting* goal = gSchema.find("triforce_goal_per_world");
    Check(goal && goal->max_by == "triforce_count_per_world" && goal->unsupported, "max_by and unsupported");
    const Setting* extra = gSchema.find("shuffle_rewards_extra");
    Check(extra && extra->has_disabled && extra->disabled == false && extra->deps.size() == 1 && extra->deps[0].on == "shuffle_rewards" &&
              !extra->deps[0].negate && extra->deps[0].values.size() == 1 && extra->deps[0].values[0] == "supported", "a dependency and its held value");
    const Setting* logic = gSchema.find("logic_rules");
    Check(logic && !logic->is_live("no_logic") && logic->is_live("glitchless"), "no_logic is not live (from the menu)");
    Check(gSchema.find("open_door_of_time") && gSchema.find("open_door_of_time")->legacy, "legacy flag");
    Check(gSchema.find("nope") == nullptr, "find of an unknown id");

    auto menu = parse_menu(gDump["menu"]);
    Check(menu.size() == 13 && menu[0].id == "win" && menu[0].heading == "Randomizer", "13 menu pages, win first");
    Check(menu[0].sections.size() == 2 && menu[0].sections[0].label == "Logic" && menu[0].sections[0].ids.size() == 8, "win's Logic section has 8 ids");
    Check(menu.back().id == "debug" && menu.back().hidden, "the Debug page is hidden");
    Check(!menu[0].hidden, "the first page is not hidden");
    bool warned = false;
    for (const auto& p : menu) if (p.id == "experimental") warned = !p.warning.empty();
    Check(warned, "Experimental has its warning");
    for (const auto& p : menu) for (const auto& sec : p.sections) for (const auto& id : sec.ids)
        Check(gSchema.find(id) != nullptr, "menu id " + id + " is a setting");

    Schema bad; std::string err;
    Check(!parse_schema(std::string("not json"), bad, err) && !err.empty(), "bad text is refused");
    Check(!parse_schema(std::string("{\"groups\":[],\"settings\":[]}"), bad, err), "no settings is refused");
}

static void Values() {
    json d = defaults(gSchema);
    Check(d.size() == 144 && d["open_kakariko"] == "closed", "defaults hold every setting");
    Check(for_ootrr(gSchema, d).empty(), "defaults send nothing to OOTRR");

    const Setting& hp = *gSchema.find("enemy_health");
    Check(clean(hp, 150).has_value() && *clean(hp, 150) == 150, "150 is on the step");
    Check(clean(hp, 150.0).has_value(), "150.0 is a whole number");
    Check(!clean(hp, 130) && !clean(hp, 600) && !clean(hp, 25) && !clean(hp, "150") && !clean(hp, 150.5), "off step, out of range, wrong type refused");
    const Setting& logic = *gSchema.find("logic_rules");
    Check(!clean(logic, "no_logic") && clean(logic, "glitchless") && !clean(logic, "bogus") && !clean(logic, 1), "choice: not live and unknown refused");
    const Setting& si = *gSchema.find("starting_items");
    json picked = clean(si, json::array({"bow", "ocarina", "bow"})).value_or(json());
    Check(picked == json::array({"ocarina", "bow"}), "multi: each once, in OOTRR's order: " + picked.dump());
    Check(!clean(si, json::array({"nonsense"})) && !clean(si, "bow"), "multi: unknown id and a non-list refused");
    const Setting& dl = *gSchema.find("disabled_locations");
    Check(clean(dl, json::array({"Kak 40 Gold Skulltula Reward"})).has_value() && !clean(dl, json::array({""})) && !clean(dl, json::array({1})), "list takes strings");
    Check(snap(hp, 160) == 150 && snap(hp, 10) == 50, "snap");
    Check(show(hp, json(150)) == "1.5x" && show(hp, json(100)) == "1x", "number shown as a multiple: " + show(hp, json(150)));
    Check(show(*gSchema.find("open_door_of_time"), json(true)) == "On", "toggle shown");

    // dependencies: shuffle_rewards_extra needs shuffle_rewards = supported, and is held at false otherwise
    const Setting& extra = *gSchema.find("shuffle_rewards_extra");
    Check(state_of(extra, d) == State::Open, "extra is open at the defaults");
    json off = d; off["shuffle_rewards"] = "off";
    Check(state_of(extra, off) == State::Held, "extra is held when shuffle_rewards is off");
    json eff = effective(gSchema, off);
    Check(eff["shuffle_rewards_extra"] == false, "held value is applied");
    json sent = for_ootrr(gSchema, off);
    Check(sent["shuffle_rewards"] == "off" && sent["shuffle_rewards_extra"] == false, "for_ootrr sends the setting and the held value: " + sent.dump());
    Check(!sent.contains("shuffle_dungeon_rewards"), "a held value equal to the default is not sent");
    // a setting with no held value is Hidden and not sent
    const Setting& stones = *gSchema.find("ganon_bosskey_stones");
    Check(state_of(stones, d) == State::Hidden && !stones.has_disabled, "ganon_bosskey_stones is hidden at the defaults");
    json h = d; h["ganon_bosskey_stones"] = 1;
    Check(!for_ootrr(gSchema, h).contains("ganon_bosskey_stones"), "a hidden setting is not sent");
    // legacy settings are never sent
    json lg = d; lg["open_door_of_time"] = true;
    Check(!for_ootrr(gSchema, lg).contains("open_door_of_time"), "a legacy setting is not sent");
    // max_by: the goal comes down with the pool
    const Setting& goal = *gSchema.find("triforce_goal_per_world");
    json t = d; t["triforce_hunt"] = true; t["triforce_count_per_world"] = 10; t["triforce_goal_per_world"] = 20;
    Check(max_of(goal, t) == 10 && effective(gSchema, t)["triforce_goal_per_world"] == 10, "max_by lowers the goal to the pool");
    Check(max_of(goal, d) == 30, "max_by follows the pool's value (30 at the defaults)");
}

static void Presets() {
    for (const auto& p : gSchema.presets) {
        json v; std::string err;
        Check(with_preset(gSchema, p.id, v, err), "preset " + p.id + " applies");
        for (const auto& kv : v.items()) Check(gSchema.find(kv.key()) != nullptr, "preset value for a known setting");
        std::string m = matching_preset(gSchema, v);
        Check(!m.empty(), "preset " + p.id + " matches a preset");
        if (p.id == "default") Check(m == "default" && v == defaults(gSchema), "default is the defaults");
    }
    json v; std::string err;
    Check(!with_preset(gSchema, "nope", v, err) && !err.empty(), "unknown preset refused");
    with_preset(gSchema, "open_world", v, err);
    Check(v["open_forest"] == "open" && v["open_kakariko"] == "open", "a preset's values are over the defaults");
    Check(matching_preset(gSchema, defaults(gSchema)) == "default", "defaults match default");
    json custom = defaults(gSchema); custom["enemy_health"] = 150;
    Check(matching_preset(gSchema, custom).empty(), "a changed value is Custom");
}

static void AdoptAndClean() {
    json saved = {{"open_kakariko", "open"}, {"enemy_health", 130}, {"logic_rules", "no_logic"}, {"made_up", 1}, {"starting_items", json::array({"bow"})}};
    json a = adopt(gSchema, saved);
    Check(a["open_kakariko"] == "open" && a["starting_items"] == json::array({"bow"}), "adopt keeps good values");
    Check(a["enemy_health"] == 100 && a["logic_rules"] == "glitchless", "adopt gives the default to refused values");
    Check(!a.contains("made_up") && a.size() == 144, "adopt drops unknown settings and fills the rest");
    Check(adopt(gSchema, json()) == defaults(gSchema), "adopt of nothing is the defaults");
    auto g = gaps(gSchema, saved);
    bool says_health = false, says_logic = false;
    for (const auto& x : g) { if (std::get<0>(x) == gSchema.find("enemy_health")->label) says_health = true; if (std::get<0>(x) == gSchema.find("logic_rules")->label) says_logic = true; }
    Check(g.size() == 2 && says_health && says_logic, "gaps names the two refused values");
}

static void Store(const std::filesystem::path& tmp) {
    auto file = tmp / "sub" / "randomizer.json";
    Stored s; s.ootrr = "0.9.0"; s.values = adopt(gSchema, json{{"open_kakariko", "open"}});
    Check(write_store(file, s), "store writes (makes the folder)");
    Stored r;
    Check(read_store(file, r) && r.version == 1 && r.ootrr == "0.9.0" && r.values == s.values, "store round trip");
    Check(!read_store(tmp / "missing.json", r), "missing file reads false");
    ap::write_text_atomic(tmp / "junk.json", "[1,2]");
    Check(!read_store(tmp / "junk.json", r), "a file that is not a store reads false");
    // the seed: an old preset wins, with no string needed, and no OOTRR is run for it
    Codec codec("no-such-ootrr.exe", tmp / "work");
    json v; std::vector<std::string> w;
    Check(seed_from_old(gSchema, codec, "open_world", "", v, w) && v["open_forest"] == "open", "seed from an old preset");
    Check(!seed_from_old(gSchema, codec, "", "", v, w), "nothing to seed from");
    Check(!seed_from_old(gSchema, codec, "", "not a string", v, w) && !w.empty(), "a malformed string seeds nothing and says why");
}

static void CodecPure() {
    json v = defaults(gSchema); v["open_kakariko"] = "open";
    json text = json::parse(settings_json_text(gSchema, v));
    Check(text == json{{"open_kakariko", "open"}}, "settings.json holds what differs: " + text.dump());
    std::string str, err;
    Check(read_seed_settings("{\"generator\":\"x\",\"settings\":\"OOTRR1-abc\"}", str, err) && str == "OOTRR1-abc", "seed file's settings string");
    Check(!read_seed_settings("{\"generator\":\"x\"}", str, err) && !err.empty(), "a seed without settings is refused");
    Check(!read_seed_settings("garbage", str, err), "a seed that is not JSON is refused");
    Check(check_string_shape(gSchema, "OOTRR1-abc").empty() && !check_string_shape(gSchema, "has space").empty() && !check_string_shape(gSchema, "").empty(), "string shape");

    DecodeResult d;
    std::string out = "log line\n{\"settings\":{\"open_kakariko\":\"open\",\"enemy_health\":130},\"warnings\":[\"old string\"]}\n";
    Check(parse_decode_output(gSchema, out, d) && d.ok, "decode output parses");
    Check(d.values["open_kakariko"] == "open" && d.values["enemy_health"] == 100, "decoded values are adopted over the defaults");
    Check(d.warnings.size() == 2 && d.warnings[0] == "old string", "OOTRR's warning, then the gap");
    DecodeResult bad;
    Check(!parse_decode_output(gSchema, "no json here", bad) && !bad.error.empty(), "decode output without JSON is refused");

    Codec codec("no-such-ootrr.exe", std::filesystem::temp_directory_path() / "rando_test_none");
    Check(!codec.decode(gSchema, "bad word").ok, "decode refuses a string with a space before running anything");
}

int main(int argc, char** argv) {
    if (argc < 3) { std::printf("usage: rando_test <settings-dump.json> <temp-dir>\n"); return 2; }
    std::string text;
    if (!ap::read_text_file(argv[1], text)) { std::printf("cannot read %s\n", argv[1]); return 2; }
    gDump = json::parse(text);
    std::string err;
    if (!parse_schema(gDump, gSchema, err)) { std::printf("FAIL: schema: %s\n", err.c_str()); return 1; }
    Parsing();
    Values();
    Presets();
    AdoptAndClean();
    Store(argv[2]);
    CodecPure();
    std::printf(gFails == 0 ? "rando_test: ok\n" : "rando_test: %d failed\n", gFails);
    return gFails == 0 ? 0 : 1;
}

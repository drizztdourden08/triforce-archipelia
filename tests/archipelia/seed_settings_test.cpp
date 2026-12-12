// Archipelia: an Archipelago seed's settings beside its mod (gpu/vk/archipelia/ap_seed_settings.h): the patch's settings
// string found by its seed_key, the decoded settings turned into the file the host reads. Prints "seed settings ok".
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "ap_seed_settings.h"
#include "ap_start_checks.h"

static int failed;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static void le(std::string& z, unsigned v, int bytes) { for (int i = 0; i < bytes; i++) z += static_cast<char>((v >> (8 * i)) & 0xff); }

struct Entry { std::string name, data; };
// a zip of stored entries (no compression; the reader does not check the CRC), as the real .apootrr is (archipelago.json, patch.json)
static std::string stored_zip(const std::vector<Entry>& entries) {
    std::string z;
    std::vector<unsigned> at;
    for (const Entry& e : entries) {
        at.push_back((unsigned)z.size());
        le(z, 0x04034b50, 4), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
        le(z, (unsigned)e.data.size(), 4), le(z, (unsigned)e.data.size(), 4), le(z, (unsigned)e.name.size(), 2), le(z, 0, 2);
        z += e.name + e.data;
    }
    const unsigned central = (unsigned)z.size();
    for (size_t i = 0; i < entries.size(); i++) {
        const Entry& e = entries[i];
        le(z, 0x02014b50, 4), le(z, 20, 2), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
        le(z, (unsigned)e.data.size(), 4), le(z, (unsigned)e.data.size(), 4), le(z, (unsigned)e.name.size(), 2);
        le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, at[i], 4);
        z += e.name;
    }
    const unsigned size = (unsigned)z.size() - central;
    le(z, 0x06054b50, 4), le(z, 0, 2), le(z, 0, 2), le(z, (unsigned)entries.size(), 2), le(z, (unsigned)entries.size(), 2), le(z, size, 4), le(z, central, 4), le(z, 0, 2);
    return z;
}
static std::string stored_zip(const std::string& name, const std::string& data) { return stored_zip(std::vector<Entry>{{name, data}}); }

static std::string patch(const std::string& key) {
    return stored_zip("patch.json", "{\"format\":\"ootrr-ap-patch\",\"seed_key\":\"" + key + "\",\"settings\":\"OOTRR1-AMAQ\"}");
}

int main() {
    std::string s, error, text;
    CHECK(ap::patch_settings_string(patch("06f4241bd96d"), "06f4241bd96d", s, error) && s == "OOTRR1-AMAQ");
    CHECK(!ap::patch_settings_string(patch("9dae4448792d"), "06f4241bd96d", s, error));   // another seed's patch
    CHECK(!ap::patch_settings_string(stored_zip("other.json", "{}"), "06f4241bd96d", s, error));
    CHECK(!ap::patch_settings_string("not a zip", "06f4241bd96d", s, error));

    const std::string decoded = "log line\n{\"settings\":{\"shuffle_mapcompass\":\"remove\",\"shuffle_smallkeys\":\"dungeon\"},\"warnings\":[]}\n";
    CHECK(ap::decoded_settings_text(decoded, text, error));
    CHECK(text.find("\"shuffle_mapcompass\": \"remove\"") != std::string::npos);   // (the form ap_seedopts_parse reads)
    CHECK(!ap::decoded_settings_text("no json here", text, error));

    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "triforce-seed-settings-test";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    { std::ofstream(dir / "Link.apootrr", std::ios::binary) << patch("9dae4448792d"); }
    { std::ofstream(dir / "Drizzt.apootrr", std::ios::binary) << patch("06f4241bd96d"); }
    CHECK(ap::find_patch_settings(dir.string(), "06f4241bd96d", s, error) && s == "OOTRR1-AMAQ");
    CHECK(!ap::find_patch_settings(dir.string(), "5bab195c73c0", s, error));
    // the seed's patch: none picked (a reconnect at game start) and another seed's picked both find it by its key; none there: the name it would have
    CHECK(fs::path(ap::seed_patch_file(dir.string(), "", "06f4241bd96d")) == dir / "Drizzt.apootrr");
    CHECK(fs::path(ap::seed_patch_file(dir.string(), "Link.apootrr", "06f4241bd96d")) == dir / "Drizzt.apootrr");
    CHECK(fs::path(ap::seed_patch_file(dir.string(), "Link.apootrr", "9dae4448792d")) == dir / "Link.apootrr");
    CHECK(fs::path(ap::seed_patch_file(dir.string(), "", "5bab195c73c0")) == dir / "5bab195c73c0.apootrr");
        // a patch shaped like the real one: archipelago.json first, patch.json with the seed key, settings and location ids; read from the file
    const std::string real = stored_zip({{"archipelago.json", "{\"game\":\"OOTRR\"}"},
        {"patch.json", "{\"format\":\"ootrr-ap-patch\",\"settings\":\"OOTRR1-CAAQ\",\"seed_key\":\"1dfbc2eff3f0\",\"location_ids\":{\"HC Zeldas Letter\":309,\"Song from Impa\":310}}"}});
    const fs::path realfile = dir / "1dfbc2eff3f0.apootrr";
    { std::ofstream(realfile, std::ios::binary) << real; }
    std::string json, settings;
    std::vector<int64_t> ids;
    CHECK(ap::patch_json_of_file(realfile.string(), json, error) && ap::patch_settings_of(json, "1dfbc2eff3f0", settings, error) && settings == "OOTRR1-CAAQ");
    CHECK(!ap::patch_settings_of(json, "06f4241bd96d", settings, error));
    CHECK(ap::start_checks_of(json, "{\"settings\":{\"skip_child_zelda\":true}}", ids, error) && ids == std::vector<int64_t>({309, 310}));
    CHECK(!ap::patch_settings_of(real, "", settings, error));   // (the zip's own bytes are not patch.json: the old start-checks read)
    fs::remove_all(dir, ec);

    CHECK(fs::path(ap::seed_settings_path("mods", "06f4241bd96d")) == fs::path("mods") / "~Archipelia 06f4241bd96d" / "ootrr" / "settings.json");
    if (failed) return 1;
    std::printf("seed settings ok\n");
    return 0;
}

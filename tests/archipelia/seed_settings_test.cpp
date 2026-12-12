// Archipelia: an Archipelago seed's settings beside its mod (gpu/vk/archipelia/ap_seed_settings.h): the patch's settings
// string found by its seed_key, the decoded settings turned into the file the host reads. Prints "seed settings ok".
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include "ap_seed_settings.h"

static int failed;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static void le(std::string& z, unsigned v, int bytes) { for (int i = 0; i < bytes; i++) z += static_cast<char>((v >> (8 * i)) & 0xff); }

// a zip of one stored entry (no compression; the reader does not check the CRC)
static std::string stored_zip(const std::string& name, const std::string& data) {
    std::string z;
    le(z, 0x04034b50, 4), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    le(z, (unsigned)data.size(), 4), le(z, (unsigned)data.size(), 4), le(z, (unsigned)name.size(), 2), le(z, 0, 2);
    z += name + data;
    const unsigned central = (unsigned)z.size();
    le(z, 0x02014b50, 4), le(z, 20, 2), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    le(z, (unsigned)data.size(), 4), le(z, (unsigned)data.size(), 4), le(z, (unsigned)name.size(), 2);
    le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    z += name;
    const unsigned size = (unsigned)z.size() - central;
    le(z, 0x06054b50, 4), le(z, 0, 2), le(z, 0, 2), le(z, 1, 2), le(z, 1, 2), le(z, size, 4), le(z, central, 4), le(z, 0, 2);
    return z;
}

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
    fs::remove_all(dir, ec);

    CHECK(fs::path(ap::seed_settings_path("mods", "06f4241bd96d")) == fs::path("mods") / "~Archipelia 06f4241bd96d" / "ootrr" / "settings.json");
    if (failed) return 1;
    std::printf("seed settings ok\n");
    return 0;
}

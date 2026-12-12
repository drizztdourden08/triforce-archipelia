// Archipelia: the Archipelago seed switched on, with no room (see trk_offline.h)
#include "trk_offline.h"
#include "../ap_build.h"
#include "../ap_seed_settings.h"

namespace ap::trk {
Offline find_offline(const Paths& paths, const std::string& mods_folder, OfflineSeed& out) {
    out = OfflineSeed{};
    out.seed_key = active_seed_key(mods_folder);
    if (out.seed_key.empty()) return Offline::NoSeed;
    const std::string file = seed_patch_file(paths.patches.string(), "", out.seed_key);
    std::string text, settings, why;
    // (the file seed_patch_file names is the seed's only when it reads as a patch of that seed)
    if (patch_json_of_file(file, text, why) && patch_settings_of(text, out.seed_key, settings, why)) {
        out.patch = file;
        return Offline::Found;
    }
    std::error_code ec;
    if (std::filesystem::is_regular_file(file, ec)) {
        out.error = "The seed " + out.seed_key + " is switched on in the mods folder, but its patch " + file + " cannot be used: " + why + ".";
        return Offline::NoPatch;
    }
    out.error = "The seed " + out.seed_key + " is switched on in the mods folder, but its patch (" + out.seed_key +
                ".apootrr) is not in " + paths.patches.string() + ": put it there to list the seed's locations.";
    return Offline::NoPatch;
}
}

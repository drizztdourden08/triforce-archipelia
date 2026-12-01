// Archipelia: new file (no SoH counterpart). See opt_ootrr.h.
#include "opt_ootrr.h"

#include "opt_optionvalues.h"
#include "opt_playeryaml.h"

namespace Archipelia {

namespace {

const char* const kSchemaJson =
    "[{\"key\":\"preset\",\"type\":\"text\"},"
    "{\"key\":\"settings_string\",\"type\":\"text\"},"
    "{\"key\":\"ootrr_plando\",\"type\":\"dict\"}]";

} // namespace

std::string BuildOotrrPlayerYaml(const std::string& slot, const std::string& game, const std::string& preset,
                                 const std::string& settingsString, std::string& error) {
    OptionSchema schema;
    if (!schema.LoadOptions(kSchemaJson, error)) {
        return std::string();
    }
    OptionValues values(schema);
    if ((!preset.empty() && !values.Set("preset", Json(preset), &error)) ||
        (!settingsString.empty() && !values.Set("settings_string", Json(settingsString), &error)) ||
        !values.Set("ootrr_plando", Json::object(), &error)) {
        return std::string();
    }
    const PlayerYamlResult yaml = RenderPlayerYaml(slot, game, values, schema);
    if (!yaml.ok) {
        error = yaml.ErrorText();
        return std::string();
    }
    return yaml.text;
}

} // namespace Archipelia

// Archipelia: OOTRR's own menu layout (the dump's "menu"): pages under headings, each a list of sections of setting ids.
#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace ap::rando {
struct MenuSection { std::string label; std::vector<std::string> ids; };
struct MenuPage {
    std::string id, title, heading, warning;   // warning: empty when none
    bool hidden = false;                       // the Debug page: not shown
    std::vector<MenuSection> sections;
};
// Pages in OOTRR's order. Menu entries that name no setting id (OOTRR's own stubs) are not in `ids`.
std::vector<MenuPage> parse_menu(const nlohmann::json& menu);
}

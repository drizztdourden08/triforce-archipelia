// Archipelia: parse the dump's menu (see rando_menu.h).
#include "rando_menu.h"

namespace ap::rando {
namespace {
std::string str(const nlohmann::json& n, const char* key) {
    if (!n.is_object()) return "";
    auto it = n.find(key);
    return it != n.end() && it->is_string() ? it->get<std::string>() : "";
}
}

std::vector<MenuPage> parse_menu(const nlohmann::json& menu) {
    std::vector<MenuPage> pages;
    if (!menu.is_array()) return pages;
    for (const auto& p : menu) {
        if (!p.is_object() || str(p, "id").empty()) continue;
        MenuPage page;
        page.id = str(p, "id"); page.title = str(p, "label"); page.heading = str(p, "heading"); page.warning = str(p, "warning");
        page.hidden = page.id == "debug" || page.heading == "Debug";
        auto secs = p.find("sections");
        if (secs != p.end() && secs->is_array())
            for (const auto& s : *secs) {
                MenuSection sec;
                sec.label = str(s, "label");
                auto ids = s.find("ids");
                if (ids != s.end() && ids->is_array())
                    for (const auto& id : *ids) if (id.is_string()) sec.ids.push_back(id.get<std::string>());
                page.sections.push_back(std::move(sec));
            }
        pages.push_back(std::move(page));
    }
    return pages;
}
}

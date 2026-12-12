// Archipelia: an OOTRR bundle's logic world parsed (see trk_world.h; logic.py World.__init__ and Bundle)
#include "trk_world.h"
#include "trk_rule.h"

namespace ap::trk {
namespace {
std::vector<int> ints(const nlohmann::json& a) {
    std::vector<int> v;
    for (const auto& x : a) v.push_back(x.get<int>());
    return v;
}

void parse_world(const nlohmann::json& w, World& o) {
    for (const auto& i : w.at("items")) {
        o.items.push_back(i.at("name").get<std::string>());
        o.adv.push_back(i.value("adv", false));
        o.event.push_back(i.value("event", false));
    }
    for (int k = 0; k < (int)o.items.size(); k++) o.item_ix.emplace(o.items[k], k);
    for (const auto& r : w.at("regions")) {
        o.region_time.push_back(r.value("time", 0));
        o.region_name.push_back(r.at("name").get<std::string>());
        const auto d = r.find("dungeon");
        o.region_dungeon.push_back(d != r.end() && d->is_string() ? d->get<std::string>() : std::string());
        o.region_exits.push_back(ints(r.at("exits")));
        o.region_locs.push_back(ints(r.at("locs")));
    }
    for (const auto& x : w.at("exits")) {
        o.exit_from.push_back(x.at("from").get<int>());
        o.exit_to.push_back(x.at("to").get<int>());
        o.exit_rule.push_back(x.at("rule"));
    }
    for (const auto& l : w.at("locs")) {
        o.loc_name.push_back(l.at("name").get<std::string>());
        o.loc_region.push_back(l.at("region").get<int>());
        o.loc_rule.push_back(l.at("rule"));
        o.loc_event.push_back(l.contains("event") && l["event"].is_number_integer() ? l["event"].get<int>() : -1);
    }
    for (int k = 0; k < (int)o.loc_name.size(); k++) o.loc_ix[o.loc_name[k]] = k;
    o.goal = w.at("goal");
    for (const auto& s : w.at("start")) o.start.emplace_back(s.at(0).get<int>(), s.at(1).get<int>());
    o.root = w.at("root").get<int>();
    o.real = ints(w.at("real"));
    o.nexits = (int)o.exit_rule.size();
    o.users.assign(o.items.size(), {});
    for (int s = 0; s < o.nexits + (int)o.loc_rule.size(); s++) {
        const nlohmann::json& r = s < o.nexits ? o.exit_rule[s] : o.loc_rule[s - o.nexits];
        if (r.is_boolean()) continue;
        std::set<int> found;
        bool tod = false;
        deps(r, found, tod);
        for (int d : found)
            if (d >= 0 && d < (int)o.users.size()) o.users[d].push_back(s);
        if (tod) o.tod_users.push_back(s);
    }
}
}

bool parse_bundle(const nlohmann::json& raw, Bundle& out, std::string& error) {
    if (!raw.is_object() || raw.value("format", std::string()) != "ootrr-ap-bundle") {
        error = "not an OOTRR bundle";
        return false;
    }
    try {
        out = Bundle{};
        parse_world(raw.at("world"), out.world);
        const int nl = (int)out.world.loc_name.size(), ni = (int)out.world.items.size();
        out.detect = nlohmann::json::object();
        for (const auto& r : raw.at("free")) {
            const int l = r.at("loc").get<int>();
            if (l < 0 || l >= nl) continue;
            out.free.push_back(l);
            const auto f = r.find("flags"), k = r.find("keys");   // (archipelago/ootrr/__init__.py reads the same two)
            out.detect[out.world.loc_name[l]] = {f != r.end() ? *f : nlohmann::json::array(),
                                                 k != r.end() ? *k : nlohmann::json::array()};
        }
        for (const auto& f : raw.at("fixed")) {
            const int l = f.at(0).get<int>(), i = f.at(1).get<int>();
            if (l >= 0 && l < nl && i >= 0 && i < ni) out.fixed[l] = i;
        }
        out.settings = raw.value("settings", std::string());
        out.seed = raw.value("seed", std::string());
    } catch (const nlohmann::json::exception& e) {
        error = std::string("the bundle is malformed: ") + e.what();
        return false;
    }
    return true;
}
}

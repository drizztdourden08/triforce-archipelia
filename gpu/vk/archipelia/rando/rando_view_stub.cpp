// Archipelia: a stand-in for the Randomizer service, for developing the page only (not wired anywhere): a few settings of each kind
#include "rando_view_stub.h"

namespace ap::rando {
namespace {
Setting make(const char* id, const char* label, Kind kind) {
    Setting s;
    s.id = id, s.label = label, s.kind = kind, s.tip = std::string("The tip of ") + label + ".";
    return s;
}
Option opt(const char* id, const char* label, bool usable = true) {
    Option o;
    o.id = id, o.label = label, o.usable = usable;
    return o;
}
}

StubView::StubView() {
    Page a;
    a.id = "win", a.title = "Logic / Goal", a.heading = "Randomizer";
    Section logic{"Logic", {}};
    Setting rules = make("logic_rules", "Logic", Kind::Choice);
    rules.options = {opt("glitchless", "Glitchless"), opt("no_logic", "No logic", false)}, rules.chosen = 0;
    Setting beans = make("plant_beans", "Skip planting beans", Kind::Toggle);
    Setting held = make("held", "A held setting", Kind::Toggle);
    held.avail = Avail::Held;
    logic.settings = {rules, beans, held};
    a.sections.push_back(logic);
    Page b;
    b.id = "difficulty", b.title = "Difficulty", b.heading = "Gameplay";
    b.warning = "These settings have known unexpected behavior that could lead to many seeds being unbeatable.";
    Section enemies{"Enemies", {}};
    Setting hp = make("enemy_health", "Enemy health", Kind::Number);
    hp.value = 150, hp.min = 50, hp.max = 500, hp.step = 25, hp.times = 100;
    Setting items = make("starting_items", "Starting items", Kind::Multi);
    items.options = {opt("ocarina", "Ocarina"), opt("bow", "Bow"), opt("hookshot", "Hookshot")};
    Setting excl = make("disabled_locations", "Excluded locations", Kind::List);
    excl.count = 2;
    enemies.settings = {hp, items, excl};
    b.sections.push_back(enemies);
    snap_.loaded = true, snap_.pages = {a, b};
    snap_.presets = {{"default", "Default", "The default preset."}, {"races", "Races", "The race ruleset."}};
    snap_.preset = "default", snap_.make = Make::Ready, snap_.text = "AAAA-BBBB-CCCC";
}

Setting* StubView::find(const std::string& id) {
    for (Page& p : snap_.pages)
        for (Section& s : p.sections)
            for (Setting& st : s.settings)
                if (st.id == id) return &st;
    return nullptr;
}

void StubView::set_value(const std::string& id, const std::string& v) {
    Setting* s = find(id);
    if (!s) return;
    snap_.preset.clear();
    if (s->kind == Kind::Toggle) s->on = v == "1";
    else if (s->kind == Kind::Number) s->value = std::stoi(v);
    else
        for (int i = 0; i < (int)s->options.size(); i++)
            if (s->options[i].id == v) s->chosen = i;
}

void StubView::set_item(const std::string& id, const std::string& option, bool on) {
    if (Setting* s = find(id))
        for (Option& o : s->options)
            if (o.id == option) o.on = on;
}

void StubView::apply_preset(const std::string& id) { snap_.preset = id; }
void StubView::import_string(const std::string& text) { snap_.make = Make::Error, snap_.text = "stub: cannot import " + text; }
}

// Archipelia: what the Randomizer page reads and calls (a plain snapshot and five actions); the service implements it
#pragma once
#include <string>
#include <vector>
namespace ap::rando::view {   // (its own namespace: the schema (rando_schema.h) has a Setting and a Preset too; the page files use it through rando_internal.h)
enum class Kind { Toggle, Choice, Number, Multi, List };
enum class Avail { Hidden, Held, Open };   // (Hidden: not shown; Held: dimmed at its held value, no editing; Open: editable)

/// A value of a Choice, or an item of a Multi (a switch in its sub-list)
struct Option {
    std::string id, label, tip;
    bool usable = true;   // (false: OOTRR cannot apply it yet; a cycle skips it)
    bool on = false;      // (Multi: ticked)
};
struct Setting {
    std::string id, label, tip;
    Kind kind = Kind::Toggle;
    Avail avail = Avail::Open;
    bool on = false;                    // Toggle
    std::vector<Option> options;        // Choice, Multi
    int chosen = -1;                    // Choice: index in options
    int value = 0, min = 0, max = 0, step = 1, times = 0;   // Number (times: shown as value / times, "1.5x"; 0 plain)
    int count = 0;                      // List: how many entries (a Multi's ticked ones the page counts from options)
};
struct Section { std::string title; std::vector<Setting> settings; };
struct Page {
    std::string id, title, heading;     // heading: "Randomizer", "Gameplay" (the Debug page is not sent)
    std::string warning;                // a banner over the sections ("" none)
    std::vector<Section> sections;
};
struct Preset { std::string id, name, tip; };
enum class Make { Idle, Making, Ready, Error };

struct Snapshot {
    bool loaded = false;                // false: nothing to show yet (the schema or randomizer.json is being read)
    std::vector<Page> pages;
    std::vector<Preset> presets;
    std::string preset;                 // the preset the values match; "" is Custom
    Make make = Make::Idle;             // the settings string
    std::string text;                   // the string (Ready), or OOTRR's refusal / the import's warnings (Error)
};

/// The service. snapshot() is a copy (the page calls it once a tick); the actions return at once, the work is the service's
class View {
public:
    virtual ~View() = default;
    virtual Snapshot snapshot() const = 0;
    /// Toggle "1"/"0"; Choice an Option id; Number the integer (value, not value / times); Multi: use set_item
    virtual void set_value(const std::string& id, const std::string& value) = 0;
    virtual void set_item(const std::string& id, const std::string& option, bool on) = 0;   // a Multi's switch
    virtual void apply_preset(const std::string& id) = 0;
    virtual void import_string(const std::string& text) = 0;
    virtual void copy_string() = 0;
    virtual void open_picker(const std::string& id) = 0;   // List: the picker over the apworld's names (a later piece; may do nothing)
};
}

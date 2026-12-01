// Archipelia: the development stand-in for the Randomizer service (not wired anywhere; rando_view_stub.cpp)
#pragma once
#include "rando_view.h"
namespace ap::rando {
class StubView : public View {
public:
    StubView();
    Snapshot snapshot() const override { return snap_; }
    void set_value(const std::string& id, const std::string& value) override;
    void set_item(const std::string& id, const std::string& option, bool on) override;
    void apply_preset(const std::string& id) override;
    void import_string(const std::string& text) override;
    void copy_string() override {}
    void open_picker(const std::string&) override {}
private:
    Setting* find(const std::string& id);
    Snapshot snap_;
};
}

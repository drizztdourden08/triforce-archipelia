// Archipelia: the in-game menu tab hand-off (see docs/archipelia/design.md section 2d)
#pragma once
#include <string>
#include "../vk_ui.h"
namespace ap {
namespace ui = ::mkwvk::ui;   // the Triforce UI is mkwvk::ui; the page code says ui:: as vk_menu.cpp does
struct Kbd { int row = 0, col = 0; bool open = false; };
enum { KEY_NONE = 0, KEY_SPACE = -1, KEY_DELETE = -2, KEY_CLEAR = -3, KEY_ACTION = -4 };
struct MenuHost {
    void (*keyboard_draw)(ui::Ctx& c, Kbd& k, const char* action_label); // the Mods keyboard, last wide key renamed
    int  (*keyboard_key)(Kbd& k, const bool* press, bool mouse, int mx, int my); // a char, or a KEY_* value
    std::string (*take_typed)();     // typed/pasted characters since last call (HOS_OPT_TEXT_CHAR)
    void (*restart)();               // the menu's Restart (save, cache, orderly end, WM_APP+9)
    void (*sound)(int which);        // 0 move, 1 accept, 2 back
    void (*open_randomizer)() = nullptr;     // the menu switches to the Randomizer tab (the Archipelia page's "Open Randomizer tab")
    std::string game_folder, mods_folder;
};
struct Input { const bool* press; bool tab_left, tab_right, mouse, moved; int mx, my; bool sect_prev = false, sect_next = false;
             int wheel = 0, stick = 0;               // the mouse wheel (up is positive) and the right stick (down is positive), this tick
             bool trig_prev = false, trig_next = false; };   // the left and right triggers pressed: Back and Next. press as mods_tick's
void page_set_host(const MenuHost* h);   // once, at menu init
void page_boot();                         // game start: starts the service when a reconnect after a restart is pending
void page_open();                         // tab chosen: starts the service if needed
bool page_tick(const Input& in);          // true when something changed (redraw)
void page_draw(ui::Ctx& c);
bool page_back_taken();                   // the last tick used Back itself (a step back, a typed text dropped): the menu must not leave the tab
bool page_text_wanted();                 // ORed into menu_text_wanted()
void notice_draw(ui::Ctx& c);             // toasts from take_notices()
bool notice_showing();                    // a toast is up (the overlay must draw this frame): added to the doc's list
}

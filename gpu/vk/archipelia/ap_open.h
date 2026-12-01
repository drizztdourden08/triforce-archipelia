// Archipelia: the test hook that opens Triforce's menu on our tab (HOS_OPT_AP_OPEN = 603; docs/archipelia/design.md)
#pragma once
struct MkwVkSetting;
namespace ap {
constexpr const char* kOpenKey = "archipelia_open";   // the control pipe's `option set` name for it
void open_request(int on);                             // any thread (option_set 603, or the pipe's option set): 1 open, 0 close
int open_take();                                       // menu thread, each tick: -1 nothing asked, else the 0/1 asked
bool open_is_key(const char* key);                     // the pipe's name for it
void open_fill(bool open_on_tab, MkwVkSetting* out);   // the pipe's row for it: value 1 while the menu is open on our tab
}

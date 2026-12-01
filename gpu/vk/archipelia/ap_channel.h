// Archipelia: host<->renderer byte channel (see docs/archipelia/design.md section 2b)
#pragma once
#include <string>
namespace ap {
int channel_take_down();                       // game thread: next byte 1..255, 0 none
void channel_put_up(int byte);                 // game thread
int channel_active();                          // game thread: 0/1
void channel_set_active(bool on);              // service thread
void channel_send(const std::string& line);    // service thread: one line without '\n'
bool channel_take_line(std::string& line);     // service thread: next whole host line without '\n'
void channel_reset();                          // service thread
}

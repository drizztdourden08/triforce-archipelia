// Archipelia: the test hook that opens Triforce's menu on our tab (see ap_open.h)
#include "ap_open.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include "../vk_api.h"

namespace ap {
namespace {
std::atomic<int> asked{-1};
}

void open_request(int on) { asked.store(on ? 1 : 0, std::memory_order_release); }

int open_take() { return asked.exchange(-1, std::memory_order_acq_rel); }

bool open_is_key(const char* key) { return key && !strcmp(key, kOpenKey); }

void open_fill(bool open_on_tab, MkwVkSetting* out) {
    *out = MkwVkSetting{};
    snprintf(out->key, sizeof out->key, "%s", kOpenKey);
    snprintf(out->name, sizeof out->name, "%s", "Archipelia tab open (test hook)");
    snprintf(out->tab, sizeof out->tab, "%s", "system");
    snprintf(out->text, sizeof out->text, "%s", open_on_tab ? "open" : "shut");
    out->value = open_on_tab ? 1 : 0, out->lo = 0, out->hi = 1, out->step = 1;
}
}

// Archipelia: where Up and Down take the cursor in the card grid. The lines are a section's heading, then its cards in
// order; the grid's rows are s.cols cards each, so a card's row is its index in its section over cols (see trk_page_state.h)
#include <algorithm>
#include "trk_page_state.h"

namespace ap::trk {
namespace {
/// the first card line of the section the card line i is in
int first_of(const PState& s, int i) {
    while (row_line(s, i - 1)) i--;   // (a heading stops it: one before the section's first card)
    return i;
}

int count_of(const PState& s, int first) { return (int)s.sections[s.lines[first].section].rows.size(); }
}

int card_step(const PState& s, int at, int dir) {
    const int f = first_of(s, at), idx = at - f, n = count_of(s, f), cols = std::max(1, s.cols), col = idx % cols;
    if (dir > 0) {
        if (idx + cols < n) return at + cols;
        if (idx / cols < (n - 1) / cols) return f + n - 1;   // (a shorter last row: its last card)
        const int next = f + n + 1;                           // (the next section's heading is at f + n)
        return row_line(s, next) ? next + std::min(col, count_of(s, next) - 1) : -1;
    }
    if (idx >= cols) return at - cols;
    const int end = f - 2;                                    // (the previous section's last card; f - 1 is this heading)
    if (!row_line(s, end)) return -1;
    const int pf = first_of(s, end), pn = end - pf + 1;
    return pf + std::min((pn - 1) / cols * cols + col, pn - 1);
}
}

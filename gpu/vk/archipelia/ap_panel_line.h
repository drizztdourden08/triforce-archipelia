// Archipelia: one line of the detail panel measured and drawn (ap_panel_line.cpp); panel_draw (ap_panel_draw.cpp) lays them out
#pragma once
#include "ap_screens.h"
namespace ap {
struct PanelMetrics {
    float px, small, w;   // text sizes (pixels), the text's width
    float col;            // a Fact's label column (its value gets the rest)
};
PanelMetrics panel_metrics(ui::Ctx& c, float width);
/// A Fact's label column: the values keep the width of the widest one (at most 55 of a hundred of the width), the labels the rest
float panel_fact_col(ui::Ctx& c, const Panel& p, const PanelMetrics& m);
/// The line's height with the gap after it (a Heading also the air above it, unless it is the first line)
float panel_line_h(ui::Ctx& c, const PanelLine& l, const PanelMetrics& m, bool first);
/// The line at y (x: the text's left); y is its top, the height from panel_line_h
void panel_line_draw(ui::Ctx& c, const PanelLine& l, const PanelMetrics& m, float x, float y, bool first);
}

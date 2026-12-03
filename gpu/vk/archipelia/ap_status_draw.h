// Archipelia: the status callout: a line that reports a state (not an explanation) in its own plate, so it never reads as plain text.
// A tinted plate, an accent bar at its left edge, a tone icon (i, a check, !), the text in bright ink. Used by the content column's
// Row::Status and the panel's PanelLine::Status
#pragma once
#include "ap_layout.h"
namespace ap {
enum class Say { Info, Good, Warn, Bad };
/// The plate's height for this text at this width (px: the text's size in pixels; width: the whole plate)
float status_height(ui::Ctx& c, const char* text, float px, float width);
/// The callout with its top left at p
void status_draw(ui::Ctx& c, Say say, const char* text, float px, ImVec2 p, float width);
}

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/render/MediaPlayerBarPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double MediaPlayerBarPainter::PADDING = 12.0;
const double MediaPlayerBarPainter::LINE_HEIGHT = 22.0;
const double MediaPlayerBarPainter::SHADOW_OFFSET = 2.0;

String MediaPlayerBarPainter::getStateName(int state)
{
    switch ( state ) {
        case MediaPlayerBar::PLAYING:
            return "playing";
        case MediaPlayerBar::PAUSED:
            return "paused";
        default:
            return "stopped";
    }
}

String MediaPlayerBarPainter::getTimeText(const MediaPlayerBar& bar)
{
    String text = MediaPlayerBar::formatTime(bar.getPosition());

    text += " / ";
    text += MediaPlayerBar::formatTime(bar.getDuration());
    text += "  ";
    text += getStateName(bar.getState());
    return text;
}

void MediaPlayerBarPainter::paint(Gizmo2DDrawList* outRef, const MediaPlayerBar& bar,
                                  const InputGizmo2DPainter::TextMeasurer& measurer)
{
    const double left = bar.getPanelX() + bar.getPanelWidth() + PADDING;
    const double middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
    const String& title = bar.getTitle();
    if ( title.isEmpty() ) {
        addText(outRef, measurer, getTimeText(bar), left, middle);
        return;
    }
    addText(outRef, measurer, title, left, middle - LINE_HEIGHT / 2.0);
    addText(outRef, measurer, getTimeText(bar), left, middle + LINE_HEIGHT / 2.0);
}

void MediaPlayerBarPainter::addText(Gizmo2DDrawList* outRef, const InputGizmo2DPainter::TextMeasurer& measurer,
                                    const String& text, double left, double middle)
{
    const double x = left + measurer.getTextWidth(text, FONT_SIZE) / 2.0;
    outRef->addOverlayLabel(x + SHADOW_OFFSET, middle + SHADOW_OFFSET, text, ColorRgb(0.0, 0.0, 0.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    outRef->addOverlayLabel(x, middle, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}

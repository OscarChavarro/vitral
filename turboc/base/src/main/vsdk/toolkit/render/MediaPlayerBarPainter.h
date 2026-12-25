#ifndef __MEDIA_PLAYER_BAR_PAINTER__
#define __MEDIA_PLAYER_BAR_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Gizmo2DDrawList;
class MediaPlayerBar;

/**
The texts of a `MediaPlayerBar`, in a `Gizmo2DDrawList` in pixels from the upper left corner of the surface: at
the right of the view of its scene, over what the surface shows, the title in a first line and the position, the
duration and the state in a second one (`0:00.25 / 0:01.10  playing`), white over a black shadow so that they are
read over any scene. The scene of the bar is drawn by the backend in its view, without a background.

C++ port of Java's `vsdk.toolkit.render.MediaPlayerBarPainter`.
*/
class MediaPlayerBarPainter {
public:
    enum { FONT_SIZE = 16 };
    /// The space between the view of the scene and the texts
    static const double PADDING;
    /// The distance between the middles of both lines
    static const double LINE_HEIGHT;
    /// How far the shadow of a text goes right and down
    static const double SHADOW_OFFSET;

private:
    MediaPlayerBarPainter();

    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addText(Gizmo2DDrawList* outRef, const InputGizmo2DPainter::TextMeasurer& measurer,
                        const String& text, double left, double middle);

public:
    /**
    The word of a state of the player
    */
    static String getStateName(int state);

    /**
    The second line of the texts: the position, the duration and the state
    */
    static String getTimeText(const MediaPlayerBar& bar);

    /**
    Adds the texts at the right of the view of the scene, centered on its height
    @param measurer measures the text as the backend draws it, to start the texts at the same left side
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paint(Gizmo2DDrawList* outRef, const MediaPlayerBar& bar,
                      const InputGizmo2DPainter::TextMeasurer& measurer);
};

#endif

#ifndef __VSDK_FM_INSTRUMENT_VIEW_PAINTER__
#define __VSDK_FM_INSTRUMENT_VIEW_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class FmInstrumentView;
class FmOperator;
class FmVoiceWave;
class Gizmo2DDrawList;
class PianoRollBox;

/**
Draws an `FmInstrumentView` in a `Gizmo2DDrawList`, in pixels from the upper left corner of the surface, for any backend
that draws those lists. What is of the modulator is orange, what is of the carrier is blue, and what is heard is green;
the part selected has a white frame, and a voice that the instrument does not play is pale.

C++ port of Java's `vsdk.toolkit.render.music.FmInstrumentViewPainter`.
*/
class FmInstrumentViewPainter
{
  private:
    FmInstrumentViewPainter();

    //= Drawing ================================================================
    static void fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color);

    static void fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height, const ColorRgb &color);

    static void frame(Gizmo2DDrawList &out, const PianoRollBox &box, double width, const ColorRgb &color);

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    static void addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle, double width,
                        const ColorRgb &color, int fontSize, const InputGizmo2DPainter::TextMeasurer &measurer);

    static void addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                const ColorRgb &color, int fontSize);

    static ColorRgb mix(const ColorRgb &first, const ColorRgb &second, double part);

    static bool isHovered(const FmInstrumentView &view, FmInstrumentViewPartKind kind, int index);

    static void paintButton(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentViewPartKind kind,
                            const java::String &text, bool active);

    static void paintArrow(Gizmo2DDrawList &out, double x0, double x1, double y, const ColorRgb &color);

    //= The instruments ========================================================
    static void paintInstrumentBar(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                   const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintList(Gizmo2DDrawList &out, const FmInstrumentView &view,
                          const InputGizmo2DPainter::TextMeasurer &measurer);

    //= The diagram ============================================================
    static void paintDiagram(Gizmo2DDrawList &out, const FmInstrumentView &view,
                             const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The color of a section, paler when its voice is not played
    */
    static ColorRgb colorOf(const FmInstrumentView &view, FmInstrumentSection section);

    /**
    What the modulator does: it moves its own phase, over it, and either the one of the carrier, by the arrow between
    them, or nothing more, and then it goes under the carrier to the sound
    */
    static void paintConnections(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                 const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintFeedback(Gizmo2DDrawList &out, const FmInstrumentView &view, const PianoRollBox &modulator,
                              const ColorRgb &color, const InputGizmo2DPainter::TextMeasurer &measurer);

    static bool isSelected(const FmInstrumentView &view, FmInstrumentSection section);

    static bool isPointed(const FmInstrumentView &view, FmInstrumentSection section);

    /**
    The box of a column with its title, framed in white when it is selected and no register of it is
    */
    static void paintColumn(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                            const java::String &title, const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintOperator(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                              const FmOperator &data, const FmVoiceWave &wave,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintField(Gizmo2DDrawList &out, const PianoRollBox &box, const java::String &name,
                           const java::String &text, bool selected, bool pointed,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintVoice(Gizmo2DDrawList &out, const FmInstrumentView &view, const FmVoiceWave &wave,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    @param section MODULATOR, CARRIER or VOICE, for the sound
    @param limit the sample that reaches the side of the plot
    */
    static void paintWave(Gizmo2DDrawList &out, const PianoRollBox &box, const FmVoiceWave &wave,
                          FmInstrumentSection section, double limit, const ColorRgb &color);

    /**
    The loudness of an operator in a note of a second, in decibels, and the moment of the note that plays
    */
    static void paintEnvelope(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                              const FmOperator &data, const ColorRgb &color,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    static double heightOf(const PianoRollBox &box, double loss);

    //= The piano ==============================================================
    static void paintPianoBar(Gizmo2DDrawList &out, const FmInstrumentView &view,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    static void paintSound(Gizmo2DDrawList &out, const FmInstrumentView &view);

    static void paintPiano(Gizmo2DDrawList &out, const FmInstrumentView &view);

    static void paintKey(Gizmo2DDrawList &out, const FmInstrumentView &view, int key, const PianoRollBox &box);

  public:
    /**
    @param measurer measures the texts as the backend draws them
    */
    static void paint(Gizmo2DDrawList &out, const FmInstrumentView &view,
                      const InputGizmo2DPainter::TextMeasurer &measurer);
};

#endif

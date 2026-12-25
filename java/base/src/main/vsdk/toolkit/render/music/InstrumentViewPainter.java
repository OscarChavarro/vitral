package vsdk.toolkit.render.music;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.music.InstrumentView;
import vsdk.toolkit.gui.music.InstrumentViewPartKind;
import vsdk.toolkit.gui.music.PianoKeyboard;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Draws what every `InstrumentView` has, all but its diagram, in a `Gizmo2DDrawList`, in pixels from the upper left corner
of the surface, for any backend that draws those lists: the list of the instruments, the bars, the wave of what is
heard, in green, and the piano. The painter of each kind of synthesis extends this one to draw its diagram with the same
colors.
*/
public class InstrumentViewPainter
{
    protected static final int FONT_SIZE = 12;
    protected static final int SMALL_FONT_SIZE = 10;
    /// The sample of what is heard that reaches the side of its plot
    protected static final double FULL_SAMPLE = 0.5;
    protected static final double SMALLEST_PLOT = 12.0;

    protected static final ColorRgb BACKGROUND = new ColorRgb(0.08, 0.085, 0.10);
    protected static final ColorRgb PANEL = new ColorRgb(0.16, 0.17, 0.20);
    protected static final ColorRgb PANEL_LINE = new ColorRgb(0.28, 0.30, 0.35);
    protected static final ColorRgb BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    protected static final ColorRgb HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    protected static final ColorRgb EMPTY_BUTTON = new ColorRgb(0.20, 0.21, 0.24);
    protected static final ColorRgb ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    protected static final ColorRgb TEXT = new ColorRgb(0.90, 0.91, 0.93);
    protected static final ColorRgb DIM_TEXT = new ColorRgb(0.62, 0.65, 0.70);
    protected static final ColorRgb FAINT_TEXT = new ColorRgb(0.38, 0.40, 0.45);
    protected static final ColorRgb DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    protected static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    protected static final ColorRgb WHITE_KEY = new ColorRgb(0.92, 0.92, 0.90);
    protected static final ColorRgb BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    protected static final ColorRgb SOUND = new ColorRgb(0.52, 0.88, 0.56);

    protected InstrumentViewPainter()
    {
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    protected static void paintFrame(Gizmo2DDrawList out, InstrumentView view,
                                       InputGizmo2DPainter.TextMeasurer measurer)
    {
        fillArea(out, 0.0, 0.0, view.getWidth(), view.getHeight(), BACKGROUND);
        paintList(out, view, measurer);
        paintInstrumentBar(out, view, measurer);
        paintPianoBar(out, view, measurer);
        paintSound(out, view);
        paintPiano(out, view);
    }

    //= Drawing ================================================================

    protected static void fill(Gizmo2DDrawList out, PianoRollBox box, ColorRgb color)
    {
        if ( box.getWidth() > 0.0 && box.getHeight() > 0.0 ) {
            out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
        }
    }

    protected static void fillArea(Gizmo2DDrawList out, double x, double y, double width, double height, ColorRgb color)
    {
        fill(out, new PianoRollBox(x, y, width, height), color);
    }

    protected static void frame(Gizmo2DDrawList out, PianoRollBox box, double width, ColorRgb color)
    {
        fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
        fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
        fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
        fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
    }

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    protected static void addText(Gizmo2DDrawList out, String text, double left, double middle, double width,
                                  ColorRgb color, int fontSize, InputGizmo2DPainter.TextMeasurer measurer)
    {
        String shown = text;
        int length = text.length();
        while ( length > 0 && measurer.getTextWidth(shown, fontSize) > width ) {
            length--;
            shown = text.substring(0, length) + "...";
        }
        if ( length > 0 ) {
            out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(shown, fontSize), middle, shown, color, fontSize,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    protected static void addCenteredText(Gizmo2DDrawList out, String text, PianoRollBox box, ColorRgb color,
                                          int fontSize)
    {
        out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color,
            fontSize, Gizmo2DDrawList.Alignment.CENTER);
    }

    protected static ColorRgb mix(ColorRgb first, ColorRgb second, double part)
    {
        return new ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part);
    }

    protected static boolean isHovered(InstrumentView view, InstrumentViewPartKind kind, int index)
    {
        return view.getHovered().getKind() == kind && view.getHovered().getIndex() == index;
    }

    private static void paintButton(Gizmo2DDrawList out, InstrumentView view, InstrumentViewPartKind kind,
                                    String text, boolean active)
    {
        final PianoRollBox box = view.getButtonBox(kind);
        fill(out, box, active ? ACTIVE : isHovered(view, kind, -1) ? HOVERED_BUTTON : BUTTON);
        addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
    }

    /**
    A line of the diagram: a name and what it is
    */
    protected static void paintField(Gizmo2DDrawList out, PianoRollBox box, String name, String text, boolean selected,
                                     boolean pointed, InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( pointed ) {
            fill(out, box, HOVERED_BUTTON);
        }
        final double middle = box.getY() + 0.5 * box.getHeight();
        final double nameWidth = name.isEmpty() ? 0.0 : Math.min(0.5 * box.getWidth(), 88.0);
        addText(out, name, box.getX() + 4.0, middle, nameWidth - 4.0, DIM_TEXT, SMALL_FONT_SIZE, measurer);
        addText(out, text, box.getX() + 4.0 + nameWidth, middle, box.getWidth() - nameWidth - 8.0, TEXT,
            SMALL_FONT_SIZE, measurer);
        if ( selected ) {
            frame(out, box, 1.0, WHITE);
        }
    }

    //= The instruments ========================================================

    private static void paintInstrumentBar(Gizmo2DDrawList out, InstrumentView view,
                                           InputGizmo2DPainter.TextMeasurer measurer)
    {
        fillArea(out, 0.0, 0.0, view.getWidth(), InstrumentView.BAR_HEIGHT, PANEL);
        paintButton(out, view, InstrumentViewPartKind.PROGRAMS, "Programs", !view.isPercussion());
        paintButton(out, view, InstrumentViewPartKind.PERCUSSIONS, "Percussion", view.isPercussion());
        paintButton(out, view, InstrumentViewPartKind.PREVIOUS, "<", false);
        paintButton(out, view, InstrumentViewPartKind.NEXT, ">", false);
        for ( int i = 0; i < view.getTabCount(); i++ ) {
            final PianoRollBox box = view.getTabBox(i);
            final boolean active = view.getTab() == i;
            final boolean played = view.isTabPlayed(i);
            fill(out, box, active ? ACTIVE : isHovered(view, InstrumentViewPartKind.TAB, i) ? HOVERED_BUTTON :
                played ? BUTTON : EMPTY_BUTTON);
            addCenteredText(out, view.getTabText(i), box, active ? DARK_TEXT : played ? TEXT : FAINT_TEXT, FONT_SIZE);
        }
        final double left = view.getButtonBox(InstrumentViewPartKind.NEXT).getRight() + 2.0 * InstrumentView.GAP;
        addText(out, view.getInstrumentTitle(), left, 0.5 * InstrumentView.BAR_HEIGHT,
            view.getTabBox(0).getX() - left - InstrumentView.GAP, TEXT, FONT_SIZE, measurer);
    }

    private static void paintList(Gizmo2DDrawList out, InstrumentView view,
                                  InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox list = view.getListBox();
        fill(out, list, PANEL);
        for ( int i = view.getFirstRow(); i < view.getListSize(); i++ ) {
            final int index = view.getListStart() + i;
            final PianoRollBox row = view.getRowBox(index);
            if ( row.getBottom() > list.getBottom() ) {
                break;
            }
            final boolean shown = index == view.getInstrumentIndex();
            if ( shown || isHovered(view, InstrumentViewPartKind.INSTRUMENT, index) ) {
                fill(out, row, shown ? ACTIVE : HOVERED_BUTTON);
            }
            addText(out, view.getInstrumentText(index), row.getX() + InstrumentView.GAP,
                row.getY() + 0.5 * row.getHeight(), row.getWidth() - 2.0 * InstrumentView.GAP,
                shown ? DARK_TEXT : TEXT, FONT_SIZE, measurer);
        }
        fill(out, view.getListScrollBox(), EMPTY_BUTTON);
        final PianoRollBox thumb = view.getListThumbBox();
        fillArea(out, thumb.getX() + 2.0, thumb.getY() + 1.0, thumb.getWidth() - 4.0, thumb.getHeight() - 2.0,
            isHovered(view, InstrumentViewPartKind.LIST_SCROLL, -1) ? DIM_TEXT : FAINT_TEXT);
    }

    //= The piano ==============================================================

    private static void paintPianoBar(Gizmo2DDrawList out, InstrumentView view,
                                      InputGizmo2DPainter.TextMeasurer measurer)
    {
        final double top = view.getMiddle();
        final double middle = top + 0.5 * InstrumentView.BAR_HEIGHT;
        fillArea(out, 0.0, top, view.getWidth(), InstrumentView.BAR_HEIGHT, PANEL);
        fillArea(out, 0.0, top, view.getWidth(), 1.0, PANEL_LINE);
        paintButton(out, view, InstrumentViewPartKind.OCTAVE_DOWN, "<", false);
        paintButton(out, view, InstrumentViewPartKind.OCTAVE_UP, ">", false);
        final double left = view.getButtonBox(InstrumentViewPartKind.OCTAVE_UP).getRight() + InstrumentView.GAP;
        addText(out, "Z plays " + GeneralMidi.getNoteName(view.getTypingOctave()), left, middle, 80.0, TEXT, FONT_SIZE,
            measurer);
        addText(out, view.describe(), left + 86.0, middle, view.getWidth() - left - 86.0 - InstrumentView.GAP,
            DIM_TEXT, FONT_SIZE, measurer);
    }

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    private static void paintSound(Gizmo2DDrawList out, InstrumentView view)
    {
        final PianoRollBox box = view.getSoundBox();
        if ( box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT ) {
            return;
        }
        final double middle = box.getY() + 0.5 * box.getHeight();
        fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
        /// BORROW: result of `InstrumentView.getWave`; valid in this method.
        final double[] waveRef = view.getWave();
        final int first = view.getFirstShownSample();
        final double scale = (0.5 * box.getHeight() - 2.0) / FULL_SAMPLE;
        double lastX = 0.0;
        double lastY = 0.0;
        for ( int i = 0; i < InstrumentView.SHOWN_SAMPLES; i++ ) {
            final double sample = Math.max(-FULL_SAMPLE, Math.min(FULL_SAMPLE, waveRef[first + i]));
            final double x = box.getX() + box.getWidth() * i / (InstrumentView.SHOWN_SAMPLES - 1);
            final double y = middle - sample * scale;
            if ( i > 0 ) {
                out.addOverlayLine(lastX, lastY, x, y, SOUND, 1.5);
            }
            lastX = x;
            lastY = y;
        }
    }

    private static void paintPiano(Gizmo2DDrawList out, InstrumentView view)
    {
        final PianoKeyboard keyboard = view.getKeyboard();
        if ( keyboard.getBox().getHeight() < SMALLEST_PLOT || keyboard.getBox().getWidth() < SMALLEST_PLOT ) {
            return;
        }
        for ( int pass = 0; pass < 2; pass++ ) {
            for ( int key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++ ) {
                if ( GeneralMidi.isBlackKey(key) == (pass == 1) ) {
                    paintKey(out, view, key, keyboard.getKeyBox(key));
                }
            }
        }
    }

    private static void paintKey(Gizmo2DDrawList out, InstrumentView view, int key, PianoRollBox box)
    {
        final boolean black = GeneralMidi.isBlackKey(key);
        ColorRgb color = black ? BLACK_KEY : WHITE_KEY;
        if ( !view.hasSound(key) ) {
            color = mix(color, FAINT_TEXT, 0.7);
        }
        else if ( view.isSounding(key) ) {
            color = SOUND;
        }
        else if ( view.isPercussion() && key == view.getPercussionKey() ) {
            color = ACTIVE;
        }
        else if ( isHovered(view, InstrumentViewPartKind.KEY, key) ) {
            color = mix(color, ACTIVE, 0.35);
        }
        fill(out, box, color);
        if ( !black ) {
            fillArea(out, box.getRight() - 1.0, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
        }
        final String letter = view.getTypingLetter(key);
        if ( !letter.isEmpty() && box.getHeight() > 40.0 && box.getWidth() >= 8.0 ) {
            addCenteredText(out, letter, new PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                view.isSounding(key) || !black ? DARK_TEXT : DIM_TEXT, SMALL_FONT_SIZE);
        }
        if ( key % 12 == 0 && box.getHeight() > 24.0 ) {
            addCenteredText(out, GeneralMidi.getNoteName(key), new PianoRollBox(box.getX(), box.getBottom() - 15.0,
                box.getWidth(), 12.0), DARK_TEXT, SMALL_FONT_SIZE);
        }
    }
}

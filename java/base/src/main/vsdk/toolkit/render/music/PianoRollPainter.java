package vsdk.toolkit.render.music;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.gui.media.MediaPlayerBar;
import vsdk.toolkit.gui.music.pianoroll.PianoRoll;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.gui.music.pianoroll.PianoRollNote;
import vsdk.toolkit.gui.music.pianoroll.PianoRollPartKind;
import vsdk.toolkit.gui.music.pianoroll.PianoRollTrack;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Draws a `PianoRoll` in a `Gizmo2DDrawList`, in pixels from the upper left
corner of the surface, for any backend that draws those lists: the notes in
the color of their track, paler the softer they are and darker when the track
is not heard, what is heard under a white line, and over them the bars, the
mixer, the piano, the ruler and the scroll bars.
*/
public final class PianoRollPainter
{
    private static final int FONT_SIZE = 12;
    private static final int SMALL_FONT_SIZE = 10;
    private static final double PIANO_WIDTH = PianoRoll.PIANO_WIDTH;
    /// The pixels between two marks of the ruler, at least
    private static final double RULER_STEP = 64.0;
    /// The height of a key from which its name is drawn
    private static final double NAMED_KEY_HEIGHT = 9.0;

    private static final ColorRgb PANEL = new ColorRgb(0.16, 0.17, 0.20);
    private static final ColorRgb PANEL_LINE = new ColorRgb(0.28, 0.30, 0.35);
    private static final ColorRgb BUTTON = new ColorRgb(0.27, 0.29, 0.34);
    private static final ColorRgb HOVERED_BUTTON = new ColorRgb(0.36, 0.39, 0.46);
    private static final ColorRgb EMPTY_BUTTON = new ColorRgb(0.20, 0.21, 0.24);
    private static final ColorRgb ACTIVE = new ColorRgb(0.36, 0.78, 0.89);
    private static final ColorRgb MUTED = new ColorRgb(0.93, 0.47, 0.42);
    private static final ColorRgb SOLOED = new ColorRgb(0.96, 0.82, 0.36);
    private static final ColorRgb TEXT = new ColorRgb(0.90, 0.91, 0.93);
    private static final ColorRgb DIM_TEXT = new ColorRgb(0.62, 0.65, 0.70);
    private static final ColorRgb FAINT_TEXT = new ColorRgb(0.38, 0.40, 0.45);
    private static final ColorRgb DARK_TEXT = new ColorRgb(0.08, 0.09, 0.11);
    private static final ColorRgb WHITE_ROW = new ColorRgb(0.105, 0.11, 0.13);
    private static final ColorRgb BLACK_ROW = new ColorRgb(0.08, 0.085, 0.10);
    private static final ColorRgb GRID = new ColorRgb(0.17, 0.18, 0.21);
    private static final ColorRgb OCTAVE_LINE = new ColorRgb(0.22, 0.23, 0.27);
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb WHITE_KEY = new ColorRgb(0.92, 0.92, 0.90);
    private static final ColorRgb BLACK_KEY = new ColorRgb(0.12, 0.12, 0.13);
    private static final double[] STEPS = { 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0 };

    private PianoRollPainter()
    {
    }

    /**
    @param measurer measures the texts as the backend draws them
    */
    public static void paint(Gizmo2DDrawList out, PianoRoll roll, InputGizmo2DPainter.TextMeasurer measurer)
    {
        paintRows(out, roll);
        paintNotes(out, roll);
        paintPosition(out, roll);
        paintMarkers(out, roll);
        paintRuler(out, roll);
        paintKeys(out, roll, measurer);
        paintScrollBar(out, roll, PianoRollPartKind.TIME_SCROLL);
        paintScrollBar(out, roll, PianoRollPartKind.KEY_SCROLL);
        fill(out, new PianoRollBox(0.0, roll.getNotesBox().getBottom(), roll.getNotesBox().getX(),
            PianoRoll.MARKERS_HEIGHT + PianoRoll.SCROLL_SIZE), PANEL);
        addText(out, "events", PianoRoll.GAP, roll.getNotesBox().getBottom() + 0.5 * PianoRoll.MARKERS_HEIGHT,
            DIM_TEXT, SMALL_FONT_SIZE, measurer);
        paintRollBar(out, roll, measurer);
        paintMixer(out, roll, measurer);
        paintTrackBar(out, roll, measurer);
    }

    //= Drawing ================================================================

    private static void fill(Gizmo2DDrawList out, PianoRollBox box, ColorRgb color)
    {
        if ( box.getWidth() > 0.0 && box.getHeight() > 0.0 ) {
            out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
        }
    }

    private static void fillArea(Gizmo2DDrawList out, double x, double y, double width, double height, ColorRgb color)
    {
        fill(out, new PianoRollBox(x, y, width, height), color);
    }

    /**
    A text from its left side, centered on a height
    */
    private static void addText(Gizmo2DDrawList out, String text, double left, double middle, ColorRgb color,
                                int fontSize, InputGizmo2DPainter.TextMeasurer measurer)
    {
        out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(text, fontSize), middle, text, color, fontSize,
            Gizmo2DDrawList.Alignment.CENTER);
    }

    private static void addCenteredText(Gizmo2DDrawList out, String text, PianoRollBox box, ColorRgb color,
                                        int fontSize)
    {
        out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color,
            fontSize, Gizmo2DDrawList.Alignment.CENTER);
    }

    /**
    A text without its last letters, when it is wider than a place
    */
    private static String cut(String text, double width, int fontSize, InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( measurer.getTextWidth(text, fontSize) <= width ) {
            return text;
        }
        int length = text.length();
        while ( length > 0 && measurer.getTextWidth(text.substring(0, length) + "...", fontSize) > width ) {
            length--;
        }
        return length == 0 ? "" : text.substring(0, length) + "...";
    }

    private static ColorRgb mix(ColorRgb first, ColorRgb second, double part)
    {
        return new ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
            first.b() + (second.b() - first.b()) * part);
    }

    private static boolean isHovered(PianoRoll roll, PianoRollPartKind kind, int track)
    {
        return roll.getHovered().getKind() == kind && roll.getHovered().getTrack() == track;
    }

    private static void paintButton(Gizmo2DDrawList out, PianoRoll roll, PianoRollPartKind kind, String text,
                                    boolean active)
    {
        final PianoRollBox box = roll.getBox(kind, -1);
        fill(out, box, active ? ACTIVE : isHovered(roll, kind, -1) ? HOVERED_BUTTON : BUTTON);
        addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
    }

    //= The roll ===============================================================

    private static void paintRows(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox area = roll.getNotesBox();
        fill(out, area, WHITE_ROW);
        final int highest = Math.min(PianoRoll.KEY_COUNT - 1, roll.getKeyAt(area.getY()));
        final int lowest = Math.max(0, roll.getKeyAt(area.getBottom() - 0.5));
        for ( int key = lowest; key <= highest; key++ ) {
            final PianoRollBox row = new PianoRollBox(area.getX(), roll.getYOf(key), area.getWidth(),
                roll.getKeyHeight());
            if ( GeneralMidi.isBlackKey(key) ) {
                fill(out, row.clipTo(area), BLACK_ROW);
            }
            if ( key % 12 == 0 ) {
                fill(out, new PianoRollBox(area.getX(), row.getBottom() - 1.0, area.getWidth(), 1.0).clipTo(area),
                    OCTAVE_LINE);
            }
        }
        final double step = getRulerStep(roll);
        for ( int i = (int)Math.ceil(roll.getFirstSecond() / step); roll.getXOf(i * step) < area.getRight(); i++ ) {
            fill(out, new PianoRollBox(roll.getXOf(i * step), area.getY(), 1.0, area.getHeight()).clipTo(area), GRID);
        }
    }

    private static double getRulerStep(PianoRoll roll)
    {
        for ( int i = 0; i < STEPS.length; i++ ) {
            if ( STEPS[i] * roll.getSecondWidth() >= RULER_STEP ) {
                return STEPS[i];
            }
        }
        return 2.0 * STEPS[STEPS.length - 1];
    }

    private static boolean isHeard(PianoRoll roll, PianoRollNote note)
    {
        return roll.isPlaying() && note.getStart() <= roll.getPosition() && roll.getPosition() < note.getEnd();
    }

    private static void paintNotes(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox area = roll.getNotesBox();
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            final PianoRollTrack track = roll.getTrack(i);
            if ( !track.isVisible() ) {
                continue;
            }
            final double strength = roll.isAudible(i) ? 1.0 : 0.35;
            for ( int k = 0; k < track.getNoteCount(); k++ ) {
                final PianoRollNote note = track.getNote(k);
                if ( roll.getXOf(note.getStart()) >= area.getRight() ) {
                    break;
                }
                final PianoRollBox whole = roll.getNoteBox(note);
                final PianoRollBox box = whole.clipTo(area);
                if ( box.getWidth() <= 0.0 || box.getHeight() <= 0.0 ) {
                    continue;
                }
                final double part = strength * (0.5 + 0.5 * note.getVelocity() / 127.0);
                ColorRgb color = mix(WHITE_ROW, track.getColor(), part);
                if ( isHeard(roll, note) && roll.isAudible(i) ) {
                    color = mix(color, WHITE, 0.6);
                }
                final boolean marked = note.getEvent() == roll.getSelectedEvent() ||
                    isHovered(roll, PianoRollPartKind.NOTE, i) && roll.getHovered().getElement() == k;
                if ( marked ) {
                    fill(out, new PianoRollBox(whole.getX() - 2.0, whole.getY() - 2.0, whole.getWidth() + 4.0,
                        whole.getHeight() + 4.0).clipTo(area), WHITE);
                }
                // A line of the background tells apart two notes that touch each other
                final double gap = whole.getWidth() > 4.0 ? 1.0 : 0.0;
                fill(out, new PianoRollBox(whole.getX(), whole.getY() + 0.5, whole.getWidth() - gap,
                    whole.getHeight() - (whole.getHeight() > 4.0 ? 1.0 : 0.0)).clipTo(area), color);
            }
        }
    }

    private static void paintPosition(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox area = roll.getNotesBox();
        fill(out, new PianoRollBox(roll.getXOf(roll.getPosition()) - 0.75, area.getY(), 1.5,
            area.getHeight()).clipTo(area), WHITE);
    }

    private static void paintMarkers(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox area = roll.getBox(PianoRollPartKind.MARKERS, -1);
        fill(out, area, BLACK_ROW);
        fillArea(out, area.getX(), area.getY(), area.getWidth(), 1.0, PANEL_LINE);
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            final PianoRollTrack track = roll.getTrack(i);
            if ( !track.isVisible() ) {
                continue;
            }
            for ( int k = 0; k < track.getMarkerCount(); k++ ) {
                final double x = roll.getXOf(track.getMarker(k).getTime());
                if ( x > area.getRight() ) {
                    break;
                }
                final boolean marked = track.getMarker(k).getEvent() == roll.getSelectedEvent() ||
                    isHovered(roll, PianoRollPartKind.MARKER, i) && roll.getHovered().getElement() == k;
                final double half = marked ? 2.5 : 1.0;
                fill(out, new PianoRollBox(x - half, area.getY() + 4.0, 2.0 * half, area.getHeight() - 7.0)
                    .clipTo(area), marked ? WHITE : track.getColor());
            }
        }
    }

    private static void paintRuler(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox box = roll.getBox(PianoRollPartKind.RULER, -1);
        fillArea(out, 0.0, box.getY(), roll.getWidth(), box.getHeight(), PANEL);
        final double step = getRulerStep(roll);
        for ( int i = (int)Math.ceil(roll.getFirstSecond() / step); roll.getXOf(i * step) < box.getRight(); i++ ) {
            final double x = roll.getXOf(i * step);
            fillArea(out, x, box.getBottom() - 6.0, 1.0, 6.0, DIM_TEXT);
            // A text that the right side would cut is left out
            if ( x + 40.0 < roll.getWidth() ) {
                out.addOverlayLabel(x + 3.0, box.getBottom() - 4.0, getRulerText(i * step, step), DIM_TEXT,
                    SMALL_FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
            }
        }
        final double x = roll.getXOf(roll.getPosition());
        if ( x >= box.getX() - 1.0 && x <= box.getRight() ) {
            out.addOverlayPolygon(new double[] { x - 5.0, x + 5.0, x },
                new double[] { box.getBottom() - 8.0, box.getBottom() - 8.0, box.getBottom() }, WHITE);
        }
    }

    private static String getRulerText(double second, double step)
    {
        final String text = MediaPlayerBar.formatTime(second);
        return step < 1.0 ? text : text.substring(0, text.length() - 3);
    }

    /**
    The piano, with the name of each C, and the names that the percussion gives to
    the keys; the keys that are heard have the color of their track
    */
    private static void paintKeys(Gizmo2DDrawList out, PianoRoll roll, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox area = roll.getBox(PianoRollPartKind.KEYS, -1);
        final double piano = area.getRight() - PIANO_WIDTH;
        fill(out, area, PANEL);
        fillArea(out, piano, area.getY(), PIANO_WIDTH, area.getHeight(), WHITE_KEY);
        final int highest = Math.min(PianoRoll.KEY_COUNT - 1, roll.getKeyAt(area.getY()));
        final int lowest = Math.max(0, roll.getKeyAt(area.getBottom() - 0.5));
        for ( int key = lowest; key <= highest; key++ ) {
            final PianoRollBox row = new PianoRollBox(piano, roll.getYOf(key), PIANO_WIDTH, roll.getKeyHeight());
            final boolean black = GeneralMidi.isBlackKey(key);
            final int track = findTrackHeard(roll, key);
            if ( black || track >= 0 ) {
                fill(out, new PianoRollBox(row.getX(), row.getY(), black ? 0.6 * PIANO_WIDTH : PIANO_WIDTH,
                    row.getHeight()).clipTo(area), track >= 0 ? roll.getTrack(track).getColor() : BLACK_KEY);
            }
            else {
                fill(out, new PianoRollBox(piano, row.getBottom() - 0.5, PIANO_WIDTH, 0.5).clipTo(area), DIM_TEXT);
            }
            final double middle = row.getY() + 0.5 * row.getHeight();
            if ( middle < area.getY() + 5.0 || middle > area.getBottom() - 5.0 ) {
                continue;
            }
            if ( key % 12 == 0 ) {
                final String name = GeneralMidi.getNoteName(key);
                addText(out, name, area.getRight() - 3.0 - measurer.getTextWidth(name, SMALL_FONT_SIZE), middle,
                    DARK_TEXT, SMALL_FONT_SIZE, measurer);
            }
            if ( piano > 0.0 && roll.getKeyHeight() >= NAMED_KEY_HEIGHT ) {
                addText(out, cut(getKeyName(roll, key), piano - 6.0, SMALL_FONT_SIZE, measurer), 4.0, middle, DIM_TEXT,
                    SMALL_FONT_SIZE, measurer);
            }
        }
    }

    private static String getKeyName(PianoRoll roll, int key)
    {
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            if ( roll.getTrack(i).isVisible() && roll.getTrack(i).hasKeyNames() ) {
                return roll.getTrack(i).getKeyName(key);
            }
        }
        return "";
    }

    private static int findTrackHeard(PianoRoll roll, int key)
    {
        if ( !roll.isPlaying() ) {
            return -1;
        }
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            final PianoRollTrack track = roll.getTrack(i);
            if ( !track.isVisible() || !roll.isAudible(i) ) {
                continue;
            }
            for ( int k = 0; k < track.getNoteCount() && track.getNote(k).getStart() <= roll.getPosition(); k++ ) {
                if ( track.getNote(k).getKey() == key && isHeard(roll, track.getNote(k)) ) {
                    return i;
                }
            }
        }
        return -1;
    }

    private static void paintScrollBar(Gizmo2DDrawList out, PianoRoll roll, PianoRollPartKind kind)
    {
        fill(out, roll.getBox(kind, -1), EMPTY_BUTTON);
        final PianoRollBox thumb = roll.getThumbBox(kind);
        fillArea(out, thumb.getX() + 1.0, thumb.getY() + 2.0, thumb.getWidth() - 2.0, thumb.getHeight() - 4.0,
            isHovered(roll, kind, -1) ? DIM_TEXT : FAINT_TEXT);
    }

    /**
    The buttons that play and zoom, the time, and what is under the pointer
    */
    private static void paintRollBar(Gizmo2DDrawList out, PianoRoll roll, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox bar = roll.getRollBarBox();
        final double middle = bar.getY() + 0.5 * PianoRoll.ROLL_BAR_HEIGHT;
        fill(out, bar, PANEL);
        fillArea(out, 0.0, bar.getY(), bar.getWidth(), 1.0, PANEL_LINE);
        paintButton(out, roll, PianoRollPartKind.PLAY, "", roll.isPlaying());
        paintPlaySign(out, roll);
        paintButton(out, roll, PianoRollPartKind.STOP, "", false);
        final PianoRollBox stop = roll.getBox(PianoRollPartKind.STOP, -1);
        fillArea(out, stop.getX() + 0.5 * stop.getWidth() - 5.0, middle - 5.0, 10.0, 10.0, TEXT);
        final String time = MediaPlayerBar.formatTime(roll.getPosition()) + " / " +
            MediaPlayerBar.formatTime(roll.getDuration());
        addText(out, time, 86.0, middle, roll.isPaused() ? SOLOED : TEXT, FONT_SIZE, measurer);
        addText(out, "time", 222.0, middle, DIM_TEXT, SMALL_FONT_SIZE, measurer);
        paintButton(out, roll, PianoRollPartKind.TIME_ZOOM_OUT, "-", false);
        paintButton(out, roll, PianoRollPartKind.TIME_ZOOM_IN, "+", false);
        addText(out, "keys", 318.0, middle, DIM_TEXT, SMALL_FONT_SIZE, measurer);
        paintButton(out, roll, PianoRollPartKind.KEY_ZOOM_OUT, "-", false);
        paintButton(out, roll, PianoRollPartKind.KEY_ZOOM_IN, "+", false);
        paintButton(out, roll, PianoRollPartKind.FIT, "Fit", false);
        paintButton(out, roll, PianoRollPartKind.FOLLOW, "Follow", roll.isFollowing());
        final PianoRollBox output = roll.getBox(PianoRollPartKind.OUTPUT, -1);
        if ( output.getWidth() > 0.0 ) {
            paintButton(out, roll, PianoRollPartKind.OUTPUT,
                cut(roll.getOutputName(), output.getWidth() - 2.0 * PianoRoll.GAP, FONT_SIZE, measurer), false);
        }
        final double left = output.getRight() + PianoRoll.GAP;
        addText(out, cut(roll.describe(roll.getHovered()), bar.getWidth() - left - PianoRoll.GAP, FONT_SIZE, measurer),
            left, output.getY() + 0.5 * output.getHeight(), TEXT, FONT_SIZE, measurer);
    }

    private static void paintPlaySign(Gizmo2DDrawList out, PianoRoll roll)
    {
        final PianoRollBox box = roll.getBox(PianoRollPartKind.PLAY, -1);
        final double x = box.getX() + 0.5 * box.getWidth();
        final double y = box.getY() + 0.5 * box.getHeight();
        if ( roll.isPlaying() ) {
            fillArea(out, x - 5.0, y - 6.0, 4.0, 12.0, DARK_TEXT);
            fillArea(out, x + 1.0, y - 6.0, 4.0, 12.0, DARK_TEXT);
            return;
        }
        out.addOverlayPolygon(new double[] { x - 5.0, x + 7.0, x - 5.0 }, new double[] { y - 7.0, y, y + 7.0 }, TEXT);
    }

    //= The tracks =============================================================

    private static void paintTrackBar(Gizmo2DDrawList out, PianoRoll roll, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox bar = roll.getTrackPanelBox();
        fill(out, bar, PANEL);
        paintButton(out, roll, PianoRollPartKind.SHOW_ALL, "All", false);
        paintButton(out, roll, PianoRollPartKind.SHOW_NONE, "None", false);
        double right = 0.0;
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            final PianoRollTrack track = roll.getTrack(i);
            final PianoRollBox box = roll.getBox(PianoRollPartKind.TRACK, i);
            final boolean hovered = isHovered(roll, PianoRollPartKind.TRACK, i);
            ColorRgb color = hovered ? HOVERED_BUTTON : BUTTON;
            ColorRgb text = DIM_TEXT;
            if ( track.isEmpty() ) {
                color = EMPTY_BUTTON;
                text = FAINT_TEXT;
            }
            else if ( track.isVisible() ) {
                color = hovered ? mix(track.getColor(), WHITE, 0.4) : track.getColor();
                text = DARK_TEXT;
            }
            fill(out, box, color);
            if ( !track.isEmpty() && !track.isVisible() ) {
                fillArea(out, box.getX(), box.getBottom() - 3.0, box.getWidth(), 3.0, track.getColor());
            }
            addCenteredText(out, String.valueOf(track.getNumber()), box, text, FONT_SIZE);
            right = box.getRight();
        }
        final double left = right + 2.0 * PianoRoll.GAP;
        addText(out, cut(roll.getTitle(), bar.getWidth() - left - PianoRoll.GAP, FONT_SIZE, measurer), left,
            0.5 * bar.getHeight(), TEXT, FONT_SIZE, measurer);
    }

    private static void paintMixer(Gizmo2DDrawList out, PianoRoll roll, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollBox panel = roll.getMixerPanelBox();
        fill(out, panel, PANEL);
        for ( int i = 0; i < roll.getTrackCount(); i++ ) {
            final PianoRollBox strip = roll.getStripBox(i);
            if ( strip.getWidth() > 0.0 && strip.getRight() > 0.0 && strip.getX() < roll.getWidth() ) {
                paintStrip(out, roll, i, strip, measurer);
            }
        }
        fillArea(out, 0.0, panel.getY(), panel.getWidth(), 1.0, PANEL_LINE);
        if ( roll.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight() > 0.0 ) {
            paintScrollBar(out, roll, PianoRollPartKind.MIXER_SCROLL);
        }
    }

    private static void paintStrip(Gizmo2DDrawList out, PianoRoll roll, int index, PianoRollBox strip,
                                   InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollTrack track = roll.getTrack(index);
        final PianoRollBox mute = roll.getBox(PianoRollPartKind.MUTE, index);
        final PianoRollBox number = new PianoRollBox(strip.getX() + PianoRoll.GAP, mute.getY(), 22.0, mute.getHeight());
        final boolean audible = roll.isAudible(index);
        fill(out, number, audible ? track.getColor() : mix(PANEL, track.getColor(), 0.35));
        addCenteredText(out, String.valueOf(track.getNumber()), number, DARK_TEXT, FONT_SIZE);
        addText(out, cut(track.getName(), mute.getX() - number.getRight() - 8.0, FONT_SIZE, measurer),
            number.getRight() + 4.0, number.getY() + 0.5 * number.getHeight(), audible ? TEXT : DIM_TEXT, FONT_SIZE,
            measurer);
        paintSwitch(out, roll, PianoRollPartKind.MUTE, index, "M", track.isMuted() ? MUTED : null);
        paintSwitch(out, roll, PianoRollPartKind.SOLO, index, "S", track.isSoloed() ? SOLOED : null);
        final int volume = track.getVolumeAt(roll.getPosition());
        final int pan = track.getPanAt(roll.getPosition());
        paintSlider(out, roll, PianoRollPartKind.VOLUME, index, volume, 0, measurer);
        paintSlider(out, roll, PianoRollPartKind.PAN, index, pan, 64, measurer);
        fillArea(out, strip.getRight() - 1.0, strip.getY() + 4.0, 1.0, strip.getHeight() - 8.0, PANEL_LINE);
    }

    private static void paintSwitch(Gizmo2DDrawList out, PianoRoll roll, PianoRollPartKind kind, int track, String text,
                                    ColorRgb active)
    {
        final PianoRollBox box = roll.getBox(kind, track);
        fill(out, box, active != null ? active : isHovered(roll, kind, track) ? HOVERED_BUTTON : BUTTON);
        addCenteredText(out, text, box, active != null ? DARK_TEXT : TEXT, FONT_SIZE);
    }

    /**
    A slider filled from its neutral value, and its value: in the color of the
    active things when the user set it, and it does not follow the music
    */
    private static void paintSlider(Gizmo2DDrawList out, PianoRoll roll, PianoRollPartKind kind, int index, int value,
                                    int neutral, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final PianoRollTrack track = roll.getTrack(index);
        final PianoRollBox box = roll.getBox(kind, index);
        final double middle = box.getY() + 0.5 * box.getHeight();
        final double from = box.getX() + box.getWidth() * neutral / 127.0;
        final double to = box.getX() + box.getWidth() * value / 127.0;
        final boolean isPan = kind == PianoRollPartKind.PAN;
        final boolean own = (isPan ? track.getPan() : track.getVolume()) != PianoRollTrack.OF_THE_MUSIC;
        addText(out, isPan ? "Pan" : "Vol", roll.getStripBox(index).getX() + PianoRoll.GAP, middle, DIM_TEXT,
            SMALL_FONT_SIZE, measurer);
        fillArea(out, box.getX(), middle - 2.0, box.getWidth(), 4.0, EMPTY_BUTTON);
        fillArea(out, Math.min(from, to), middle - 2.0, Math.abs(to - from), 4.0, own ? ACTIVE : DIM_TEXT);
        fillArea(out, to - 3.0, middle - 6.0, 6.0, 12.0, isHovered(roll, kind, index) ? WHITE : TEXT);
        final PianoRollBox place = roll.getBox(isPan ? PianoRollPartKind.PAN_VALUE :
            PianoRollPartKind.VOLUME_VALUE, index);
        addCenteredText(out, isPan ? getPanText(value) : String.valueOf(value), place, own ? ACTIVE : DIM_TEXT,
            SMALL_FONT_SIZE);
    }

    /**
    How far a pan is from the center: `C`, `L 20`, `R 63`
    */
    private static String getPanText(int pan)
    {
        if ( pan == 64 ) {
            return "C";
        }
        return pan < 64 ? "L " + (64 - pan) : "R " + (pan - 64);
    }
}

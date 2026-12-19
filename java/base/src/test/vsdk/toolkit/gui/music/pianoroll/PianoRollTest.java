package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.media.music.FakeSoundDevice;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventController;
import vsdk.toolkit.media.music.MidiDeviceOutput;
import vsdk.toolkit.media.music.MidiOutput;
import vsdk.toolkit.media.music.MidiPlayer;
import vsdk.toolkit.media.music.MidiPlayerState;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiSynthesizer;
import vsdk.toolkit.media.music.MidiTrack;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.music.PianoRollPainter;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of PianoRoll, MidiPianoRollTracks, PianoRollController and PianoRollPainter.
*/
class PianoRollTest
{
    private static final class SilentSynthesizer implements MidiSynthesizer
    {
        @Override
        public void reset(int sampleRate)
        {
        }

        @Override
        public void processEvent(MidiEvent event)
        {
        }

        @Override
        public void setChannelAudible(int channel, boolean inAudible)
        {
        }

        @Override
        public void render(short[] samples, int firstFrame, int frames)
        {
        }
    }

    private static final class LastPicked implements PianoRollListener
    {
        int event = -1;
        int requests = 0;

        @Override
        public void eventPicked(int inEvent)
        {
            event = inEvent;
        }

        @Override
        public void outputsRequested()
        {
            requests++;
        }
    }

    private static final class WideText implements InputGizmo2DPainter.TextMeasurer
    {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return text.length() * fontSize / 2;
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return fontSize;
        }
    }

    /**
    At 100 ticks in a second, 20 seconds: a guitar in the channel 1 with a volume that changes, and a drum in the 10
    */
    private static MidiSequence sequence()
    {
        MidiTrack track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 0, 30, 0));
        track.addEvent(MidiEvent.ofController(100, 0, MidiEventController.VOLUME, 90));
        track.addEvent(MidiEvent.ofChannel(200, MidiEventCommand.NOTE_ON, 0, 60, 100));
        track.addEvent(MidiEvent.ofChannel(300, MidiEventCommand.NOTE_OFF, 0, 60, 0));
        track.addEvent(MidiEvent.ofChannel(400, MidiEventCommand.NOTE_ON, 9, 38, 100));
        track.addEvent(MidiEvent.ofChannel(2000, MidiEventCommand.NOTE_OFF, 9, 38, 0));
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        tracks.add(track);
        return new MidiSequence(MidiSequence.ONE_TRACK, 50, tracks);
    }

    private static PianoRoll rollOf(double width)
    {
        final PianoRoll roll = new PianoRoll(MidiPianoRollTracks.tracksOf(sequence()), 20.0, "D_TEST", 0.0);
        roll.reshape(width, 600.0);
        return roll;
    }

    private static MouseEvent mouseAt(double x, double y)
    {
        MouseEvent e = new MouseEvent();
        e.setX((int)Math.round(x));
        e.setY((int)Math.round(y));
        e.setButton(MouseEvent.BUTTON1);
        return e;
    }

    private static void click(PianoRollController controller, double x, double y)
    {
        controller.processMousePressedEvent(mouseAt(x, y));
        controller.processMouseReleasedEvent(mouseAt(x, y));
    }

    private static void clickOn(PianoRollController controller, PianoRollPartKind kind, int track)
    {
        final PianoRollBox box = controller.getRoll().getBox(kind, track);
        click(controller, box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight());
    }

    @Test
    void makesATrackOfEachChannel()
    {
        // Action
        final ArrayList<PianoRollTrack> tracks = MidiPianoRollTracks.tracksOf(sequence());

        // Assert
        expectEq(16, tracks.size());
        expectEq("Distortion Guitar", tracks.get(0).getName());
        expectEq(1, tracks.get(0).getNumber());
        expectEq(1, tracks.get(0).getNoteCount());
        expectNear(2.0, tracks.get(0).getNote(0).getStart(), 1.0e-9);
        expectNear(3.0, tracks.get(0).getNote(0).getEnd(), 1.0e-9);
        expectEq(2, tracks.get(0).getNote(0).getEvent());
        expectEq(2, tracks.get(0).getMarkerCount());
        expectEq(100, tracks.get(0).getVolumeAt(0.5));
        expectEq(90, tracks.get(0).getVolumeAt(1.0));
        expectTrue(tracks.get(1).isEmpty());
        expectEq("Percussion", tracks.get(9).getName());
        expectEq("Acoustic Snare", tracks.get(9).getKeyName(38));
    }

    @Test
    void placesItsPartsWithoutOverlaps()
    {
        // Arrange
        final PianoRoll wide = rollOf(1200.0);
        final PianoRoll narrow = rollOf(250.0);

        // Action and assert: the strips fill the width, or scroll when they do not fit
        expectEq(2, wide.getStripCount());
        expectNear(0.0, wide.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight(), 1.0e-9);
        expectGt(narrow.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight(), 0.0);
        narrow.moveMixer(1000.0);
        expectNear(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);
        final PianoRollBox note = wide.getNoteBox(wide.getTrack(0).getNote(0));
        final PianoRollPart found = wide.findPart(note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
        expectTrue(found.getKind() == PianoRollPartKind.NOTE);
        expectEq(0, found.getTrack());
        expectNear(wide.getSecondSize(), note.getWidth(), 1.0e-9);
        expectEq(60, wide.getKeyAt(note.getX(), note.getY() + 0.5 * note.getHeight()));
        expectTrue(wide.findPart(-5.0, -5.0).getKind() == PianoRollPartKind.NONE);
    }

    @Test
    void zoomsAroundTheSecondThatStays()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        roll.zoomTime(4.0, 0.0);
        roll.setFirstSecond(8.0);
        final double before = roll.getPlaceOf(10.0);

        // Action
        roll.zoomTime(1.5, 10.0);

        // Assert
        expectNear(before, roll.getPlaceOf(10.0), 1.0e-6);
        roll.fit();
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);
        expectNear(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondSize(), 1.0e-6);
    }

    @Test
    void playsMixesAndPicksWithTheMouse()
    {
        // Arrange
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiPlayer player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", new SilentSynthesizer(), device));
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, player);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);

        // Action and assert: play and pause
        clickOn(controller, PianoRollPartKind.PLAY, -1);
        expectTrue(player.getState() == MidiPlayerState.PLAYING);
        expectTrue(controller.isAnimated());
        device.play(52);
        controller.update();
        expectNear(1.0, roll.getPosition(), 0.03);
        clickOn(controller, PianoRollPartKind.PLAY, -1);
        expectTrue(roll.isPaused());

        // The mixer
        clickOn(controller, PianoRollPartKind.VOLUME, 0);
        expectNear(63.5, player.getVolume(0), 1.0);
        clickOn(controller, PianoRollPartKind.VOLUME_VALUE, 0);
        expectEq(MidiPlayer.OF_THE_SEQUENCE, player.getVolume(0));
        clickOn(controller, PianoRollPartKind.SOLO, 9);
        expectFalse(player.isAudible(0));
        expectTrue(player.isAudible(9));
        clickOn(controller, PianoRollPartKind.MUTE, 9);
        expectFalse(player.isAudible(9));

        // The tracks that are shown, and a note
        clickOn(controller, PianoRollPartKind.TRACK, 9);
        expectFalse(roll.getTrack(9).isVisible());
        final PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
        click(controller, note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
        expectEq(2, picked.event);
        expectEq(2, roll.getSelectedEvent());
        clickOn(controller, PianoRollPartKind.STOP, -1);
        expectTrue(player.getState() == MidiPlayerState.STOPPED);
        controller.dispose();
    }

    private static void expectPaintsInside(PianoRoll roll)
    {
        final Gizmo2DDrawList list = new Gizmo2DDrawList();
        PianoRollPainter.paint(list, roll, new WideText());
        boolean inside = true;
        int polygons = 0;
        final List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        for ( int i = 0; i < primitives.size(); i++ ) {
            final Gizmo2DDrawList.Primitive primitive = primitives.get(i);
            if ( primitive.getKind() != Gizmo2DDrawList.Kind.POLYGON ) {
                continue;
            }
            polygons++;
            for ( int k = 0; k < primitive.getNumberOfVertices(); k++ ) {
                inside = inside && primitive.getX(k) >= -1.0 && primitive.getX(k) <= roll.getWidth() + 1.0 &&
                    primitive.getY(k) >= -1.0 && primitive.getY(k) <= roll.getHeight() + 1.0;
            }
        }
        expectGt(polygons, 100);
        expectTrue(inside);
    }

    @Test
    void paintsInsideTheSurface()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);

        // Action / Assert
        expectPaintsInside(roll);
    }

    @Test
    void paintsTheFallingNotesInsideTheSurface()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        roll.setVertical(true);
        roll.setPlayback(2.5, true, false);
        roll.setPointer(699.0, 1.0);
        roll.setHovered(new PianoRollPart(PianoRollPartKind.KEYS, -1, 60));

        // Action / Assert
        expectPaintsInside(roll);
        expectEq("C4: Hi Bongo", roll.getPointerText());
    }

    @Test
    void theCheckBoxChangesTheLayout()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);

        // Action / Assert
        clickOn(controller, PianoRollPartKind.VERTICAL_LAYOUT, -1);
        expectTrue(roll.isVertical());
        expectTrue(roll.isFollowing());
        clickOn(controller, PianoRollPartKind.VERTICAL_LAYOUT, -1);
        expectFalse(roll.isVertical());
    }

    @Test
    void theNotesFallToTheirKeys()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        roll.setVertical(true);

        // Action
        roll.setPlayback(2.0, true, false);

        // Assert
        final PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
        final PianoRollBox piano = roll.getBox(PianoRollPartKind.KEYS, -1);
        expectNear(piano.getY(), note.getBottom(), 1.0e-6);
        expectNear(roll.getSecondSize(), note.getHeight(), 1.0e-6);
        final PianoRollPart heard = roll.findPart(note.getX() + 0.5 * note.getWidth(), piano.getBottom() - 3.0);
        expectEq(PianoRollPartKind.KEYS, heard.getKind());
        expectEq(60, heard.getElement());
    }

    @Test
    void theKeysOfThePianoDoNotOverlap()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        roll.setVertical(true);

        // Action / Assert
        for ( int octave = 48; octave <= 60; octave += 12 ) {
            final int[] whites = { 0, 2, 4, 5, 7, 9, 11, 12 };
            for ( int i = 0; i + 1 < whites.length; i++ ) {
                expectNear(roll.getPianoKeyBox(octave + whites[i]).getRight(),
                    roll.getPianoKeyBox(octave + whites[i + 1]).getX(), 1.0e-6);
            }
        }
        final PianoRollBox black = roll.getPianoKeyBox(61);
        expectEq(61, roll.findPart(black.getX() + 0.5 * black.getWidth(), black.getY() + 3.0).getElement());
    }

    @Test
    void draggingTheFallingNotesMovesTheMusic()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        roll.setVertical(true);
        final PianoRollController controller = new PianoRollController(roll, null);
        final int x = (int)roll.getNotesBox().getX() + 3;
        final int y = (int)roll.getNotesBox().getY() + 10;

        // Action
        controller.processMousePressedEvent(mouseAt(x, y));
        controller.processMouseDraggedEvent(mouseAt(x, y + 100.0));
        controller.processMouseReleasedEvent(mouseAt(x, y + 100.0));

        // Assert
        expectNear(100.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
        expectNear(roll.getPosition(), roll.getFirstSecond(), 1.0e-6);
        roll.moveThumb(PianoRollPartKind.TIME_SCROLL, 0.0);
        expectNear(20.0, roll.getFirstSecond(), 1.0e-6);
    }

    @Test
    void theNameOfADrumIsShownOnlyBesideThePointer()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.setVertical(true);
        roll.setPlayback(4.0, false, false);
        final PianoRollBox drum = roll.getNoteBox(roll.getTrack(9).getNote(0));

        // Action / Assert
        expectEq("", roll.getPointerText());
        expectTrue(controller.processMouseMovedEvent(mouseAt(drum.getX() + 3.0, drum.getBottom() - 10.0)));
        expectEq("Acoustic Snare", roll.getPointerText());
        expectTrue(controller.processMouseExitedEvent());
        expectEq("", roll.getPointerText());
        roll.setVertical(false);
        roll.setHovered(new PianoRollPart(PianoRollPartKind.NOTE, 9, 0));
        expectEq("", roll.getPointerText());
    }

    @Test
    void aSelectedEventIsSeenAmongTheFallingNotes()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.setVertical(true);
        roll.setPlayback(19.0, false, false);

        // Action
        controller.selectEvent(2);

        // Assert
        expectNear(roll.getPosition(), roll.getFirstSecond(), 1.0e-9);
        expectTrue(roll.getNoteBox(roll.getTrack(0).getNote(0)).getBottom() > roll.getNotesBox().getY());
        expectTrue(roll.getNoteBox(roll.getTrack(0).getNote(0)).getY() < roll.getNotesBox().getBottom());
    }

    private static MidiOutput outputOf(String name, FakeSoundDevice device)
    {
        return new MidiDeviceOutput(name, new SilentSynthesizer(), device);
    }

    @Test
    void asksForTheOutputsAndGoesFromOneToAnother()
    {
        // Arrange
        final FakeSoundDevice inner = new FakeSoundDevice(true);
        final FakeSoundDevice port = new FakeSoundDevice(true);
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll,
            new MidiPlayer(sequence(), outputOf("inner", inner)));
        final LastPicked listener = new LastPicked();
        controller.setListener(listener);
        final ArrayList<MidiOutput> outputs = new ArrayList<MidiOutput>();
        outputs.add(outputOf("inner", inner));
        final ArrayList<MidiOutput> all = new ArrayList<MidiOutput>(outputs);
        all.add(outputOf("port", port));

        // Action and assert: with one output, the listener is asked for the other ones
        controller.setOutputs(outputs);
        expectEq("inner", roll.getOutputName());
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq(1, listener.requests);
        controller.refuseOutputs("not here");
        expectEq("not here", roll.describe(new PianoRollPart(PianoRollPartKind.OUTPUT, -1, -1)));
        expectEq("not here", roll.describe(new PianoRollPart(PianoRollPartKind.NONE, -1, -1)));
        expectEq("not here", roll.describe(new PianoRollPart(PianoRollPartKind.MIXER, -1, -1)));
        expectFalse(controller.hasMoreOutputs());
        controller.setOutputs(all);
        expectEq(0, controller.getSelectedOutput());
        expectEq("port", controller.getOutputName(1));
        controller.playOrPause();
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq("port", roll.getOutputName());
        expectFalse(inner.isOpen());
        expectTrue(port.isOpen());
        expectEq(1, listener.requests);
        // After the last one, the listener is asked while it may know others, and then the first one comes
        controller.setMoreOutputs(true);
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq(2, listener.requests);
        expectEq("port", roll.getOutputName());
        controller.setMoreOutputs(false);
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq("inner", roll.getOutputName());
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq(2, listener.requests);
        // The port is disconnected
        controller.setOutputs(outputs);
        expectEq("inner", roll.getOutputName());
        expectTrue(inner.isOpen());
        controller.dispose();
    }

    @Test
    void theOutputGoesToASecondRowInANarrowRoll()
    {
        // Arrange
        final PianoRoll wide = rollOf(1200.0);
        final PianoRoll narrow = rollOf(590.0);

        // Action
        wide.setOutputName("inner");
        narrow.setOutputName("inner");
        final PianoRollBox outputOfTheWide = wide.getBox(PianoRollPartKind.OUTPUT, -1);
        final PianoRollBox outputOfTheNarrow = narrow.getBox(PianoRollPartKind.OUTPUT, -1);

        // Assert
        expectNear(wide.getBox(PianoRollPartKind.PLAY, -1).getY(), outputOfTheWide.getY(), 1.0e-9);
        expectNear(narrow.getBox(PianoRollPartKind.PLAY, -1).getY() + PianoRoll.ROLL_BAR_HEIGHT,
            outputOfTheNarrow.getY(), 1.0e-9);
        expectTrue(outputOfTheNarrow.getRight() < narrow.getWidth());
        expectNear(narrow.getRollBarBox().getBottom() + PianoRoll.RULER_HEIGHT, narrow.getNotesBox().getY(), 1.0e-9);
    }
}

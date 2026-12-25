package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.KeyEvent;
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

    private static KeyEvent keyOf(int keycode)
    {
        final KeyEvent e = new KeyEvent();
        e.setKeycode(keycode);
        return e;
    }

    private static MouseEvent wheelAt(double x, double y, int clicks, int modifiers)
    {
        final MouseEvent e = mouseAt(x, y);
        e.setClicks(clicks);
        e.setModifiers(modifiers);
        return e;
    }

    /**
    Where a key of the roll starts, along the keys
    */
    private static double placeOfKey(PianoRoll roll, int key)
    {
        final PianoRollBox box = roll.getKeyBox(key, roll.getNotesBox());
        return roll.isVertical() ? box.getX() : box.getY();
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

    @Test
    void theKeyboardPlaysAndMovesTheMusicInTheHorizontalLayout()
    {
        // Arrange: a zoom that shows less than five seconds
        final SilentSynthesizer synthesizer = new SilentSynthesizer();
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiDeviceOutput output = new MidiDeviceOutput("test", synthesizer, device);
        final MidiPlayer player = new MidiPlayer(sequence(), output);
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, player);
        roll.zoomTime(4.0, 0.0);
        final double key = placeOfKey(roll, 60);

        // Action and assert: play and pause
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_SPACE)));
        expectTrue(player.getState() == MidiPlayerState.PLAYING);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_SPACE)));
        expectTrue(player.getState() == MidiPlayerState.PAUSED);

        // A second forward and backward, which are always seen
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_RIGHT)));
        expectNear(1.0, roll.getPosition(), 0.03);
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);
        roll.setFirstSecond(8.0);
        click(controller, roll.getPlaceOf(10.0), roll.getBox(PianoRollPartKind.RULER, -1).getY() + 5.0);
        roll.setFirstSecond(0.0);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_LEFT)));
        expectNear(9.0, roll.getPosition(), 0.03);
        expectNear(roll.getPosition() - 0.5 * roll.getTimeSpan(), roll.getFirstSecond(), 1.0e-6);

        // The keys, up and down
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_UP)));
        expectNear(key + 40.0, placeOfKey(roll, 60), 1.0e-6);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_DOWN)));
        expectNear(key, placeOfKey(roll, 60), 1.0e-6);

        // The zoom, and the start
        final double size = roll.getSecondSize();
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_EQUALS)));
        expectNear(1.25 * size, roll.getSecondSize(), 1.0e-6);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_MINUS)));
        expectNear(size, roll.getSecondSize(), 1.0e-6);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_HOME)));
        expectTrue(player.getState() == MidiPlayerState.STOPPED);
        expectNear(0.0, roll.getPosition(), 1.0e-9);
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);
        expectFalse(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_ESC)));
        controller.dispose();
    }

    @Test
    void theArrowsFollowTheVerticalLayout()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.setVertical(true);
        final double key = placeOfKey(roll, 60);

        // Action and assert: the time goes up
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_UP)));
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_UP)));
        expectNear(2.0, roll.getPosition(), 1.0e-9);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_DOWN)));
        expectNear(1.0, roll.getPosition(), 1.0e-9);
        expectNear(1.0, roll.getFirstSecond(), 1.0e-9);

        // The keys go to the sides
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_LEFT)));
        expectNear(key + 40.0, placeOfKey(roll, 60), 1.0e-6);
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_RIGHT)));
        expectNear(key, placeOfKey(roll, 60), 1.0e-6);
    }

    @Test
    void withoutAPlayerNothingSounds()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.setOutputName("inner");

        // Action
        controller.playOrPause();
        controller.selectOutput(0);
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        controller.requestOutputs();
        click(controller, roll.getPlaceOf(5.0), roll.getBox(PianoRollPartKind.RULER, -1).getY() + 5.0);
        controller.update();
        clickOn(controller, PianoRollPartKind.STOP, -1);
        controller.dispose();
        clickOn(controller, PianoRollPartKind.VOLUME, 0);
        clickOn(controller, PianoRollPartKind.PAN, 0);
        clickOn(controller, PianoRollPartKind.SOLO, 0);

        // Assert: the mixer still keeps what is chosen
        expectFalse(controller.isAnimated());
        expectFalse(roll.isPlaying());
        expectNear(0.0, roll.getPosition(), 1.0e-9);
        expectEq(0, controller.getOutputCount());
        expectEq(-1, controller.getSelectedOutput());
        expectNear(63.5, roll.getTrack(0).getVolume(), 1.0);
        expectNear(63.5, roll.getTrack(0).getPan(), 1.0);
        expectFalse(roll.isAudible(9));
    }

    @Test
    void theWheelZoomsAndScrollsWhatIsUnderIt()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        final PianoRollBox notes = roll.getNotesBox();
        final double x = notes.getX() + 500.0;
        final double y = notes.getY() + 200.0;

        // Action and assert: over the notes, the time that is under the pointer stays
        final double second = roll.getSecondAt(x, y);
        final double secondSize = roll.getSecondSize();
        expectFalse(controller.processMouseWheelEvent(wheelAt(x, y, 0, 0)));
        expectTrue(controller.processMouseWheelEvent(wheelAt(x, y, -1, 0)));
        expectNear(1.25 * secondSize, roll.getSecondSize(), 1.0e-6);
        expectNear(second, roll.getSecondAt(x, y), 1.0e-6);

        // With Ctrl, the keys, as over the piano
        final double keySize = roll.getKeySize();
        final int key = roll.getKeyAt(x, y);
        expectTrue(controller.processMouseWheelEvent(wheelAt(x, y, -1, MouseEvent.CTRL_DOWN_MASK)));
        expectNear(1.25 * keySize, roll.getKeySize(), 1.0e-6);
        expectEq(key, roll.getKeyAt(x, y));
        expectTrue(controller.processMouseWheelEvent(wheelAt(5.0, y, 1, 0)));
        expectNear(keySize, roll.getKeySize(), 1.0e-6);

        // The bar of the keys, and the ruler
        final double place = placeOfKey(roll, 60);
        expectTrue(controller.processMouseWheelEvent(wheelAt(notes.getRight() + 5.0, y, 1, 0)));
        expectNear(place - 60.0, placeOfKey(roll, 60), 1.0e-6);
        final double first = roll.getFirstSecond();
        expectTrue(controller.processMouseWheelEvent(wheelAt(x, notes.getY() - 5.0, 1, 0)));
        expectNear(first + 60.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);

        // Not over the bar of the tracks
        expectFalse(controller.processMouseWheelEvent(wheelAt(700.0, 10.0, 1, 0)));
    }

    @Test
    void theWheelMovesTheMixerThatDoesNotFit()
    {
        // Arrange
        final PianoRoll roll = rollOf(250.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        final double y = roll.getMixerPanelBox().getY() + 3.0;

        // Action and assert
        expectTrue(controller.processMouseWheelEvent(wheelAt(3.0, y, 1, 0)));
        expectNear(-60.0, roll.getStripBox(0).getX(), 1.0e-9);
        expectTrue(controller.processSidewaysWheel(y, -20.0));
        expectNear(-40.0, roll.getStripBox(0).getX(), 1.0e-9);
    }

    @Test
    void theSidewaysWheelMovesTheTimeOrTheKeys()
    {
        // Arrange: the horizontal layout follows the music
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.zoomTime(4.0, 0.0);
        roll.setPlayback(10.0, true, false);
        final double first = roll.getFirstSecond();
        final double y = roll.getNotesBox().getY() + 50.0;

        // Action and assert: until the user takes the time
        expectTrue(roll.isFollowing());
        expectTrue(controller.processSidewaysWheel(y, 30.0));
        expectFalse(roll.isFollowing());
        expectNear(first + 30.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);

        // The vertical one has the keys at the sides, and its ruler goes up
        roll.setPlayback(10.0, false, false);
        roll.setVertical(true);
        final double key = placeOfKey(roll, 60);
        expectTrue(controller.processSidewaysWheel(roll.getNotesBox().getY() + 50.0, 30.0));
        expectNear(key - 30.0, placeOfKey(roll, 60), 1.0e-6);
        expectTrue(controller.processMouseWheelEvent(wheelAt(5.0, roll.getNotesBox().getY() + 50.0, -1, 0)));
        expectNear(10.0 + 60.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
    }

    @Test
    void theButtonsShowZoomFitAndFollow()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);

        // Action and assert: the empty tracks are never shown
        clickOn(controller, PianoRollPartKind.SHOW_NONE, -1);
        expectFalse(roll.getTrack(0).isVisible());
        expectFalse(roll.getTrack(9).isVisible());
        clickOn(controller, PianoRollPartKind.SHOW_ALL, -1);
        expectTrue(roll.getTrack(0).isVisible());
        expectFalse(roll.getTrack(1).isVisible());
        expectTrue(roll.getTrack(9).isVisible());

        // The zooms are the inverse of each other
        final double secondSize = roll.getSecondSize();
        final double keySize = roll.getKeySize();
        clickOn(controller, PianoRollPartKind.TIME_ZOOM_IN, -1);
        expectNear(1.25 * secondSize, roll.getSecondSize(), 1.0e-6);
        clickOn(controller, PianoRollPartKind.TIME_ZOOM_OUT, -1);
        expectNear(secondSize, roll.getSecondSize(), 1.0e-6);
        clickOn(controller, PianoRollPartKind.KEY_ZOOM_IN, -1);
        expectNear(1.25 * keySize, roll.getKeySize(), 1.0e-6);
        clickOn(controller, PianoRollPartKind.KEY_ZOOM_OUT, -1);
        expectNear(keySize, roll.getKeySize(), 1.0e-6);

        // Without the music in the view, the middle of it stays
        roll.zoomTime(4.0, 0.0);
        roll.setFirstSecond(10.0);
        final double middle = 10.0 + 0.5 * roll.getTimeSpan();
        clickOn(controller, PianoRollPartKind.TIME_ZOOM_IN, -1);
        expectNear(middle, roll.getFirstSecond() + 0.5 * roll.getTimeSpan(), 1.0e-6);
        clickOn(controller, PianoRollPartKind.FIT, -1);
        expectNear(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondSize(), 1.0e-6);

        // The falling notes always follow the music
        clickOn(controller, PianoRollPartKind.FOLLOW, -1);
        expectFalse(roll.isFollowing());
        clickOn(controller, PianoRollPartKind.FOLLOW, -1);
        expectTrue(roll.isFollowing());
        roll.setVertical(true);
        clickOn(controller, PianoRollPartKind.FOLLOW, -1);
        roll.setVertical(false);
        expectTrue(roll.isFollowing());
    }

    @Test
    void theSlidersFollowThePointer()
    {
        // Arrange
        final SilentSynthesizer synthesizer = new SilentSynthesizer();
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiDeviceOutput output = new MidiDeviceOutput("test", synthesizer, device);
        final MidiPlayer player = new MidiPlayer(sequence(), output);
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, player);
        final PianoRollBox pan = roll.getBox(PianoRollPartKind.PAN, 9);
        final PianoRollBox volume = roll.getBox(PianoRollPartKind.VOLUME, 0);

        // Action and assert: out of the slider is its end
        controller.processMousePressedEvent(mouseAt(pan.getX() + 3.0, pan.getY() + 5.0));
        expectTrue(controller.processMouseDraggedEvent(mouseAt(pan.getRight() + 50.0, 500.0)));
        expectTrue(controller.processMouseReleasedEvent(mouseAt(pan.getRight() + 50.0, 500.0)));
        expectEq(127, player.getPan(9));
        expectEq(127, roll.getTrack(9).getPan());
        controller.processMousePressedEvent(mouseAt(volume.getX() + 30.0, volume.getY() + 5.0));
        expectTrue(controller.processMouseDraggedEvent(mouseAt(volume.getX() - 50.0, volume.getY() + 5.0)));
        controller.processMouseReleasedEvent(mouseAt(volume.getX() - 50.0, volume.getY() + 5.0));
        expectEq(0, player.getVolume(0));

        // The value goes back to the music
        clickOn(controller, PianoRollPartKind.PAN_VALUE, 9);
        expectEq(PianoRollTrack.OF_THE_MUSIC, roll.getTrack(9).getPan());
        expectEq(MidiPlayer.OF_THE_SEQUENCE, player.getPan(9));
        controller.dispose();
    }

    @Test
    void draggingTheRulerHoldsTheMusic()
    {
        // Arrange
        final SilentSynthesizer synthesizer = new SilentSynthesizer();
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiDeviceOutput output = new MidiDeviceOutput("test", synthesizer, device);
        final MidiPlayer player = new MidiPlayer(sequence(), output);
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, player);
        final double y = roll.getBox(PianoRollPartKind.RULER, -1).getY() + 5.0;
        controller.playOrPause();

        // Action and assert
        controller.processMousePressedEvent(mouseAt(roll.getPlaceOf(5.0), y));
        expectTrue(player.getState() == MidiPlayerState.PAUSED);
        expectNear(5.0, roll.getPosition(), 0.05);
        expectTrue(controller.processMouseDraggedEvent(mouseAt(roll.getPlaceOf(6.0), y)));
        expectNear(6.0, roll.getPosition(), 0.05);
        expectTrue(player.getState() == MidiPlayerState.PAUSED);
        controller.processMouseReleasedEvent(mouseAt(roll.getPlaceOf(6.0), y));
        expectTrue(player.getState() == MidiPlayerState.PLAYING);
        expectNear(6.0, roll.getPosition(), 0.05);
        controller.dispose();
    }

    @Test
    void theVerticalRulerIsClickedOrDragged()
    {
        // Arrange
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.setVertical(true);
        final double bottom = roll.getNotesBox().getBottom();

        // Action and assert: a click goes to its second, and a drag moves the notes with it
        click(controller, 5.0, bottom - 2.0 * roll.getSecondSize());
        expectNear(2.0, roll.getPosition(), 0.5 / roll.getSecondSize());
        final double before = roll.getPosition();
        controller.processMousePressedEvent(mouseAt(5.0, bottom - 200.0));
        controller.processMouseDraggedEvent(mouseAt(5.0, bottom - 160.0));
        controller.processMouseDraggedEvent(mouseAt(5.0, bottom - 140.0));
        controller.processMouseReleasedEvent(mouseAt(5.0, bottom - 140.0));
        expectNear(before + 60.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
    }

    @Test
    void draggingTheHorizontalNotesStopsFollowing()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);
        roll.zoomTime(4.0, 0.0);
        roll.setPlayback(10.0, true, false);
        final double first = roll.getFirstSecond();
        final double x = roll.getNotesBox().getX() + 500.0;
        final double y = roll.getNotesBox().getY() + 100.0;

        // Action and assert: a small motion is still a click
        controller.processMousePressedEvent(mouseAt(x, y));
        expectTrue(controller.processMouseDraggedEvent(mouseAt(x - 3.0, y)));
        expectNear(first, roll.getFirstSecond(), 1.0e-9);
        expectTrue(roll.isFollowing());
        controller.processMouseDraggedEvent(mouseAt(x - 100.0, y));
        expectFalse(roll.isFollowing());
        controller.processMouseDraggedEvent(mouseAt(x - 120.0, y));
        expectNear(first + 120.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);
        expectTrue(controller.processMouseReleasedEvent(mouseAt(x - 120.0, y)));
        expectEq(-1, picked.event);
        expectNear(x - 120.0, roll.getPointerX(), 1.0);

        // What was released, another button and a button of the bar are not dragged
        expectFalse(controller.processMouseDraggedEvent(mouseAt(x, y)));
        expectFalse(controller.processMouseReleasedEvent(mouseAt(x, y)));
        MouseEvent right = mouseAt(x, y);
        right.setButton(MouseEvent.BUTTON3);
        expectFalse(controller.processMousePressedEvent(right));
        final PianoRollBox play = roll.getBox(PianoRollPartKind.PLAY, -1);
        controller.processMousePressedEvent(mouseAt(play.getX() + 5.0, play.getY() + 5.0));
        expectFalse(controller.processMouseDraggedEvent(mouseAt(x, y)));
    }

    @Test
    void theThumbsReachTheEnds()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        roll.zoomTime(4.0, 0.0);
        final PianoRollBox time = roll.getBox(PianoRollPartKind.TIME_SCROLL, -1);
        final PianoRollBox keys = roll.getBox(PianoRollPartKind.KEY_SCROLL, -1);
        final PianoRollBox thumb = roll.getThumbBox(PianoRollPartKind.KEY_SCROLL);
        final double y = time.getY() + 5.0;

        // Action and assert: a press out of the thumb brings its middle
        controller.processMousePressedEvent(mouseAt(time.getX() + 0.5 * time.getWidth(), y));
        final PianoRollBox moved = roll.getThumbBox(PianoRollPartKind.TIME_SCROLL);
        expectNear(time.getX() + 0.5 * time.getWidth(), moved.getX() + 0.5 * moved.getWidth(), 1.0);
        controller.processMouseDraggedEvent(mouseAt(time.getRight() + 500.0, y));
        expectNear(20.0, roll.getFirstSecond() + roll.getTimeSpan(), 1.0e-6);
        controller.processMouseReleasedEvent(mouseAt(time.getRight() + 500.0, y));

        // A press in the thumb does not move it
        final double before = placeOfKey(roll, 60);
        final double x = keys.getX() + 5.0;
        controller.processMousePressedEvent(mouseAt(x, thumb.getY() + 5.0));
        expectNear(before, placeOfKey(roll, 60), 1.0e-6);
        controller.processMouseDraggedEvent(mouseAt(x, 0.0));
        expectEq(127, roll.getHighestKey());
        controller.processMouseDraggedEvent(mouseAt(x, 5000.0));
        expectEq(0, roll.getLowestKey());
    }

    @Test
    void theMixerAndTheKeysAreDragged()
    {
        // Arrange
        final PianoRoll narrow = rollOf(250.0);
        final PianoRollController ofTheNarrow = new PianoRollController(narrow, null);
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        final double y = narrow.getMixerPanelBox().getY() + 3.0;
        final PianoRollBox scroll = narrow.getBox(PianoRollPartKind.MIXER_SCROLL, -1);

        // Action and assert: the strips go with the pointer
        ofTheNarrow.processMousePressedEvent(mouseAt(100.0, y));
        expectTrue(ofTheNarrow.processMouseDraggedEvent(mouseAt(60.0, y)));
        ofTheNarrow.processMouseReleasedEvent(mouseAt(60.0, y));
        expectNear(-40.0, narrow.getStripBox(0).getX(), 1.0e-9);
        ofTheNarrow.processMousePressedEvent(mouseAt(100.0, scroll.getY() + 5.0));
        ofTheNarrow.processMouseDraggedEvent(mouseAt(1000.0, scroll.getY() + 5.0));
        expectNear(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);

        // The keys, in both layouts
        final double key = placeOfKey(roll, 60);
        final double middle = roll.getNotesBox().getY() + 100.0;
        controller.processMousePressedEvent(mouseAt(5.0, middle));
        expectTrue(controller.processMouseDraggedEvent(mouseAt(5.0, middle + 20.0)));
        controller.processMouseReleasedEvent(mouseAt(5.0, middle + 20.0));
        expectNear(key + 20.0, placeOfKey(roll, 60), 1.0e-6);
        roll.setVertical(true);
        final double falling = placeOfKey(roll, 60);
        final double piano = roll.getBox(PianoRollPartKind.KEYS, -1).getY() + 5.0;
        controller.processMousePressedEvent(mouseAt(300.0, piano));
        controller.processMouseDraggedEvent(mouseAt(320.0, piano));
        expectNear(falling + 20.0, placeOfKey(roll, 60), 1.0e-6);
    }

    @Test
    void aMarkerIsPickedAndSelected()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        final PianoRollController controller = new PianoRollController(roll, null);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);
        final double y = roll.getBox(PianoRollPartKind.MARKERS, -1).getY() + 5.0;

        // Action and assert: the change of the volume, and a place without markers
        click(controller, roll.getPlaceOf(1.0) + 2.0, y);
        expectEq(1, picked.event);
        expectEq(1, roll.getSelectedEvent());
        expectTrue(roll.findPart(roll.getPlaceOf(1.5), y).getKind() == PianoRollPartKind.MARKERS);

        // It is shown again when it is selected
        roll.showAll(false);
        expectTrue(roll.findPart(roll.getPlaceOf(1.0), y).getKind() == PianoRollPartKind.MARKERS);
        roll.zoomTime(4.0, 0.0);
        roll.setFirstSecond(10.0);
        controller.selectEvent(1);
        expectTrue(roll.getTrack(0).isVisible());
        expectFalse(roll.getTrack(9).isVisible());
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);

        // A note is shown in the middle of the keys, and an event without a part does not move the view
        roll.moveNotes(0.0, 100000.0);
        expectEq(127, roll.getHighestKey());
        controller.selectEvent(2);
        expectNear(roll.getNotesBox().getY() + 0.5 * roll.getNotesBox().getHeight(), placeOfKey(roll, 60), 1.0e-6);
        controller.selectEvent(99);
        expectEq(99, roll.getSelectedEvent());
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);
    }

    @Test
    void withoutNotesItFitsTheMiddleOfThePiano()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        roll.showAll(false);

        // Action
        roll.fit();

        // Assert: from C2 to C6, around C4
        expectTrue(roll.getLowestKey() <= 36);
        expectTrue(roll.getHighestKey() >= 84);
        expectNear(roll.getNotesBox().getY() + 0.5 * roll.getNotesBox().getHeight(),
                    placeOfKey(roll, 60) + 0.5 * roll.getKeySize(), 1.0e-6);
    }

    @Test
    void theNoteUnderAPointerThatDoesNotMoveIsHovered()
    {
        // Arrange: the pointer over the place where the C4 falls
        final SilentSynthesizer synthesizer = new SilentSynthesizer();
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiDeviceOutput output = new MidiDeviceOutput("test", synthesizer, device);
        final MidiPlayer player = new MidiPlayer(sequence(), output);
        final PianoRoll roll = rollOf(700.0);
        final PianoRollController controller = new PianoRollController(roll, player);
        roll.setVertical(true);
        final PianoRollBox notes = roll.getNotesBox();
        controller.processMouseMovedEvent(
            mouseAt(placeOfKey(roll, 60) + 0.5 * roll.getKeySize(), notes.getBottom() - 5.0));
        expectTrue(roll.getHovered().getKind() == PianoRollPartKind.NOTES);

        // Action: two seconds and a half
        controller.playOrPause();
        device.play(130);
        controller.update();

        // Assert
        expectTrue(roll.getHovered().getKind() == PianoRollPartKind.NOTE);
        expectEq(0, roll.getHovered().getTrack());
        expectEq("C4", roll.getPointerText());
        controller.dispose();
    }

    @Test
    void describesItsParts()
    {
        // Arrange
        final PianoRoll roll = rollOf(1200.0);
        roll.setOutputName("inner");
        final PianoRollPartKind[] buttons = {PianoRollPartKind.SHOW_ALL, PianoRollPartKind.SHOW_NONE,
                                             PianoRollPartKind.FIT,      PianoRollPartKind.FOLLOW,
                                             PianoRollPartKind.RULER,    PianoRollPartKind.VERTICAL_LAYOUT,
                                             PianoRollPartKind.OUTPUT};
        final String[] texts = {"show every channel of the music",
                                     "show no channel",
                                     "show the whole music",
                                     "move the roll with the music while it plays",
                                     "go to a moment of the music",
                                     "show the notes falling to the piano",
                                     "heard in inner: click for another output"};
        final PianoRollPartKind[] parts = {PianoRollPartKind.MUTE, PianoRollPartKind.SOLO,
                                           PianoRollPartKind.VOLUME_VALUE, PianoRollPartKind.PAN_VALUE,
                                           PianoRollPartKind.TRACK, PianoRollPartKind.VOLUME};
        final String[] ofTheParts = {"mute channel 1",
                                          "hear only channel 1",
                                          "follow the volume of the music in channel 1",
                                          "follow the pan of the music in channel 1",
                                          "hide channel 1: Distortion Guitar",
                                          "channel 1: Distortion Guitar"};

        // Action / Assert
        for ( int i = 0; i < 7; i++ ) {
            expectEq(texts[i], roll.describe(new PianoRollPart(buttons[i], -1, -1)));
        }
        for ( int i = 0; i < 6; i++ ) {
            expectEq(ofTheParts[i], roll.describe(new PianoRollPart(parts[i], 0, -1)));
        }
        expectEq("channel 1: C4, velocity 100, at 0:02.00, for 0:01.00",
                     roll.describe(new PianoRollPart(PianoRollPartKind.NOTE, 0, 0)));
        expectEq("channel 10: Acoustic Snare, velocity 100, at 0:04.00, for 0:16.00",
                     roll.describe(new PianoRollPart(PianoRollPartKind.NOTE, 9, 0)));
        expectTrue(roll.describe(new PianoRollPart(PianoRollPartKind.MARKER, 0, 1)).endsWith(", at 0:01.00"));
        roll.showAll(false);
        expectEq("show channel 1: Distortion Guitar",
                     roll.describe(new PianoRollPart(PianoRollPartKind.TRACK, 0, -1)));
        roll.setVertical(true);
        expectEq("the notes that fall always follow the music",
                     roll.describe(new PianoRollPart(PianoRollPartKind.FOLLOW, -1, -1)));
        expectEq("show the piano at the left",
                     roll.describe(new PianoRollPart(PianoRollPartKind.VERTICAL_LAYOUT, -1, -1)));
    }
}

package vsdk.toolkit.gui.music.fmsynthesis;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.music.InstrumentViewController;
import vsdk.toolkit.gui.music.InstrumentViewListener;
import vsdk.toolkit.gui.music.InstrumentViewPartKind;
import vsdk.toolkit.gui.music.PianoKeyboard;
import vsdk.toolkit.gui.music.PianoTypingKeys;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiLiveEngine;
import vsdk.toolkit.media.music.synthesis.FmInstrument;
import vsdk.toolkit.media.music.synthesis.FmInstrumentBank;
import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;
import vsdk.toolkit.media.music.synthesis.FmInstrumentSection;
import vsdk.toolkit.media.music.synthesis.FmVoice;
import vsdk.toolkit.media.music.synthesis.OplRegisters;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.music.FmInstrumentViewPainter;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of FmInstrumentView, InstrumentViewController, FmInstrumentViewPainter, PianoKeyboard and PianoTypingKeys.
*/
class FmInstrumentViewTest
{
    private static final class ListeningEngine implements MidiLiveEngine
    {
        ArrayList<String> heard = new ArrayList<String>();
        double sample = 0.0;

        @Override
        public void processEvent(MidiEvent event)
        {
            heard.add(event.describe());
        }

        @Override
        public void stop()
        {
            heard.add("stop");
        }

        @Override
        public void readWave(double[] samples)
        {
            for ( int i = 0; i < samples.length; i++ ) {
                samples[i] = sample * Math.sin(2.0 * Math.PI * (i + 25) / 100.0);
            }
        }

        @Override
        public int getSampleRate()
        {
            return 44100;
        }
    }

    private static final class LastPicked implements InstrumentViewListener
    {
        int instrument = -1;
        FmInstrumentPart part = FmInstrumentPart.ofInstrument();

        @Override
        public void instrumentPartPicked(int inInstrument, int element)
        {
            instrument = inInstrument;
            part = FmInstrumentPart.ofNumber(element);
        }
    }

    private static final class FixedMeasurer implements InputGizmo2DPainter.TextMeasurer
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
    The programs have one voice, and the percussion two ones
    */
    private static FmInstrumentView viewOf(double width, double height)
    {
        final FmVoice voice = OplRegisters.voiceOf(OplRegisters.operatorOf(0x22, 0x10, 0xF0, 0x0F, 0),
            OplRegisters.operatorOf(0x21, 0x00, 0xF0, 0x0F, 1), 0x06, 12);
        ArrayList<FmInstrument> programs = new ArrayList<FmInstrument>();
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            programs.add(new FmInstrument("program " + i, FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.0));
        }
        ArrayList<FmInstrument> percussions = new ArrayList<FmInstrument>();
        for ( int i = 0; i < 47; i++ ) {
            percussions.add(new FmInstrument("percussion " + i, 60, voice, voice, true, 0.25));
        }
        final FmInstrumentView view = new FmInstrumentView(new FmInstrumentBank(programs, percussions, 35), "GENMIDI");
        view.reshape(width, height);
        return view;
    }

    private static MouseEvent mouseAt(double x, double y)
    {
        final MouseEvent e = new MouseEvent();
        e.setX((int)Math.floor(x));
        e.setY((int)Math.floor(y));
        e.setButton(MouseEvent.BUTTON1);
        return e;
    }

    private static MouseEvent mouseIn(PianoRollBox box)
    {
        return mouseAt(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.8 * box.getHeight());
    }

    private static KeyEvent keyOf(int keycode)
    {
        final KeyEvent e = new KeyEvent();
        e.setKeycode(keycode);
        return e;
    }

    private static void click(InstrumentViewController controller, PianoRollBox box)
    {
        controller.processMousePressedEvent(mouseIn(box));
        controller.processMouseReleasedEvent(mouseIn(box));
    }

    /**
    What the view says of what is under the pointer in the box
    */
    private static String describeAt(FmInstrumentView view, InstrumentViewController controller, PianoRollBox box)
    {
        controller.processMouseMovedEvent(mouseIn(box));
        return view.describe();
    }

    @Test
    void findsTheKeysOfThePiano()
    {
        // Arrange: room for every octave, and for two ones
        final PianoKeyboard whole = new PianoKeyboard(new PianoRollBox(0.0, 100.0, 1000.0, 80.0), 60);
        final PianoKeyboard cut = new PianoKeyboard(new PianoRollBox(0.0, 100.0, 220.0, 80.0), 60);

        // Assert
        expectEq(24, whole.getFirstKey());
        expectEq(108, whole.getLastKey());
        expectEq(60, cut.getFirstKey());
        expectEq(84, cut.getLastKey());
        for ( int key = 24; key <= 108; key++ ) {
            final PianoRollBox box = whole.getKeyBox(key);
            expectEq(key, whole.findKey(box.getX() + 0.5 * box.getWidth(), box.getBottom() - 1.0));
        }
        expectEq(-1, whole.findKey(500.0, 99.0));
        expectEq(0, PianoTypingKeys.findSemitone(keyOf(KeyEvent.KEY_z)));
        expectEq(13, PianoTypingKeys.findSemitone(keyOf(KeyEvent.KEY_2)));
        expectEq(28, PianoTypingKeys.findSemitone(keyOf(KeyEvent.KEY_P)));
        expectEq(12, PianoTypingKeys.findSemitone(keyOf(KeyEvent.KEY_COMMA)));
        expectEq(-1, PianoTypingKeys.findSemitone(keyOf(KeyEvent.KEY_ESC)));
        expectEq("M", PianoTypingKeys.getLetter(11));
        expectEq("Q", PianoTypingKeys.getLetter(12));
    }

    @Test
    void playsWithThePointerAndWithTheKeyboard()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final ListeningEngine engine = new ListeningEngine();
        final InstrumentViewController controller = new InstrumentViewController(view, engine);
        final PianoKeyboard keyboard = view.getKeyboard();

        // Action: the pointer goes from C4 to D4, and the keyboard plays a C3 that repeats
        controller.processMousePressedEvent(mouseIn(keyboard.getKeyBox(60)));
        controller.processMouseDraggedEvent(mouseIn(keyboard.getKeyBox(62)));
        final boolean sounding = view.isSounding(62) && !view.isSounding(60);
        controller.processMouseReleasedEvent(mouseIn(keyboard.getKeyBox(62)));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_RIGHT));
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_Z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_x));
        final boolean released = controller.releaseKeys();

        // Assert
        final String[] expected = { "program 0 Acoustic Grand Piano", "note on C4, velocity 110", "note off C4",
            "program 0 Acoustic Grand Piano", "note on D4, velocity 110", "note off D4",
            "program 0 Acoustic Grand Piano", "note on C3, velocity 110", "note off C3",
            "program 0 Acoustic Grand Piano", "note on D4, velocity 110", "note off D4" };
        expectTrue(sounding);
        expectTrue(released);
        expectEq(expected.length, engine.heard.size());
        for ( int i = 0; i < expected.length; i++ ) {
            expectTrue(engine.heard.get(i).startsWith("channel 1: " + expected[i]));
        }
    }

    @Test
    void playsThePercussionAndShowsItsInstrument()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final ListeningEngine engine = new ListeningEngine();
        final InstrumentViewController controller = new InstrumentViewController(view, engine);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);

        // Action: the keys out of the percussion do not sound
        click(controller, view.getButtonBox(InstrumentViewPartKind.PERCUSSIONS));
        final int first = picked.instrument;
        controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(38)));
        controller.processMouseReleasedEvent(mouseIn(view.getKeyboard().getKeyBox(38)));
        controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(100)));

        // Assert: what is played is seen, and it is not a choice of the user
        expectEq(128, first);
        expectEq(128, picked.instrument);
        expectEq(131, view.getInstrumentIndex());
        expectEq(38, view.getPercussionKey());
        expectEq(2, engine.heard.size());
        expectTrue(engine.heard.get(0).startsWith("channel 10: "));
        expectEq("38  percussion 3", view.getInstrumentText(131));
    }

    @Test
    void choosesInstrumentsAndTheirParts()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);

        // Action
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_UP));
        final int beforeTheFirst = picked.instrument;
        click(controller, view.getRowBox(3));
        final int inTheList = picked.instrument;
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_DOWN));
        final int next = picked.instrument;
        click(controller, view.getFieldBox(FmInstrumentSection.CARRIER, FmInstrumentPart.WAVEFORM));
        final FmInstrumentPart waveform = picked.part;
        click(controller, view.getKeyOffsetBox());
        final FmInstrumentPart offset = picked.part;
        click(controller, view.getFeedbackBox());
        final FmInstrumentPart feedback = picked.part;
        click(controller, view.getTabBox(1));
        click(controller, view.getWaveBox(FmInstrumentSection.MODULATOR));

        // Assert
        expectEq(-1, beforeTheFirst);
        expectEq(3, inTheList);
        expectEq(4, next);
        expectTrue(waveform.isSameAs(new FmInstrumentPart(FmInstrumentSection.CARRIER, 0, FmInstrumentPart.WAVEFORM)));
        expectTrue(offset.isSection(FmInstrumentSection.KEY_OFFSET, 0));
        expectTrue(feedback.isSection(FmInstrumentSection.FEEDBACK, 0));
        expectTrue(picked.part.isSection(FmInstrumentSection.MODULATOR, 1));
        expectFalse(view.isVoicePlayed());
        expectEq("half sine", view.getFieldText(FmInstrumentSection.CARRIER, FmInstrumentPart.WAVEFORM));
        expectEq("C4 sounds C5, 523 Hz", view.getSoundText(0));
        expectEq("Key +12 semitones", view.getSoundText(1));
    }

    @Test
    void scrollsTheListToTheInstrumentShown()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);

        // Action
        view.select(100, FmInstrumentPart.ofInstrument());
        view.reshape(900.0, 700.0);
        final int revealed = view.getFirstRow();
        final MouseEvent wheel = mouseAt(20.0, 100.0);
        wheel.setClicks(-200);
        controller.processMouseWheelEvent(wheel);
        final int top = view.getFirstRow();
        view.reshape(900.0, 700.0);
        final PianoRollBox scroll = view.getListScrollBox();
        controller.processMousePressedEvent(mouseAt(scroll.getX() + 2.0, scroll.getBottom() - 1.0));

        // Assert: the wheel takes the list from the instrument shown, which it does not go back to
        expectTrue(revealed < 100 && revealed > 80);
        expectEq(0, top);
        expectEq(128 - 17, view.getFirstRow());
        expectTrue(view.getFirstRow() <= 128);
    }

    @Test
    void goesOnWhileTheNoteIsHeard()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final ListeningEngine engine = new ListeningEngine();
        final InstrumentViewController controller = new InstrumentViewController(view, engine);
        controller.update(10.0);
        final boolean still = controller.isAnimated();

        // Action
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_q));
        engine.sample = 0.3;
        controller.update(20.0);
        controller.update(20.1);
        final double carrierLoss = view.getMonitor().getCarrierLoss();
        final int firstSample = view.getFirstShownSample();
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_q));
        engine.sample = 0.0;
        for ( int i = 0; i < 30; i++ ) {
            controller.update(20.2 + 0.1 * i);
        }

        // Assert: the clock of the note starts with it, and the wave is drawn from a crossing of zero
        expectFalse(still);
        expectNear(0.0, carrierLoss, 1.0e-9);
        expectNear(0.1, view.getMonitor().getPressedSeconds(), 0.02);
        expectNear(75.5, firstSample % 100, 0.6);
        expectFalse(controller.isAnimated());
    }

    @Test
    void paintsInsideTheSurface()
    {
        final double[] widths = { 900.0, 420.0, 60.0 };
        final double[] heights = { 700.0, 300.0, 40.0 };
        for ( int i = 0; i < widths.length; i++ ) {
            // Arrange
            final FmInstrumentView view = viewOf(widths[i], heights[i]);
            view.select(130, new FmInstrumentPart(FmInstrumentSection.MODULATOR, 1, FmInstrumentPart.LEVEL));
            view.reshape(widths[i], heights[i]);
            view.pressKey(40);
            view.getMonitor().advance(0.05);

            // Action
            final Gizmo2DDrawList list = new Gizmo2DDrawList();
            FmInstrumentViewPainter.paint(list, view, new FixedMeasurer());

            // Assert
            expectGt(list.getPrimitivesInDrawingOrder().size(), 10);
            for ( Gizmo2DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
                for ( int k = 0; i == 0 && k < p.getNumberOfVertices(); k++ ) {
                    expectTrue(p.getX(k) >= -0.001 && p.getX(k) <= widths[i] + 0.001);
                    expectTrue(p.getY(k) >= -0.001 && p.getY(k) <= heights[i] + 0.001);
                }
            }
        }
    }

    @Test
    void describesWhatIsUnderThePointer()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final String help = view.describe();

        // Action and assert: the list, the piano and the wave
        expectEq("Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave and instrument",
                     help);
        expectTrue(controller.processMouseMovedEvent(mouseIn(view.getRowBox(3))));
        expectEq("3  program 3", view.describe());
        expectFalse(controller.processMouseMovedEvent(mouseIn(view.getRowBox(3))));
        expectEq("C4, key 60", describeAt(view, controller, view.getKeyboard().getKeyBox(60)));
        view.setWaveRate(20480);
        expectEq("The wave that is heard, 100 ms of it", describeAt(view, controller, view.getSoundBox()));

        // The diagram, with the bytes of the registers
        expectEq("Carrier, attack, decay 0xF0: attack 15, decay 0",
                     describeAt(view, controller,
                                view.getFieldBox(FmInstrumentSection.CARRIER, FmInstrumentPart.ATTACK_DECAY)));
        expectEq("Modulator: its wave, and its envelope with the key pressed for a second",
                     describeAt(view, controller, view.getWaveBox(FmInstrumentSection.MODULATOR)));
        expectEq("0x06: the modulator moves the carrier, feedback 3",
                     describeAt(view, controller, view.getFeedbackBox()));
        expectEq("The semitones from the key of the note to the one that sounds",
                     describeAt(view, controller, view.getKeyOffsetBox()));
        expectEq("The carrier, with its phase moved by the modulator",
                     describeAt(view, controller, view.getWaveBox(FmInstrumentSection.VOICE)));
        controller.processMouseMovedEvent(mouseAt(view.getDiagramBox().getX() + 1.0, view.getDiagramBox().getY() + 1.0));
        expectEq(help, view.describe());

        // The keys of the percussion
        view.select(130, FmInstrumentPart.ofInstrument());
        expectEq("Each key of the piano plays an instrument of the percussion", view.describe());
        expectEq("38  percussion 3", describeAt(view, controller, view.getKeyboard().getKeyBox(38)));
        expectEq("key 100, without an instrument",
                     describeAt(view, controller, view.getKeyboard().getKeyBox(100)));
    }

    @Test
    void theButtonsChangeTheKindTheInstrumentAndTheOctave()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);

        // Action and assert: the neighbors, until the first one
        click(controller, view.getButtonBox(InstrumentViewPartKind.NEXT));
        expectEq(1, picked.instrument);
        click(controller, view.getButtonBox(InstrumentViewPartKind.PREVIOUS));
        expectEq(0, picked.instrument);
        picked.instrument = -1;
        click(controller, view.getButtonBox(InstrumentViewPartKind.PREVIOUS));
        click(controller, view.getButtonBox(InstrumentViewPartKind.PROGRAMS));
        expectEq(-1, picked.instrument);

        // The kinds
        click(controller, view.getButtonBox(InstrumentViewPartKind.PERCUSSIONS));
        expectEq(128, picked.instrument);
        picked.instrument = -1;
        click(controller, view.getButtonBox(InstrumentViewPartKind.PERCUSSIONS));
        expectEq(-1, picked.instrument);
        click(controller, view.getButtonBox(InstrumentViewPartKind.PROGRAMS));
        expectEq(0, picked.instrument);
        expectFalse(view.isPercussion());
        view.select(500, FmInstrumentPart.ofInstrument());
        expectEq(0, view.getInstrumentIndex());

        // The octaves
        final int octave = view.getTypingOctave();
        click(controller, view.getButtonBox(InstrumentViewPartKind.OCTAVE_UP));
        expectEq(octave + 12, view.getTypingOctave());
        click(controller, view.getButtonBox(InstrumentViewPartKind.OCTAVE_DOWN));
        expectEq(octave, view.getTypingOctave());
        expectTrue(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_LEFT)));
        expectEq(octave - 12, view.getTypingOctave());
    }

    @Test
    void onlyAClickOnTheSamePartChooses()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final ListeningEngine engine = new ListeningEngine();
        final InstrumentViewController controller = new InstrumentViewController(view, engine);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);
        final MouseEvent right = mouseIn(view.getRowBox(3));
        right.setButton(MouseEvent.BUTTON3);

        // Action and assert: another button, and a release out of what was pressed
        expectFalse(controller.processMousePressedEvent(right));
        controller.processMousePressedEvent(mouseIn(view.getRowBox(3)));
        expectFalse(controller.processMouseDraggedEvent(mouseIn(view.getRowBox(4))));
        expectFalse(controller.processMouseReleasedEvent(mouseIn(view.getRowBox(4))));
        expectEq(-1, picked.instrument);

        // A drag in the same key plays it once
        controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(60)));
        expectFalse(controller.processMouseDraggedEvent(mouseIn(view.getKeyboard().getKeyBox(60))));
        expectEq(2, engine.heard.size());

        // The keys that do not play
        expectFalse(controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_ESC)));
        expectFalse(controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_z)));
        controller.dispose();
        expectEq("stop", engine.heard.get(engine.heard.size() - 1));
    }

    @Test
    void theThumbOfTheListFollowsThePointer()
    {
        // Arrange
        final FmInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final PianoRollBox thumb = view.getListThumbBox();
        final double x = thumb.getX() + 2.0;

        // Action and assert: a press in the thumb does not move the list
        controller.processMousePressedEvent(mouseAt(x, thumb.getY() + 3.0));
        expectEq(0, view.getFirstRow());
        expectTrue(controller.processMouseDraggedEvent(mouseAt(x, 690.0)));
        expectEq(128 - 17, view.getFirstRow());
        controller.processMouseDraggedEvent(mouseAt(x, 0.0));
        expectEq(0, view.getFirstRow());
    }
}

package vsdk.toolkit.gui.music.sampledsynthesis;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.music.InstrumentViewController;
import vsdk.toolkit.gui.music.InstrumentViewListener;
import vsdk.toolkit.gui.music.InstrumentViewPartKind;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.synthesis.SampledEnvelope;
import vsdk.toolkit.media.music.synthesis.SampledInstrument;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentMap;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentPart;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentSection;
import vsdk.toolkit.media.music.synthesis.SampledOscillation;
import vsdk.toolkit.media.music.synthesis.SampledRegion;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.music.SampledInstrumentViewPainter;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of SampledInstrumentView, SampledInstrumentViewPainter, SampledVoiceMonitor and SampledEnvelopeCurve.
*/
class SampledInstrumentViewTest
{
    private static final class LastPicked implements InstrumentViewListener
    {
        int instrument = -1;
        SampledInstrumentPart part = SampledInstrumentPart.ofInstrument();

        @Override
        public void instrumentPartPicked(int inInstrument, int element)
        {
            instrument = inInstrument;
            part = SampledInstrumentPart.ofNumber(element);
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
    A second of a square wave of 100 samples at 22050 Hz, with the second half as its loop
    */
    private static SampledRegion regionOf(double root, double low, double high, boolean looped)
    {
        final short[] samples = new short[22050];
        for ( int i = 0; i < samples.length; i++ ) {
            samples[i] = (short)(i % 100 < 50 ? 16384 : -16384);
        }
        final SampledRegion region = new SampledRegion(samples, 22050, root);
        region.setPitches(low, high);
        if ( looped ) {
            region.setLoop(11000.0, 22000.0, true);
        }
        final double[] levels = {0.0, 6.0, 12.0, 96.0, 96.0, 96.0};
        final double[] speeds = {960.0, 60.0, 60.0, 420.0, 1000.0, 1000.0};
        region.setEnvelope(new SampledEnvelope(levels, speeds, looped));
        region.setTremolo(new SampledOscillation(5.0, 0.25, 1.0));
        return region;
    }

    private static SampledInstrument instrumentOf(boolean looped, int regions)
    {
        final ArrayList<SampledRegion> list = new ArrayList<SampledRegion>();
        for ( int i = 0; i < regions; i++ ) {
            list.add(regionOf(48.0 + 24.0 * i, 36.0 + 24.0 * i, 59.0 + 24.0 * i, looped));
        }
        return new SampledInstrument("", list);
    }

    /**
    The program 0 is a file of two regions, and the percussion has the keys from 27 to 38 but the 30
    */
    private static SampledInstrumentView viewOf(double width, double height)
    {
        final SampledInstrumentMap map = new SampledInstrumentMap();
        map.setProgramFile(0, "piano");
        map.setProgramFile(1, "piano");
        map.setProgramFile(2, "organ");
        for ( int key = 27; key <= 38; key++ ) {
            map.setPercussionFile(key, key == 30 ? "" : "drum" + key);
        }
        final SampledInstrumentView view = new SampledInstrumentView(map, ".pat", "The patches");
        view.addInstrument("piano", instrumentOf(true, 2));
        view.addInstrument("drum38", instrumentOf(false, 1));
        view.reshape(width, height);
        return view;
    }

    private static MouseEvent mouseIn(PianoRollBox box)
    {
        final MouseEvent e = new MouseEvent();
        e.setX((int)(box.getX() + 0.5 * box.getWidth()));
        e.setY((int)(box.getY() + 0.8 * box.getHeight()));
        e.setButton(MouseEvent.BUTTON1);
        return e;
    }

    private static void click(InstrumentViewController controller, PianoRollBox box)
    {
        controller.processMousePressedEvent(mouseIn(box));
        controller.processMouseReleasedEvent(mouseIn(box));
    }

    private static KeyEvent keyOf(int keycode)
    {
        final KeyEvent e = new KeyEvent();
        e.setKeycode(keycode);
        return e;
    }

    /**
    What the view says of what is under the pointer in the box
    */
    private static String describeAt(SampledInstrumentView view, InstrumentViewController controller, PianoRollBox box)
    {
        controller.processMouseMovedEvent(mouseIn(box));
        return view.describe();
    }

    @Test
    void asksForTheFilesThatItNeeds()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);

        // Action
        final int ofThePiano = view.getMissingFiles().size();
        view.select(2, SampledInstrumentPart.ofInstrument());
        final ArrayList<String> ofTheOrgan = view.getMissingFiles();
        final String reading = view.getMissingText();
        final boolean silent = !view.hasSound(60);
        view.refuseFile("organ");
        final String refused = view.getMissingText();
        view.select(view.findInstrument("DRUM28"), SampledInstrumentPart.ofInstrument());
        final ArrayList<String> ofThePercussion = view.getMissingFiles();

        // Assert
        expectEq(0, ofThePiano);
        expectEq(1, ofTheOrgan.size());
        expectEq("organ", ofTheOrgan.get(0));
        expectEq("Reading organ.pat...", reading);
        expectEq("organ.pat could not be read", refused);
        expectTrue(silent);
        expectEq(12, view.getPercussionCount());
        expectEq(27, view.getFirstPercussionKey());
        expectEq(129, view.getInstrumentIndex());
        expectEq(10, ofThePercussion.size());
        expectEq("drum28", ofThePercussion.get(0));
        expectEq("27  drum27", view.getInstrumentText(128));
        expectEq("30  -", view.getInstrumentText(131));
        expectEq("38  Acoustic Snare", view.getInstrumentText(139));
        expectTrue(view.hasSound(38));
        expectFalse(view.hasSound(28));
        expectEq(-1, view.findInstrument("flute"));
    }

    @Test
    void showsTheRegionOfTheKeyThatPlays()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);

        // Action: the Q plays the C4, the next region, and then the C3 of the first one
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_q));
        final int high = view.getRegionIndex();
        final String sound = view.getLineText(SampledInstrumentView.SOUND, 0);
        controller.update(5.0);
        controller.update(5.1);
        final double loss = view.getMonitor().getLoss();
        final double position = view.getMonitor().getPosition();
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_q));
        controller.update(5.2);
        controller.update(5.4);
        final boolean active = controller.isAnimated() && view.isMonitorActive();
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_z));

        // Assert: the envelope reaches its start in a tenth of a second
        expectEq(1, high);
        expectEq("C4 sounds C4, 261.6 Hz", sound);
        expectNear(0.0, loss, 1e-9);
        expectNear(1102.5, position, 1e-6);
        expectFalse(active);
        expectEq(0, view.getRegionIndex());
        expectEq("1.000 times the recording", view.getLineText(SampledInstrumentView.SOUND, 1));
        expectEq("C2 to B3", view.getLineText(SampledInstrumentView.SOUND, 2));
    }

    @Test
    void choosesTheRegionsAndTheirParts()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final LastPicked picked = new LastPicked();
        controller.setListener(picked);

        // Action
        click(controller, view.getRegionBox(0));
        final SampledInstrumentPart region = picked.part;
        final int key = view.getShownKey();
        click(controller, view.getLoopBox());
        final SampledInstrumentPart loop = picked.part;
        click(controller, view.getLineBox(SampledInstrumentView.ENVELOPE, 3));
        final SampledInstrumentPart tremolo = picked.part;
        click(controller, view.getButtonBox(InstrumentViewPartKind.NEXT));

        // Assert
        expectTrue(region.isSameAs(new SampledInstrumentPart(SampledInstrumentSection.REGION, 0)));
        expectEq(48, key);
        expectTrue(loop.isSameAs(new SampledInstrumentPart(SampledInstrumentSection.LOOP, 0)));
        expectTrue(tremolo.isSameAs(new SampledInstrumentPart(SampledInstrumentSection.TREMOLO, 0)));
        expectEq(1, picked.instrument);
        expectEq("11000.0 to 22000.0, both ways", view.getLineText(SampledInstrumentView.RECORDING, 3));
        expectEq("0.0 dB in 100 ms", view.getLineText(SampledInstrumentView.ENVELOPE, 0));
        expectEq("at -12.0 dB from 300 ms", view.getLineText(SampledInstrumentView.ENVELOPE, 1));
        expectEq("silence in 200 ms", view.getLineText(SampledInstrumentView.ENVELOPE, 2));
        expectEq("5.0 Hz, 25 % of the loudness, whole in 1.00 s", view.getLineText(SampledInstrumentView.ENVELOPE, 3));
        expectEq("none", view.getLineText(SampledInstrumentView.ENVELOPE, 4));
        expectEq("1  Bright Acoustic Piano: piano.pat, 2 sounds", view.getInstrumentTitle());
    }

    @Test
    void aPercussionWithoutALoopPlaysToItsEnd()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);
        view.select(139, SampledInstrumentPart.ofInstrument());

        // Action: the envelope goes by itself to the silence in 0.5 seconds
        view.pressKey(38);
        view.releaseKey(38);
        view.advanceMonitor(0.25);
        final double loss = view.getMonitor().getLoss();
        view.advanceMonitor(0.2);
        final boolean before = view.isMonitorActive();
        view.advanceMonitor(0.2);

        // Assert
        expectNear(9.0, loss, 1e-9);
        expectTrue(before);
        expectFalse(view.isMonitorActive());
        expectEq("not heard: it plays to its end", view.getLineText(SampledInstrumentView.ENVELOPE, 2));
        expectEq("none: it is heard once", view.getLineText(SampledInstrumentView.RECORDING, 3));
    }

    @Test
    void paintsInsideTheSurface()
    {
        final double[] widths = {900.0, 420.0, 60.0};
        final double[] heights = {700.0, 300.0, 40.0};
        final int[] instruments = {0, 2, 139};
        for ( int i = 0; i < widths.length; i++ ) {
            for ( int j = 0; j < instruments.length; j++ ) {
                // Arrange
                final SampledInstrumentView view = viewOf(widths[i], heights[i]);
                view.select(instruments[j], new SampledInstrumentPart(SampledInstrumentSection.LOOP, 0));
                view.reshape(widths[i], heights[i]);
                if ( view.hasSound(38) ) {
                    view.pressKey(38);
                    view.advanceMonitor(0.05);
                }

                // Action
                final Gizmo2DDrawList list = new Gizmo2DDrawList();
                SampledInstrumentViewPainter.paint(list, view, new FixedMeasurer());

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
    }

    @Test
    void describesTheElementsOfTheDiagram()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final String envelope = "The loudness with the key pressed, and after it is released";
        final String samples = "What was recorded, in samples of 16 bits";
        final String tremolo = "A slow change of the loudness";
        final String vibrato = "A slow change of the pitch";
        final String loop = "The end of the recording, played again and again while the note is heard";

        // Action and assert: the regions, and the plots
        expectEq("Sound 1 of 2, recorded at C3", describeAt(view, controller, view.getRegionBox(0)));
        expectEq("Sound 2 of 2, recorded at C5", describeAt(view, controller, view.getHeardBox()));
        expectEq(samples, describeAt(view, controller, view.getSamplesBox()));
        expectEq(loop, describeAt(view, controller, view.getLoopBox()));
        expectEq(envelope, describeAt(view, controller, view.getEnvelopeBox()));
        expectEq(tremolo, describeAt(view, controller, view.getTremoloBox()));
        expectEq(vibrato, describeAt(view, controller, view.getVibratoBox()));

        // The lines of text
        expectEq("The pitch of the samples at their rate",
                     describeAt(view, controller, view.getLineBox(SampledInstrumentView.RECORDING, 0)));
        expectEq("The samples of a second of the recording",
                     describeAt(view, controller, view.getLineBox(SampledInstrumentView.RECORDING, 2)));
        expectEq("The keys that play this sound",
                     describeAt(view, controller, view.getLineBox(SampledInstrumentView.SOUND, 2)));
        expectEq("How the pitch changes from a key to the next one",
                     describeAt(view, controller, view.getLineBox(SampledInstrumentView.SOUND, 3)));
        expectEq("Where it is heard, from left to right",
                     describeAt(view, controller, view.getLineBox(SampledInstrumentView.SOUND, 4)));

        // A recording that is heard once
        view.select(139, SampledInstrumentPart.ofInstrument());
        expectEq("The start of the recording, which has no loop",
                     describeAt(view, controller, view.getLoopBox()));
    }

    @Test
    void withoutItsFileAnInstrumentHasNoDiagramNorSound()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);
        final InstrumentViewController controller = new InstrumentViewController(view, null);
        final String help = view.describe();

        // Action: the organ, whose file did not come, and the key 30, which has no file
        view.select(2, SampledInstrumentPart.ofInstrument());
        final String described = describeAt(view, controller, view.getSamplesBox());
        controller.processMousePressedEvent(mouseIn(view.getKeyboard().getKeyBox(60)));
        view.pressKey(60);
        final boolean active = view.isMonitorActive();
        view.releaseKey(60);
        view.select(131, SampledInstrumentPart.ofInstrument());

        // Assert
        expectEq(help, described);
        expectFalse(active);
        expectTrue(view.getInstrument() == null);
        expectTrue(view.getRegion() == null);
        expectEq("No file plays this instrument", view.getMissingText());
    }

    @Test
    void keepsTheFirstInstrumentOfAFileAndHasNoTabs()
    {
        // Arrange
        final SampledInstrumentView view = viewOf(900.0, 700.0);

        // Action
        view.addInstrument("piano", instrumentOf(false, 1));
        view.setTab(1);

        // Assert
        expectEq(2, view.getInstrument().getRegionCount());
        expectEq(0, view.getTabCount());
        expectEq(0, view.getTab());
        expectEq("", view.getTabText(0));
        expectTrue(view.isTabPlayed(0));
    }
}

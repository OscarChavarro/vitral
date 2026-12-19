// Translation of java/base/src/test/vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FmInstrument } from "vsdk/toolkit/media/music/synthesis/FmInstrument.js";
import { FmInstrumentBank } from "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.js";
import { FmInstrumentPart } from "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.js";
import { FmInstrumentSection } from "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.js";
import { FmInstrumentView } from "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.js";
import { FmInstrumentViewController } from "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewController.js";
import type { FmInstrumentViewListener } from "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewListener.js";
import { FmInstrumentViewPainter } from "vsdk/toolkit/render/music/FmInstrumentViewPainter.js";
import { FmInstrumentViewPartKind } from "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import type { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import type { MidiLiveEngine } from "vsdk/toolkit/media/music/MidiLiveEngine.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import { OplRegisters } from "vsdk/toolkit/media/music/synthesis/OplRegisters.js";
import { PianoKeyboard } from "vsdk/toolkit/gui/music/PianoKeyboard.js";
import { PianoRollBox } from "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.js";
import { PianoTypingKeys } from "vsdk/toolkit/gui/music/PianoTypingKeys.js";

/**
The tests of FmInstrumentView, FmInstrumentViewController, FmInstrumentViewPainter, PianoKeyboard and PianoTypingKeys.
*/
class ListeningEngine implements MidiLiveEngine {
    public heard: ArrayList<string> = new ArrayList<string>();
    public sample: number = 0.0;

    public processEvent(event: MidiEvent): void {
        this.heard.add(event.describe());
    }

    public stop(): void {
        this.heard.add("stop");
    }

    public readWave(samples: number[]): void {
        for (let i = 0; i < samples.length; i++) {
            samples[i] = this.sample * Math.sin((2.0 * Math.PI * (i + 25)) / 100.0);
        }
    }

    public getSampleRate(): number {
        return 44100;
    }
}
class LastPicked implements FmInstrumentViewListener {
    public instrument: number = -1;
    public part: FmInstrumentPart = FmInstrumentPart.ofInstrument();

    public instrumentPartPicked(inInstrument: number, inPart: FmInstrumentPart): void {
        this.instrument = inInstrument;
        this.part = inPart;
    }
}
class FixedMeasurer implements InputGizmo2DPainter.TextMeasurer {
    public getTextWidth(text: string, fontSize: number): number {
        return (text.length * fontSize) / 2;
    }

    public getTextHeight(fontSize: number): number {
        return fontSize;
    }
}

/**
The programs have one voice, and the percussion two ones
*/
function viewOf(width: number, height: number): FmInstrumentView {
    const voice = OplRegisters.voiceOf(
        OplRegisters.operatorOf(0x22, 0x10, 0xf0, 0x0f, 0),
        OplRegisters.operatorOf(0x21, 0x00, 0xf0, 0x0f, 1),
        0x06,
        12,
    );
    let programs = new ArrayList<FmInstrument>();
    for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
        programs.add(new FmInstrument("program " + i, FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.0));
    }
    let percussions = new ArrayList<FmInstrument>();
    for (let i = 0; i < 47; i++) {
        percussions.add(new FmInstrument("percussion " + i, 60, voice, voice, true, 0.25));
    }
    const view = new FmInstrumentView(new FmInstrumentBank(programs, percussions, 35), "GENMIDI");
    view.reshape(width, height);
    return view;
}

function mouseAt(x: number, y: number): MouseEvent {
    const e = new MouseEvent();
    e.setX(Math.floor(x));
    e.setY(Math.floor(y));
    e.setButton(MouseEvent.BUTTON1);
    return e;
}

function mouseIn(box: PianoRollBox): MouseEvent {
    return mouseAt(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.8 * box.getHeight());
}

function keyOf(keycode: number): KeyEvent {
    const e = new KeyEvent();
    e.keycode = keycode;
    return e;
}

function click(controller: FmInstrumentViewController, box: PianoRollBox): void {
    controller.processMousePressedEvent(mouseIn(box));
    controller.processMouseReleasedEvent(mouseIn(box));
}

describe("FmInstrumentViewTest", () => {
    it("findsTheKeysOfThePiano", () => {
        // Arrange: room for every octave, and for two ones
        const whole = new PianoKeyboard(new PianoRollBox(0.0, 100.0, 1000.0, 80.0), 60);
        const cut = new PianoKeyboard(new PianoRollBox(0.0, 100.0, 220.0, 80.0), 60);

        // Assert
        expectEq(24, whole.getFirstKey());
        expectEq(108, whole.getLastKey());
        expectEq(60, cut.getFirstKey());
        expectEq(84, cut.getLastKey());
        for (let key = 24; key <= 108; key++) {
            const box = whole.getKeyBox(key);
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
    });

    it("playsWithThePointerAndWithTheKeyboard", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const engine = new ListeningEngine();
        const controller = new FmInstrumentViewController(view, engine);
        const keyboard = view.getKeyboard();

        // Action: the pointer goes from C4 to D4, and the keyboard plays a C3 that repeats
        controller.processMousePressedEvent(mouseIn(keyboard.getKeyBox(60)));
        controller.processMouseDraggedEvent(mouseIn(keyboard.getKeyBox(62)));
        const sounding = view.isSounding(62) && !view.isSounding(60);
        controller.processMouseReleasedEvent(mouseIn(keyboard.getKeyBox(62)));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_RIGHT));
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_Z));
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_x));
        const released = controller.releaseKeys();

        // Assert
        const expected = [
            "program 0 Acoustic Grand Piano",
            "note on C4, velocity 110",
            "note off C4",
            "program 0 Acoustic Grand Piano",
            "note on D4, velocity 110",
            "note off D4",
            "program 0 Acoustic Grand Piano",
            "note on C3, velocity 110",
            "note off C3",
            "program 0 Acoustic Grand Piano",
            "note on D4, velocity 110",
            "note off D4",
        ];
        expectTrue(sounding);
        expectTrue(released);
        expectEq(expected.length, engine.heard.size());
        for (let i = 0; i < expected.length; i++) {
            expectTrue(engine.heard.get(i).startsWith("channel 1: " + expected[i]));
        }
    });

    it("playsThePercussionAndShowsItsInstrument", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const engine = new ListeningEngine();
        const controller = new FmInstrumentViewController(view, engine);
        const picked = new LastPicked();
        controller.setListener(picked);

        // Action: the keys out of the percussion do not sound
        click(controller, view.getButtonBox(FmInstrumentViewPartKind.PERCUSSIONS));
        const first = picked.instrument;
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
    });

    it("choosesInstrumentsAndTheirParts", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const controller = new FmInstrumentViewController(view, null);
        const picked = new LastPicked();
        controller.setListener(picked);

        // Action
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_UP));
        const beforeTheFirst = picked.instrument;
        click(controller, view.getRowBox(3));
        const inTheList = picked.instrument;
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_DOWN));
        const next = picked.instrument;
        click(controller, view.getFieldBox(FmInstrumentSection.CARRIER, FmInstrumentPart.WAVEFORM));
        const waveform = picked.part;
        click(controller, view.getKeyOffsetBox());
        const offset = picked.part;
        click(controller, view.getFeedbackBox());
        const feedback = picked.part;
        click(controller, view.getVoiceButtonBox(1));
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
    });

    it("scrollsTheListToTheInstrumentShown", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const controller = new FmInstrumentViewController(view, null);

        // Action
        view.select(100, FmInstrumentPart.ofInstrument());
        view.reshape(900.0, 700.0);
        const revealed = view.getFirstRow();
        const wheel = mouseAt(20.0, 100.0);
        wheel.setClicks(-200);
        controller.processMouseWheelEvent(wheel);
        const top = view.getFirstRow();
        view.reshape(900.0, 700.0);
        const scroll = view.getListScrollBox();
        controller.processMousePressedEvent(mouseAt(scroll.getX() + 2.0, scroll.getBottom() - 1.0));

        // Assert: the wheel takes the list from the instrument shown, which it does not go back to
        expectTrue(revealed < 100 && revealed > 80);
        expectEq(0, top);
        expectEq(128 - 17, view.getFirstRow());
        expectTrue(view.getFirstRow() <= 128);
    });

    it("goesOnWhileTheNoteIsHeard", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const engine = new ListeningEngine();
        const controller = new FmInstrumentViewController(view, engine);
        controller.update(10.0);
        const still = controller.isAnimated();

        // Action
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_q));
        engine.sample = 0.3;
        controller.update(20.0);
        controller.update(20.1);
        const carrierLoss = view.getMonitor().getCarrierLoss();
        const firstSample = view.getFirstShownSample();
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_q));
        engine.sample = 0.0;
        for (let i = 0; i < 30; i++) {
            controller.update(20.2 + 0.1 * i);
        }

        // Assert: the clock of the note starts with it, and the wave is drawn from a crossing of zero
        expectFalse(still);
        expectNear(0.0, carrierLoss, 1.0e-9);
        expectNear(0.1, view.getMonitor().getPressedSeconds(), 0.02);
        expectNear(75.5, firstSample % 100, 0.6);
        expectFalse(controller.isAnimated());
    });

    it("paintsInsideTheSurface", () => {
        const widths = [900.0, 420.0, 60.0];
        const heights = [700.0, 300.0, 40.0];
        for (let i = 0; i < widths.length; i++) {
            // Arrange
            const view = viewOf(widths[i], heights[i]);
            view.select(130, new FmInstrumentPart(FmInstrumentSection.MODULATOR, 1, FmInstrumentPart.LEVEL));
            view.reshape(widths[i], heights[i]);
            view.pressKey(40);
            view.getMonitor().advance(0.05);

            // Action
            const list = new Gizmo2DDrawList();
            FmInstrumentViewPainter.paint(list, view, new FixedMeasurer());

            // Assert
            expectGt(list.getPrimitivesInDrawingOrder().length, 10);
            for (const p of list.getPrimitivesInDrawingOrder()) {
                for (let k = 0; i === 0 && k < p.getNumberOfVertices(); k++) {
                    expectTrue(p.getX(k) >= -0.001 && p.getX(k) <= widths[i] + 0.001);
                    expectTrue(p.getY(k) >= -0.001 && p.getY(k) <= heights[i] + 0.001);
                }
            }
        }
    });
});

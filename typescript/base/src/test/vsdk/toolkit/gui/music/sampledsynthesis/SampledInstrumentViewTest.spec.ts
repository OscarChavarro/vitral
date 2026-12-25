// Translation of java/base/src/test/vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentViewTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { InstrumentViewController } from "vsdk/toolkit/gui/music/InstrumentViewController.js";
import type { InstrumentViewListener } from "vsdk/toolkit/gui/music/InstrumentViewListener.js";
import { InstrumentViewPartKind } from "vsdk/toolkit/gui/music/InstrumentViewPartKind.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import type { PianoRollBox } from "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.js";
import { SampledEnvelope } from "vsdk/toolkit/media/music/synthesis/SampledEnvelope.js";
import { SampledInstrument } from "vsdk/toolkit/media/music/synthesis/SampledInstrument.js";
import { SampledInstrumentMap } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.js";
import { SampledInstrumentPart } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.js";
import { SampledInstrumentSection } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.js";
import { SampledInstrumentView } from "vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentView.js";
import { SampledInstrumentViewPainter } from "vsdk/toolkit/render/music/SampledInstrumentViewPainter.js";
import { SampledOscillation } from "vsdk/toolkit/media/music/synthesis/SampledOscillation.js";
import { SampledRegion } from "vsdk/toolkit/media/music/synthesis/SampledRegion.js";

/**
The tests of SampledInstrumentView, SampledInstrumentViewPainter, SampledVoiceMonitor and SampledEnvelopeCurve.
*/
class LastPicked implements InstrumentViewListener {
    public instrument: number = -1;
    public part: SampledInstrumentPart = SampledInstrumentPart.ofInstrument();

    public instrumentPartPicked(inInstrument: number, element: number): void {
        this.instrument = inInstrument;
        this.part = SampledInstrumentPart.ofNumber(element);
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

describe("SampledInstrumentViewTest", () => {
    /**
    A second of a square wave of 100 samples at 22050 Hz, with the second half as its loop
    */
    const regionOf = (root: number, low: number, high: number, looped: boolean): SampledRegion => {
        const samples = new Int16Array(22050);
        for (let i = 0; i < samples.length; i++) {
            samples[i] = i % 100 < 50 ? 16384 : -16384;
        }
        const region = new SampledRegion(samples, 22050, root);
        region.setPitches(low, high);
        if (looped) {
            region.setLoop(11000.0, 22000.0, true);
        }
        const levels: number[] = [0.0, 6.0, 12.0, 96.0, 96.0, 96.0];
        const speeds: number[] = [960.0, 60.0, 60.0, 420.0, 1000.0, 1000.0];
        region.setEnvelope(new SampledEnvelope(levels, speeds, looped));
        region.setTremolo(new SampledOscillation(5.0, 0.25, 1.0));
        return region;
    };

    const instrumentOf = (looped: boolean, regions: number): SampledInstrument => {
        const list = new ArrayList<SampledRegion>();
        for (let i = 0; i < regions; i++) {
            list.add(regionOf(48.0 + 24.0 * i, 36.0 + 24.0 * i, 59.0 + 24.0 * i, looped));
        }
        return new SampledInstrument("", list);
    };

    /**
    The program 0 is a file of two regions, and the percussion has the keys from 27 to 38 but the 30
    */
    const viewOf = (width: number, height: number): SampledInstrumentView => {
        const map = new SampledInstrumentMap();
        map.setProgramFile(0, "piano");
        map.setProgramFile(1, "piano");
        map.setProgramFile(2, "organ");
        for (let key = 27; key <= 38; key++) {
            map.setPercussionFile(key, key === 30 ? "" : "drum" + key);
        }
        const view = new SampledInstrumentView(map, ".pat", "The patches");
        view.addInstrument("piano", instrumentOf(true, 2));
        view.addInstrument("drum38", instrumentOf(false, 1));
        view.reshape(width, height);
        return view;
    };

    const mouseIn = (box: PianoRollBox): MouseEvent => {
        const e = new MouseEvent();
        e.setX(Math.trunc(box.getX() + 0.5 * box.getWidth()));
        e.setY(Math.trunc(box.getY() + 0.8 * box.getHeight()));
        e.setButton(MouseEvent.BUTTON1);
        return e;
    };

    const click = (controller: InstrumentViewController, box: PianoRollBox): void => {
        controller.processMousePressedEvent(mouseIn(box));
        controller.processMouseReleasedEvent(mouseIn(box));
    };

    const keyOf = (keycode: number): KeyEvent => {
        const e = new KeyEvent();
        e.setKeycode(keycode);
        return e;
    };

    it("AsksForTheFilesThatItNeeds", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);

        // Action
        const ofThePiano = view.getMissingFiles().size();
        view.select(2, SampledInstrumentPart.ofInstrument());
        const ofTheOrgan = view.getMissingFiles();
        const reading = view.getMissingText();
        const silent = !view.hasSound(60);
        view.refuseFile("organ");
        const refused = view.getMissingText();
        view.select(view.findInstrument("DRUM28"), SampledInstrumentPart.ofInstrument());
        const ofThePercussion = view.getMissingFiles();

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
    });

    it("ShowsTheRegionOfTheKeyThatPlays", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const controller = new InstrumentViewController(view, null);

        // Action: the Q plays the C4, the next region, and then the C3 of the first one
        controller.processKeyPressedEvent(keyOf(KeyEvent.KEY_q));
        const high = view.getRegionIndex();
        const sound = view.getLineText(SampledInstrumentView.SOUND, 0);
        controller.update(5.0);
        controller.update(5.1);
        const loss = view.getMonitor().getLoss();
        const position = view.getMonitor().getPosition();
        controller.processKeyReleasedEvent(keyOf(KeyEvent.KEY_q));
        controller.update(5.2);
        controller.update(5.4);
        const active = controller.isAnimated() && view.isMonitorActive();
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
    });

    it("ChoosesTheRegionsAndTheirParts", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        const controller = new InstrumentViewController(view, null);
        const picked = new LastPicked();
        controller.setListener(picked);

        // Action
        click(controller, view.getRegionBox(0));
        const region = picked.part;
        const key = view.getShownKey();
        click(controller, view.getLoopBox());
        const loop = picked.part;
        click(controller, view.getLineBox(SampledInstrumentView.ENVELOPE, 3));
        const tremolo = picked.part;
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
    });

    it("APercussionWithoutALoopPlaysToItsEnd", () => {
        // Arrange
        const view = viewOf(900.0, 700.0);
        view.select(139, SampledInstrumentPart.ofInstrument());

        // Action: the envelope goes by itself to the silence in 0.5 seconds
        view.pressKey(38);
        view.releaseKey(38);
        view.advanceMonitor(0.25);
        const loss = view.getMonitor().getLoss();
        view.advanceMonitor(0.2);
        const before = view.isMonitorActive();
        view.advanceMonitor(0.2);

        // Assert
        expectNear(9.0, loss, 1e-9);
        expectTrue(before);
        expectFalse(view.isMonitorActive());
        expectEq("not heard: it plays to its end", view.getLineText(SampledInstrumentView.ENVELOPE, 2));
        expectEq("none: it is heard once", view.getLineText(SampledInstrumentView.RECORDING, 3));
    });

    it("PaintsInsideTheSurface", () => {
        const widths: number[] = [900.0, 420.0, 60.0];
        const heights: number[] = [700.0, 300.0, 40.0];
        const instruments: number[] = [0, 2, 139];
        for (let i = 0; i < widths.length; i++) {
            for (let j = 0; j < instruments.length; j++) {
                // Arrange
                const view = viewOf(widths[i]!, heights[i]!);
                view.select(instruments[j]!, new SampledInstrumentPart(SampledInstrumentSection.LOOP, 0));
                view.reshape(widths[i]!, heights[i]!);
                if (view.hasSound(38)) {
                    view.pressKey(38);
                    view.advanceMonitor(0.05);
                }

                // Action
                const list = new Gizmo2DDrawList();
                SampledInstrumentViewPainter.paint(list, view, new FixedMeasurer());

                // Assert
                expectGt(list.getPrimitivesInDrawingOrder().length, 10);
                for (const p of list.getPrimitivesInDrawingOrder()) {
                    for (let k = 0; i === 0 && k < p.getNumberOfVertices(); k++) {
                        expectTrue(p.getX(k) >= -0.001 && p.getX(k) <= widths[i]! + 0.001);
                        expectTrue(p.getY(k) >= -0.001 && p.getY(k) <= heights[i]! + 0.001);
                    }
                }
            }
        }
    });
});

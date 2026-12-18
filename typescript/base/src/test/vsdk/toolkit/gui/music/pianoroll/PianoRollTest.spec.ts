// Translation of java/base/src/test/vsdk/toolkit/gui/music/pianoroll/PianoRollTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { MidiPianoRollTracks } from "vsdk/toolkit/gui/music/pianoroll/MidiPianoRollTracks.js";
import { MidiDeviceOutput } from "vsdk/toolkit/media/music/MidiDeviceOutput.js";
import type { MidiOutput } from "vsdk/toolkit/media/music/MidiOutput.js";
import { PianoRollPart } from "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.js";
import { MidiPlayer } from "vsdk/toolkit/media/music/MidiPlayer.js";
import { MidiPlayerState } from "vsdk/toolkit/media/music/MidiPlayerState.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import { PianoRoll } from "vsdk/toolkit/gui/music/pianoroll/PianoRoll.js";
import { PianoRollController } from "vsdk/toolkit/gui/music/pianoroll/PianoRollController.js";
import { PianoRollPainter } from "vsdk/toolkit/render/music/PianoRollPainter.js";
import { PianoRollPartKind } from "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.js";
import type { MidiSynthesizer } from "vsdk/toolkit/media/music/MidiSynthesizer.js";
import type { PianoRollListener } from "vsdk/toolkit/gui/music/pianoroll/PianoRollListener.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { FakeSoundDevice } from "../../../media/music/FakeSoundDevice.js";

class SilentSynthesizer implements MidiSynthesizer {
    public reset(): void {}

    public processEvent(): void {}

    public setChannelAudible(): void {}

    public render(): void {}
}

class LastPicked implements PianoRollListener {
    public event = -1;
    public requests = 0;

    public eventPicked(inEvent: number): void {
        this.event = inEvent;
    }

    public outputsRequested(): void {
        this.requests++;
    }
}

class WideText implements InputGizmo2DPainter.TextMeasurer {
    public getTextWidth(text: string, fontSize: number): number {
        return Math.trunc((text.length * fontSize) / 2);
    }

    public getTextHeight(fontSize: number): number {
        return fontSize;
    }
}

/**
The tests of PianoRoll, MidiPianoRollTracks, PianoRollController and PianoRollPainter.
*/
describe("PianoRollTest", () => {
    /**
    At 100 ticks in a second, 20 seconds: a guitar in the channel 1 with a volume that changes, and a drum in the 10
    */
    const sequence = (): MidiSequence => {
        const track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 0, 30, 0));
        track.addEvent(MidiEvent.ofController(100, 0, MidiEventController.VOLUME, 90));
        track.addEvent(MidiEvent.ofChannel(200, MidiEventCommand.NOTE_ON, 0, 60, 100));
        track.addEvent(MidiEvent.ofChannel(300, MidiEventCommand.NOTE_OFF, 0, 60, 0));
        track.addEvent(MidiEvent.ofChannel(400, MidiEventCommand.NOTE_ON, 9, 38, 100));
        track.addEvent(MidiEvent.ofChannel(2000, MidiEventCommand.NOTE_OFF, 9, 38, 0));
        const tracks = new ArrayList<MidiTrack>();
        tracks.add(track);
        return new MidiSequence(MidiSequence.ONE_TRACK, 50, tracks);
    };

    const rollOf = (width: number): PianoRoll => {
        const roll = new PianoRoll(MidiPianoRollTracks.tracksOf(sequence()), 20.0, "D_TEST", 0.0);
        roll.reshape(width, 600.0);
        return roll;
    };

    const mouseAt = (x: number, y: number): MouseEvent => {
        const e = new MouseEvent();
        e.setX(Math.trunc(Math.round(x)));
        e.setY(Math.trunc(Math.round(y)));
        e.setButton(MouseEvent.BUTTON1);
        return e;
    };

    const click = (controller: PianoRollController, x: number, y: number): void => {
        controller.processMousePressedEvent(mouseAt(x, y));
        controller.processMouseReleasedEvent(mouseAt(x, y));
    };

    const clickOn = (controller: PianoRollController, kind: PianoRollPartKind, track: number): void => {
        const box = controller.getRoll().getBox(kind, track);
        click(controller, box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight());
    };

    it("MakesATrackOfEachChannel", () => {
        // Action
        const tracks = MidiPianoRollTracks.tracksOf(sequence());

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
    });

    it("PlacesItsPartsWithoutOverlaps", () => {
        // Arrange
        const wide = rollOf(1200.0);
        const narrow = rollOf(250.0);

        // Action and assert: the strips fill the width, or scroll when they do not fit
        expectEq(2, wide.getStripCount());
        expectNear(0.0, wide.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight(), 1.0e-9);
        expectGt(narrow.getBox(PianoRollPartKind.MIXER_SCROLL, -1).getHeight(), 0.0);
        narrow.moveMixer(1000.0);
        expectNear(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);
        const note = wide.getNoteBox(wide.getTrack(0).getNote(0));
        const found = wide.findPart(note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
        expectTrue(found.getKind() === PianoRollPartKind.NOTE);
        expectEq(0, found.getTrack());
        expectNear(wide.getSecondWidth(), note.getWidth(), 1.0e-9);
        expectEq(60, wide.getKeyAt(note.getY() + 0.5 * note.getHeight()));
        expectTrue(wide.findPart(-5.0, -5.0).getKind() === PianoRollPartKind.NONE);
    });

    it("ZoomsAroundTheSecondThatStays", () => {
        // Arrange
        const roll = rollOf(1200.0);
        roll.zoomTime(4.0, 0.0);
        roll.setFirstSecond(8.0);
        const before = roll.getXOf(10.0);

        // Action
        roll.zoomTime(1.5, 10.0);

        // Assert
        expectNear(before, roll.getXOf(10.0), 1.0e-6);
        roll.fit();
        expectNear(0.0, roll.getFirstSecond(), 1.0e-9);
        expectNear(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondWidth(), 1.0e-6);
    });

    it("PlaysMixesAndPicksWithTheMouse", () => {
        // Arrange
        const device = new FakeSoundDevice(true);
        const player = new MidiPlayer(sequence(), new MidiDeviceOutput("test", new SilentSynthesizer(), device));
        const roll = rollOf(1200.0);
        const controller = new PianoRollController(roll, player);
        const picked = new LastPicked();
        controller.setListener(picked);

        // Action and assert: play and pause
        clickOn(controller, PianoRollPartKind.PLAY, -1);
        expectTrue(player.getState() === MidiPlayerState.PLAYING);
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
        const note = roll.getNoteBox(roll.getTrack(0).getNote(0));
        click(controller, note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
        expectEq(2, picked.event);
        expectEq(2, roll.getSelectedEvent());
        clickOn(controller, PianoRollPartKind.STOP, -1);
        expectTrue(player.getState() === MidiPlayerState.STOPPED);
        controller.dispose();
    });

    it("PaintsInsideTheSurface", () => {
        // Arrange
        const roll = rollOf(700.0);
        const list = new Gizmo2DDrawList();

        // Action
        PianoRollPainter.paint(list, roll, new WideText());

        // Assert
        let inside = true;
        let polygons = 0;
        const primitives = list.getPrimitivesInDrawingOrder();
        for (let i = 0; i < primitives.length; i++) {
            const primitive = primitives[i]!;
            if (primitive.getKind() !== Gizmo2DDrawList.Kind.POLYGON) {
                continue;
            }
            polygons++;
            for (let k = 0; k < primitive.getNumberOfVertices(); k++) {
                inside =
                    inside &&
                    primitive.getX(k) >= -1.0 &&
                    primitive.getX(k) <= 701.0 &&
                    primitive.getY(k) >= -1.0 &&
                    primitive.getY(k) <= 601.0;
            }
        }
        expectGt(polygons, 100);
        expectTrue(inside);
    });

    const outputOf = (name: string, device: FakeSoundDevice): MidiOutput => {
        return new MidiDeviceOutput(name, new SilentSynthesizer(), device);
    };

    it("AsksForTheOutputsAndGoesFromOneToAnother", () => {
        // Arrange
        const inner = new FakeSoundDevice(true);
        const port = new FakeSoundDevice(true);
        const roll = rollOf(1200.0);
        const controller = new PianoRollController(roll, new MidiPlayer(sequence(), outputOf("inner", inner)));
        const listener = new LastPicked();
        controller.setListener(listener);
        const outputs = new ArrayList<MidiOutput>();
        outputs.add(outputOf("inner", inner));
        const all = new ArrayList<MidiOutput>(outputs);
        all.add(outputOf("port", port));

        // Action and assert: with one output, the listener is asked for the other ones
        controller.setOutputs(outputs);
        expectEq("inner", roll.getOutputName());
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq(1, listener.requests);
        controller.refuseOutputs("not here");
        expectEq("not here", roll.describe(new PianoRollPart(PianoRollPartKind.OUTPUT, -1, -1)));
        controller.setOutputs(all);
        expectEq(0, controller.getSelectedOutput());
        controller.playOrPause();
        clickOn(controller, PianoRollPartKind.OUTPUT, -1);
        expectEq("port", roll.getOutputName());
        expectFalse(inner.isOpen());
        expectTrue(port.isOpen());
        expectEq(1, listener.requests);
        // The port is disconnected
        controller.setOutputs(outputs);
        expectEq("inner", roll.getOutputName());
        expectTrue(inner.isOpen());
        controller.dispose();
    });

    it("TheOutputGoesToASecondRowInANarrowRoll", () => {
        // Arrange
        const wide = rollOf(1200.0);
        const narrow = rollOf(590.0);

        // Action
        wide.setOutputName("inner");
        narrow.setOutputName("inner");
        const outputOfTheWide = wide.getBox(PianoRollPartKind.OUTPUT, -1);
        const outputOfTheNarrow = narrow.getBox(PianoRollPartKind.OUTPUT, -1);

        // Assert
        expectNear(wide.getBox(PianoRollPartKind.PLAY, -1).getY(), outputOfTheWide.getY(), 1.0e-9);
        expectNear(
            narrow.getBox(PianoRollPartKind.PLAY, -1).getY() + PianoRoll.ROLL_BAR_HEIGHT,
            outputOfTheNarrow.getY(),
            1.0e-9,
        );
        expectTrue(outputOfTheNarrow.getRight() < narrow.getWidth());
        expectNear(narrow.getRollBarBox().getBottom() + PianoRoll.RULER_HEIGHT, narrow.getNotesBox().getY(), 1.0e-9);
    });
});

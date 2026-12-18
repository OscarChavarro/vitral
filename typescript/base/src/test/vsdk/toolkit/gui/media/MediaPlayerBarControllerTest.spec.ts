// Port of java/base/src/test/vsdk/toolkit/gui/media/MediaPlayerBarControllerTest.java
import { describe, expect, it } from "vitest";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import { MediaPlayerBar } from "vsdk/toolkit/gui/media/MediaPlayerBar.js";
import { MediaPlayerBarController } from "vsdk/toolkit/gui/media/MediaPlayerBarController.js";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import { PcmSoundPlayer } from "vsdk/toolkit/media/sound/PcmSoundPlayer.js";
import { FakePcmSoundOutput } from "../../media/sound/FakePcmSoundOutput.js";

const DURATION = 10.0;

const controllerOf = (output: FakePcmSoundOutput): MediaPlayerBarController => {
    const controller = new MediaPlayerBarController(new MediaPlayerBar());
    controller.getBar().reshape(800, 600);
    controller.showPlayer(new PcmSoundPlayer(new PcmSound(1, 1, 8, new Uint8Array(10)), output), "arpeggio");
    return controller;
};

/** An event of the button 1 on the middle line of the bar, at a place along it in the units of the scene */
const eventAt = (bar: MediaPlayerBar, along: number): MouseEvent => {
    const pixelsPerUnit = (bar.getPanelHeight() * bar.getCamera().getOrthogonalZoom()) / 2.0;
    const e = new MouseEvent();
    e.setButton(MouseEvent.BUTTON1);
    e.setX(
        Math.round(
            bar.getPanelX() + bar.getPanelWidth() / 2.0 + (along - MediaPlayerBar.PLATE_LENGTH / 2.0) * pixelsPerUnit,
        ),
    );
    e.setY(bar.getPanelY() + Math.trunc(bar.getPanelHeight() / 2));
    return e;
};

const click = (controller: MediaPlayerBarController, along: number): void => {
    const e = eventAt(controller.getBar(), along);
    expect(controller.processMousePressedEvent(e)).toBe(true);
    expect(controller.processMouseReleasedEvent(e)).toBe(true);
};

/**
The mouse events over the bar of a sound of 10 seconds, in a surface of 800x600 pixels, and what its player does.
*/
describe("MediaPlayerBarControllerTest", () => {
    it("theSameButtonPlaysAndPausesAndTheOtherStops", () => {
        const output = new FakePcmSoundOutput(DURATION);
        const controller = controllerOf(output);
        const bar = controller.getBar();

        expect(bar.getTitle()).toBe("arpeggio");
        expect(bar.getDuration()).toBe(DURATION);
        expect(controller.isAnimated()).toBe(false);
        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        expect(bar.getState()).toBe(MediaPlayerBar.PLAYING);
        expect(controller.isAnimated()).toBe(true);
        output.advance(3.0);
        controller.update();
        expect(bar.getPosition()).toBe(3.0);
        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        expect(bar.getState()).toBe(MediaPlayerBar.PAUSED);
        click(controller, MediaPlayerBar.STOP_CENTER);
        expect(bar.getState()).toBe(MediaPlayerBar.STOPPED);
        expect(bar.getPosition()).toBe(0);
    });

    it("theSoundWaitsWhileItsKnobIsDraggedAndGoesOnFromThere", () => {
        const output = new FakePcmSoundOutput(DURATION);
        const controller = controllerOf(output);
        const bar = controller.getBar();
        const player = controller.getPlayer()!;
        const middle = (MediaPlayerBar.TRACK_START + MediaPlayerBar.TRACK_END) / 2.0;

        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        controller.processMousePressedEvent(eventAt(bar, middle));
        expect(player.getState()).toBe(PcmSoundPlayer.PAUSED);
        expect(Math.abs(player.getPosition() - 5.0)).toBeLessThan(0.2);
        expect(controller.processMouseDraggedEvent(eventAt(bar, MediaPlayerBar.PLATE_LENGTH + 5.0))).toBe(true);
        expect(player.getPosition()).toBe(DURATION);
        controller.processMouseDraggedEvent(eventAt(bar, middle));
        controller.processMouseReleasedEvent(eventAt(bar, middle));
        expect(player.getState()).toBe(PcmSoundPlayer.PLAYING);
        expect(Math.abs(bar.getPosition() - 5.0)).toBeLessThan(0.2);
        player.pause();
        click(controller, middle);
        expect(player.getState()).toBe(PcmSoundPlayer.PAUSED);
    });

    it("thereIsOneMoreFrameAfterTheEndOfTheSound", () => {
        const output = new FakePcmSoundOutput(DURATION);
        const controller = controllerOf(output);

        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        output.advance(DURATION);
        expect(controller.isAnimated()).toBe(true);
        controller.update();
        expect(controller.getBar().getState()).toBe(MediaPlayerBar.STOPPED);
        expect(controller.isAnimated()).toBe(false);
    });

    it("theEventsOutOfTheBarAreNotItsOwn", () => {
        const output = new FakePcmSoundOutput(DURATION);
        const controller = controllerOf(output);
        const bar = controller.getBar();
        const out = eventAt(bar, MediaPlayerBar.PLATE_LENGTH / 2.0);
        out.setY(10);
        const other = eventAt(bar, MediaPlayerBar.PLAY_PAUSE_CENTER);
        other.setButton(MouseEvent.BUTTON3);

        expect(controller.processMousePressedEvent(out)).toBe(false);
        expect(controller.processMousePressedEvent(other)).toBe(false);
        expect(controller.processMouseDraggedEvent(out)).toBe(false);
        expect(controller.processMouseReleasedEvent(out)).toBe(false);
        expect(controller.processMouseMovedEvent(out)).toBe(false);
        expect(controller.processMouseMovedEvent(other)).toBe(true);
        expect(bar.getHoveredPart()).toBe(MediaPlayerBar.PLAY_PAUSE);
        controller.showPlayer(null, "");
        expect(output.isDisposed()).toBe(true);
        expect(controller.processMousePressedEvent(eventAt(bar, MediaPlayerBar.STOP_CENTER))).toBe(false);
        expect(controller.isAnimated()).toBe(false);
    });
});

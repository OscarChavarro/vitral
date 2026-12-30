// Port of java/base/src/test/vsdk/toolkit/gui/media/MediaPlayerBarTest.java
import { describe, it } from "vitest";
import { expectEq, expectGe, expectGt, expectLt, expectTrue, expectFalse } from "../../GTestAssertions.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { MediaPlayerBar } from "vsdk/toolkit/gui/media/MediaPlayerBar.js";

/**
The control bar of a media player in a surface of 800x600 pixels: its panel, the parts found with the ray of the
pointer, the buttons clicked, the button that plays and pauses, and the knob dragged along the timeline.
*/
const bar = (): MediaPlayerBar => {
    const result = new MediaPlayerBar();
    result.reshape(800, 600);
    result.setDuration(10.0);
    return result;
};

/** The point of the surface where a point of the scene is seen: the inverse of `MediaPlayerBar.rayAt` */
const surfacePointOf = (bar: MediaPlayerBar, point: Vector3Dd): [number, number] => {
    const camera = bar.getCamera();
    const width = bar.getPanelWidth();
    const height = bar.getPanelHeight();
    const d = point.subtract(camera.getPosition());
    const u = (-d.dotProduct(camera.getLeft()) * camera.getOrthogonalZoom()) / ((2.0 * width) / height);
    const v = (d.dotProduct(camera.getUp()) * camera.getOrthogonalZoom()) / 2.0;
    return [bar.getPanelX() + u * width + width / 2.0, bar.getPanelY() + height / 2.0 - v * height];
};

/** The point of the surface where the middle of the top of a part is seen */
const pointOf = (bar: MediaPlayerBar, part: number): [number, number] => {
    switch (part) {
        case MediaPlayerBar.PLAY_PAUSE:
            return surfacePointOf(
                bar,
                new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER - 0.3, 0.0, MediaPlayerBar.BUTTON_HEIGHT),
            );
        case MediaPlayerBar.STOP:
            return surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.STOP_CENTER, 0.0, MediaPlayerBar.BUTTON_HEIGHT));
        case MediaPlayerBar.TRACK:
            return surfacePointOf(bar, new Vector3Dd(10.0, 0.0, MediaPlayerBar.TRACK_HEIGHT));
        case MediaPlayerBar.KNOB:
            return surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.TRACK_START, 0.0, MediaPlayerBar.KNOB_HEIGHT));
        default:
            return surfacePointOf(bar, new Vector3Dd(16.2, 0.9, 0.0));
    }
};

const visibleBodies = (b: MediaPlayerBar): number => {
    let count = 0;
    for (let i = 0; i < b.getBodyCount(); i++) {
        if (b.isBodyVisible(i)) {
            count++;
        }
    }
    return count;
};

describe("MediaPlayerBarTest", () => {
    it("placesTheViewAtTheBottomOfTheSurfaceWithTheTextsAtItsRight", () => {
        const b = bar();

        expectEq(MediaPlayerBar.PANEL_HEIGHT, b.getPanelHeight());
        expectEq(800 - 2 * MediaPlayerBar.MARGIN - MediaPlayerBar.TEXT_SPACE, b.getPanelWidth());
        b.reshape(1600, 600);
        expectGt(b.getPanelWidth(), 7 * b.getPanelHeight());
        expectLt(b.getPanelWidth(), 9 * b.getPanelHeight());
        b.reshape(800, 600);
        expectEq(Math.trunc((800 - b.getPanelWidth() - MediaPlayerBar.TEXT_SPACE) / 2), b.getPanelX());
        expectEq(600 - MediaPlayerBar.MARGIN - MediaPlayerBar.PANEL_HEIGHT, b.getPanelY());
        expectEq(MediaPlayerBar.MARGIN, b.getViewportY());
        expectTrue(b.contains(b.getPanelX() + 1, 550));
        expectFalse(b.contains(400, 100));
        expectEq(MediaPlayerBar.NONE, b.pickPart(400, 100));
    });

    it("outOfItsBodiesThePointerIsNotForTheBar", () => {
        const b = bar();
        const top = b.getPanelY() + 1.0;
        const x = b.getPanelX() + b.getPanelWidth() / 2.0;

        expectTrue(b.contains(x, top));
        expectEq(MediaPlayerBar.NONE, b.pickPart(x, top));
        expectEq(MediaPlayerBar.NONE, b.press(x, top));
        expectEq(MediaPlayerBar.NONE, b.release(x, top));
    });

    it("findsEveryPartWithTheRayOfThePointer", () => {
        const b = bar();

        for (let part = MediaPlayerBar.PLAY_PAUSE; part <= MediaPlayerBar.BASE; part++) {
            const point = pointOf(b, part);
            expectEq(part, b.pickPart(point[0], point[1]), "part " + part);
        }
        const play = pointOf(b, MediaPlayerBar.PLAY_PAUSE);
        const track = pointOf(b, MediaPlayerBar.TRACK);
        const stop = pointOf(b, MediaPlayerBar.STOP);
        expectLt(play[0], track[0]);
        expectLt(track[0], stop[0]);
    });

    it("clicksAButtonReleasedWhereItWasPressed", () => {
        const b = bar();
        const play = pointOf(b, MediaPlayerBar.PLAY_PAUSE);
        const stop = pointOf(b, MediaPlayerBar.STOP);

        expectEq(MediaPlayerBar.PLAY_PAUSE, b.press(play[0], play[1]));
        expectEq(MediaPlayerBar.PLAY_PAUSE, b.getPressedPart());
        expectEq(MediaPlayerBar.PLAY_PAUSE, b.release(play[0], play[1]));
        expectEq(MediaPlayerBar.NONE, b.getPressedPart());

        b.press(play[0], play[1]);
        expectEq(MediaPlayerBar.NONE, b.release(stop[0], stop[1]));
        expectEq(MediaPlayerBar.STOP, b.press(stop[0], stop[1]));
        expectEq(MediaPlayerBar.STOP, b.release(stop[0], stop[1]));
    });

    it("theButtonThatPlaysPausesWhileThePlayerPlays", () => {
        const b = bar();
        const pause = surfacePointOf(
            b,
            new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER - 0.425, 0.0, MediaPlayerBar.BUTTON_HEIGHT),
        );

        expectEq(6, visibleBodies(b));
        b.setState(MediaPlayerBar.PLAYING);
        expectEq(7, visibleBodies(b));
        expectEq(MediaPlayerBar.PLAY_PAUSE, b.pickPart(pause[0], pause[1]));
        const gap = surfacePointOf(b, new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER, 0.0, 0.0));
        expectEq(MediaPlayerBar.PLAY_PAUSE, b.pickPart(gap[0], gap[1]));
        const belowTheTrack = surfacePointOf(b, new Vector3Dd(10.0, -1.0, 0.0));
        expectEq(MediaPlayerBar.TRACK, b.pickPart(belowTheTrack[0], belowTheTrack[1]));
        const frontOfStop = surfacePointOf(
            b,
            new Vector3Dd(
                MediaPlayerBar.STOP_CENTER,
                -MediaPlayerBar.PLATE_DEPTH / 2.0,
                -MediaPlayerBar.PLATE_THICKNESS / 2.0,
            ),
        );
        expectEq(MediaPlayerBar.STOP, b.pickPart(frontOfStop[0], frontOfStop[1]));
        b.setState(MediaPlayerBar.PAUSED);
        expectEq(6, visibleBodies(b));
        expectEq(1.0, b.getColor(MediaPlayerBar.PLAY_PAUSE).r());
    });

    it("dragsTheKnobAlongTheTimeline", () => {
        const b = bar();
        const track = pointOf(b, MediaPlayerBar.TRACK);

        expectEq(MediaPlayerBar.TRACK, b.press(track[0], track[1]));
        expectTrue(b.isScrubbing());
        expectGe(b.getPosition(), 0.0);
        expectLt(b.getPosition(), 10.0);
        expectTrue(b.drag(b.getPanelX() + b.getPanelWidth() - 1, track[1]));
        expectEq(10.0, b.getPosition());
        b.drag(b.getPanelX(), track[1]);
        expectEq(0.0, b.getPosition());
        expectEq(MediaPlayerBar.TRACK, b.release(b.getPanelX(), track[1]));
        expectFalse(b.isScrubbing());
    });

    it("thePlateTakesThePointerAndDoesNothing", () => {
        const b = bar();
        const base = pointOf(b, MediaPlayerBar.BASE);

        expectEq(MediaPlayerBar.BASE, b.press(base[0], base[1]));
        expectFalse(b.drag(base[0] + 10.0, base[1] - 10.0));
        expectEq(MediaPlayerBar.NONE, b.release(base[0], base[1]));
        expectEq(0.0, b.getPosition());
    });

    it("keepsThePositionInsideTheDuration", () => {
        const b = bar();

        b.setPosition(12.0);
        expectEq(10.0, b.getPosition());
        b.setPosition(-1.0);
        expectEq(0.0, b.getPosition());
        b.setPosition(8.0);
        b.setDuration(4.0);
        expectEq(4.0, b.getPosition());
    });

    it("formatsTheTimes", () => {
        expectEq("0:00.00", MediaPlayerBar.formatTime(0.0));
        expectEq("1:01.26", MediaPlayerBar.formatTime(61.257));
        expectEq("0:10.00", MediaPlayerBar.formatTime(9.999));
    });
});

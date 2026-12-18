// Port of java/base/src/test/vsdk/toolkit/render/MediaPlayerBarPainterTest.java
import { describe, it } from "vitest";
import { expectEq, expectNe } from "../GTestAssertions.js";
import { MediaPlayerBar } from "vsdk/toolkit/gui/media/MediaPlayerBar.js";
import { MediaPlayerBarPainter } from "vsdk/toolkit/render/MediaPlayerBarPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";

/**
The tests of MediaPlayerBarPainter, with a measurer of 10 pixels per character, in a surface of 800x600 pixels.
*/
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string, _fontSize: number): number => 10 * text.length,
    getTextHeight: (fontSize: number): number => fontSize,
};

/** The last label with a text, the white one over its shadow */
const labelOf = (list: Gizmo2DDrawList, text: string): Gizmo2DDrawList.Primitive | null => {
    let found: Gizmo2DDrawList.Primitive | null = null;
    for (const primitive of list.getPrimitivesInDrawingOrder()) {
        if (primitive.getText() === text) {
            found = primitive;
        }
    }
    return found;
};

describe("MediaPlayerBarPainterTest", () => {
    it("theTextsAtTheRightTellTheTitleThePositionTheDurationAndTheState", () => {
        // Arrange
        const bar = new MediaPlayerBar();
        bar.reshape(800, 600);
        bar.setTitle("arpeggio");
        bar.setDuration(1.1);
        bar.setPosition(0.25);
        bar.setState(MediaPlayerBar.PAUSED);
        const list = new Gizmo2DDrawList();

        // Action
        MediaPlayerBarPainter.paint(list, bar, MEASURER);

        // Assert
        const time = "0:00.25 / 0:01.10  paused";
        expectEq(time, MediaPlayerBarPainter.getTimeText(bar));
        const title = labelOf(list, "arpeggio");
        const timeLabel = labelOf(list, time);
        expectNe(null, title);
        expectNe(null, timeLabel);
        const left = bar.getPanelX() + bar.getPanelWidth() + MediaPlayerBarPainter.PADDING;
        const middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
        expectEq(left + 40.0, title!.getX(0));
        expectEq(middle - MediaPlayerBarPainter.LINE_HEIGHT / 2.0, title!.getY(0));
        expectEq(left + (10.0 * time.length) / 2.0, timeLabel!.getX(0));
        expectEq(middle + MediaPlayerBarPainter.LINE_HEIGHT / 2.0, timeLabel!.getY(0));
        expectEq(4, list.getPrimitivesInDrawingOrder().length);
        const shadow = list.getPrimitivesInDrawingOrder()[0]!;
        expectEq("arpeggio", shadow.getText());
        expectEq(title!.getX(0) + MediaPlayerBarPainter.SHADOW_OFFSET, shadow.getX(0));
    });

    it("withoutATitleOnlyTheTimeIsTold", () => {
        const bar = new MediaPlayerBar();
        const list = new Gizmo2DDrawList();

        MediaPlayerBarPainter.paint(list, bar, MEASURER);

        const time = labelOf(list, "0:00.00 / 0:00.00  stopped");
        expectNe(null, time);
        expectEq(bar.getPanelY() + bar.getPanelHeight() / 2.0, time!.getY(0));
        expectEq(2, list.getPrimitivesInDrawingOrder().length);
    });
});

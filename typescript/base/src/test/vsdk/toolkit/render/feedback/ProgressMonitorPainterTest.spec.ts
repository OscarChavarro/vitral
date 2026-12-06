// Port of java/base/src/test/vsdk/toolkit/render/feedback/ProgressMonitorPainterTest.java
import { describe, expect, it } from "vitest";
import { ProgressMonitorInRam } from "vsdk/toolkit/gui/feedback/ProgressMonitorInRam.js";
import { ProgressMonitorPainter } from "vsdk/toolkit/render/feedback/ProgressMonitorPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

/**
Exercises the bar of a progress monitor.
*/
describe("ProgressMonitorPainterTest", () => {
    it("given_monitorAtAQuarter_when_painted_then_isAFrameItsInteriorAndAQuarterBar", () => {
        // 1. Arrange
        const monitor = new ProgressMonitorInRam();
        const list = new Gizmo3DDrawList();

        monitor.update(0, 100, 25);

        // Action
        ProgressMonitorPainter.paint(list, monitor, 1, 2, 4, 1);

        // Assert
        expect(list.getPrimitives()).toHaveLength(3);
        const frame = list.getPrimitives()[0]!;
        const interior = list.getPrimitives()[1]!;
        const bar = list.getPrimitives()[2]!;
        expect(frame.getColor(0).distance(ProgressMonitorPainter.FRAME_COLOR)).toBe(0);
        expect(interior.getColor(0).distance(ProgressMonitorPainter.BACKGROUND_COLOR)).toBe(0);
        expect(bar.getColor(0).distance(ProgressMonitorPainter.BAR_COLOR)).toBe(0);
        expect(frame.getVertex(0).x()).toBeCloseTo(1, 9);
        expect(frame.getVertex(2).x()).toBeCloseTo(5, 9);
        expect(interior.getVertex(0).x()).toBeCloseTo(1.05, 9);
        expect(interior.getVertex(2).y()).toBeCloseTo(2.95, 9);
        // A quarter of the interior width, (4 - 2*0.05)
        expect(bar.getVertex(0).x()).toBeCloseTo(1.05, 9);
        expect(Math.abs(bar.getVertex(2).x() - bar.getVertex(0).x() - 0.25 * 3.9)).toBeLessThan(EPS);
    });
});

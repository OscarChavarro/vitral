// Port of java/base/src/test/vsdk/toolkit/render/viewport/ViewportDecorationPainterTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { ViewportSet } from "vsdk/toolkit/gui/viewport/ViewportSet.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { ViewportDecorationPainter } from "vsdk/toolkit/render/viewport/ViewportDecorationPainter.js";

const EPS = 1.0e-9;

/**
Measures each character as 7 pixels wide, and the texts as tall as their
font size.
*/
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string, _fontSize: number): number => 7 * text.length,
    getTextHeight: (fontSize: number): number => fontSize,
};

function createSet(): ViewportSet {
    const set = ViewportSet.createStandardSet("test");

    set.resize(800, 600);
    return set;
}

/**
Exercises the decorations of the viewports shared by the adapters: border,
reference grid and title.
*/
describe("ViewportDecorationPainterTest", () => {
    it("given_selectedViewport_when_borderPainted_then_isAHighlightedFrameAroundABlackArea", () => {
        // 1. Arrange
        const set = createSet();
        const selected = set.getSelectedViewport()!;
        const list = new Gizmo3DDrawList();

        selected.setBorder(2);

        // Action
        ViewportDecorationPainter.paintBorder(list, set, selected);

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        const outer = list.getPrimitives()[0]!;
        const inner = list.getPrimitives()[1]!;
        expect(outer.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLE_FAN);
        expect(outer.getColor(0).equals(ViewportDecorationPainter.SELECTED_BORDER_COLOR)).toBe(true);
        expect(inner.getColor(0).equals(ViewportDecorationPainter.BORDER_INTERIOR_COLOR)).toBe(true);
        const x1 = selected.getStartXPercent() * 2 - 1;
        expect(outer.getVertex(0).x()).toBeCloseTo(x1, 9);
        // Two border widths of 2 pixels, in a surface 800 pixels wide
        expect(Math.abs(inner.getVertex(0).x() - outer.getVertex(0).x() - (2 * 2 * 2.0) / 800)).toBeLessThan(EPS);
    });

    it("given_otherViewports_when_borderPainted_then_isPlainOrMissing", () => {
        // 1. Arrange
        const set = createSet();
        const other = set.getViewport(0);
        const plain = new Gizmo3DDrawList();
        const none = new Gizmo3DDrawList();

        other.setBorder(1);

        // Action
        ViewportDecorationPainter.paintBorder(plain, set, other);
        other.setBorder(0);
        ViewportDecorationPainter.paintBorder(none, set, other);

        // Assert
        expect(plain.getPrimitives()[0]!.getColor(0).equals(ViewportDecorationPainter.BORDER_COLOR)).toBe(true);
        expect(none.getPrimitives()).toHaveLength(0);
    });

    it("given_perspectiveCamera_when_gridPainted_then_hasItsLinesOverTheFloorWithTheAxesLast", () => {
        // 1. Arrange
        const camera = new Camera();
        const list = new Gizmo3DDrawList();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);

        // Action
        ViewportDecorationPainter.paintGrid(list, camera);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const lines = list.getPrimitives()[0]!;
        const n = lines.getNumberOfVertices();
        expect(lines.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(lines.getLineWidth()).toBe(1.0);
        expect(n).toBe(2 * 2 * (ViewportDecorationPainter.GRID_CELLS + 1));
        for (let i = 0; i < n; i++) {
            expect(Math.abs(lines.getVertex(i).z())).toBeLessThan(EPS);
            expect(
                lines
                    .getColor(i)
                    .equals(
                        i < n - 4 ? ViewportDecorationPainter.GRID_COLOR : ViewportDecorationPainter.GRID_AXES_COLOR,
                    ),
            ).toBe(true);
        }
    });

    it("given_orthogonalViews_when_gridTransformCalculated_then_sideViewsFaceTheGrid", () => {
        // 1. Arrange
        const set = createSet();

        for (const viewport of set.getViewports()) {
            const camera = viewport.getActiveCamera();
            camera.updateVectors();

            // Action
            const m = ViewportDecorationPainter.calculateGridTransform(camera);

            // Assert
            const normal = m
                .multiply(new Vector3Dd(0, 0, 1))
                .subtract(m.multiply(new Vector3Dd(0, 0, 0)))
                .normalized();
            if (camera.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
                expect(Math.abs(Math.abs(normal.dotProduct(camera.getFront().normalized())) - 1.0)).toBeLessThan(
                    1.0e-6,
                );
            } else {
                expect(Math.abs(normal.z() - 1.0)).toBeLessThan(EPS);
            }
        }
    });

    it("given_viewport_when_titlePainted_then_isALabelAtTheUpperLeftCornerWithItsArea", () => {
        // 1. Arrange
        const set = createSet();
        const viewport = set.getSelectedViewport()!;
        const list = new Gizmo2DDrawList();
        const title = set.getTitleFor(viewport);
        const fontSize = set.getElementScaler().scaleSize(ViewportDecorationPainter.BASE_TITLE_FONT_SIZE);
        const borderx = set.getElementScaler().scaleSize(ViewportDecorationPainter.BASE_TITLE_BORDER_X);
        const bordery = set.getElementScaler().scaleSize(ViewportDecorationPainter.BASE_TITLE_BORDER_Y);

        // Action
        ViewportDecorationPainter.paintTitle(list, set, viewport, MEASURER);

        // Assert
        expect(list.getPrimitivesInDrawingOrder()).toHaveLength(1);
        const label = list.getPrimitivesInDrawingOrder()[0]!;
        expect(label.getText()).toBe(title);
        expect(label.getColor().equals(set.getTitleColorFor(viewport))).toBe(true);
        expect(label.getFontSize()).toBe(fontSize);
        expect(label.getAlignment()).toBe(Gizmo2DDrawList.Alignment.LOWER_LEFT);
        expect(Math.abs(label.getX(0) - borderx)).toBeLessThan(EPS);
        expect(Math.abs(label.getY(0) - (fontSize + bordery))).toBeLessThan(EPS);
        expect(viewport.getTitleAreaSizeX()).toBe(7 * title.length + 2 * borderx);
        expect(viewport.getTitleAreaSizeY()).toBe(fontSize + 2 * bordery);
    });
});

import { describe, expect, it } from "vitest";
import { ViewportWindow } from "vsdk/toolkit/gui/ViewportWindow.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/ViewportWindowTest.java`.
A viewport window: a rectangle of a canvas given in fractions of it, with a
border, a selected mark and an active mark.
*/
describe("ViewportWindowTest", () => {
    it("given_newWindow_when_created_then_coversTheCanvasSelectedAndActive", () => {
        // Action
        const window = new ViewportWindow();

        // Assert
        expect(window.getViewportStartXPercent()).toBe(0.0);
        expect(window.getViewportStartYPercent()).toBe(0.0);
        expect(window.getViewportSizeXPercent()).toBe(1.0);
        expect(window.getViewportSizeYPercent()).toBe(1.0);
        expect(window.getBorder()).toBe(2);
        expect(window.getSelected()).toBe(true);
        expect(window.isActive()).toBe(true);
    });

    it("given_changedWindow_when_readingIt_then_givesTheNewValues", () => {
        // 1. Arrange
        const window = new ViewportWindow();

        // Action
        window.setViewportStartXPercent(0.25);
        window.setViewportStartYPercent(0.5);
        window.setViewportSizeXPercent(0.5);
        window.setViewportSizeYPercent(0.25);
        window.setBorder(0);
        window.setSelected(false);
        window.setActive(false);

        // Assert
        expect(window.getViewportStartXPercent()).toBe(0.25);
        expect(window.getViewportStartYPercent()).toBe(0.5);
        expect(window.getViewportSizeXPercent()).toBe(0.5);
        expect(window.getViewportSizeYPercent()).toBe(0.25);
        expect(window.getBorder()).toBe(0);
        expect(window.getSelected()).toBe(false);
        expect(window.isActive()).toBe(false);
    });

    it("given_window_when_testingPoints_then_itsBordersAreInside", () => {
        // 1. Arrange
        const window = new ViewportWindow();
        window.setViewportStartXPercent(0.5);
        window.setViewportStartYPercent(0.25);
        window.setViewportSizeXPercent(0.5);
        window.setViewportSizeYPercent(0.5);

        // Action
        const center = window.inside(0.75, 0.5);
        const lowerLeftCorner = window.inside(0.5, 0.25);
        const upperRightCorner = window.inside(1.0, 0.75);
        const left = window.inside(0.49, 0.5);
        const above = window.inside(0.75, 0.76);

        // Assert
        expect(center).toBe(true);
        expect(lowerLeftCorner).toBe(true);
        expect(upperRightCorner).toBe(true);
        expect(left).toBe(false);
        expect(above).toBe(false);
    });
});
